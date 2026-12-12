"""Draft MASM 5.0 source for hand-written code in NEURO.EXE's _TEXT.

Disassembles the given ranges of the user's own unpacked image and writes
them in the layout of a cl /Fa listing, so that gen_blob_asm.py can splice
them: one PROC per function, with names from symbols*.txt for calls,
jumps, memory operands and immediates that are addresses.  The draft is a
starting point to be edited by hand into real source; check it with
tools/asmcheck.sh.  Data addresses that have no name yet are listed on
stderr and written as _dat_XXXX.

MASM 5.0 sizes a forward 'jmp label' as 3 bytes in pass 1; when the target
turns out to be near it emits a short jump and a nop.  So a short jmp
followed by a nop is written as plain 'jmp' (the nop dropped), and a short
forward jump with no nop as 'jmp SHORT'.

usage: dis2masm.py [--bytes] [--seg SEG_xxxx] IMAGE SYMBOLS_DIR LAYOUT.JSON TITLE SPEC[,...]
  --seg    code in that far segment of the layout (offsets in its frame,
           FAR procs) instead of _TEXT
  --ds-raw DS is not DGROUP: direct memory operands as ds:[offset]
  SPEC   START-END        a function (CS offsets in hex, END exclusive)
         START-END=dw     words of data inside the code (also =db)
  --bytes  comment each instruction with its encoding (for drafting only:
           don't keep these comments in committed source)
"""
import glob
import json
import os
import struct
import sys

import capstone
from capstone import x86

STRING_OPS = {"movsb", "movsw", "stosb", "stosw", "lodsb", "lodsw",
              "scasb", "scasw", "cmpsb", "cmpsw"}
SHIFTS = {"shl", "shr", "sar", "rol", "ror", "rcl", "rcr", "sal"}


def load_syms(sym_dir):
    cs, ds, typ, far = {}, {}, {}, {}
    for f in sorted(glob.glob(os.path.join(sym_dir, "symbols*.txt"))):
        for line in open(f):
            p = line.split("#")[0].split()
            if len(p) < 3:
                continue
            name, loc, t = p[:3]
            seg, off = loc.split(":")
            off = int(off, 16)
            if seg == "CS":
                cs.setdefault(off, name)
            elif seg == "DS":
                ds.setdefault(off, name)
            elif not name.startswith("segof_"):
                far.setdefault(seg, []).append((off, name))
            typ[name] = t
    return cs, ds, typ, far


def hexn(v):
    s = f"{v:X}h"
    return "0" + s if not s[0].isdigit() else s


def main(image, sym_dir, layout, title, specs, show_bytes=False, seg="_TEXT", ds_raw=False):
    img = open(image, "rb").read()
    lay = json.load(open(layout))
    text = next(s for s in lay["segments"] if s["name"] == seg)
    tbase = int(text["start"], 16) & (~0xF if seg != "_TEXT" else ~0)
    cs_syms, ds_syms, typ, far_syms = load_syms(sym_dir)
    text_syms = dict(cs_syms)
    far_syms["_TEXT"] = list(text_syms.items())
    dist = "NEAR"
    if seg != "_TEXT":
        # far code: its own symbols are the code labels, _TEXT's are far calls
        cs_syms = {off: n for off, n in far_syms.get(seg, [])}
        dist = "FAR"

    items = []   # (start, end, kind)
    for r in specs.split(","):
        kind = "code"
        if "=" in r:
            r, kind = r.split("=")
        a, b = (int(x, 16) for x in r.split("-"))
        items.append((a, b, kind))
    items.sort()
    lo, hi = items[0][0], items[-1][1]

    # relocation sites, from the unpacked EXE beside the image
    exe = open(os.path.join(os.path.dirname(image), "neuro_unp.exe"), "rb").read()
    nrel, hdr = struct.unpack_from("<HH", exe, 6)
    ro = struct.unpack_from("<H", exe, 0x18)[0]
    relocs = set()
    for i in range(nrel):
        o, sg = struct.unpack_from("<HH", exe, ro + 4 * i)
        relocs.add(sg * 16 + o)
    frames = {int(sg["start"], 16) >> 4: sg["name"] for sg in reversed(lay["segments"])}
    groups = {n: g for g, ns in lay["groups"].items() for n in ns}

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    md.detail = True
    insns = {}
    for a, b, kind in items:
        if kind == "code":
            insns[a] = list(md.disasm(img[tbase + a: tbase + b], a))
            got = sum(i.size for i in insns[a])
            if got != b - a:
                raise SystemExit(f"{a:04X}-{b:04X}: disassembly stops at {a + got:04X}")

    labels = {}
    for a, b, kind in items:
        if kind != "code":
            labels[a] = cs_syms.get(a, f"cs_{a:04X}")
    starts = {a for a, b, k in items if k == "code"}
    for a in starts:
        labels[a] = cs_syms.get(a, f"_asm_{a:04X}")
    externs, unnamed = {}, set()

    def cs_label(t):
        if lo <= t < hi:
            if t not in labels:
                labels[t] = cs_syms.get(t, f"L{t:04X}")
            return labels[t]
        if t in cs_syms:
            n = cs_syms[t]
            externs[n] = typ.get(n, "NEAR")
            return n
        n = f"_asm_{t:04X}"
        externs[n] = "NEAR"
        return n

    def is_branch(ins):
        return ins.group(capstone.CS_GRP_JUMP) or ins.mnemonic in ("call", "loop")

    # first pass: create every label so that the second pass sees them
    for t in cs_syms:
        if lo <= t < hi and any(t == i.address for a in insns for i in insns[a]):
            cs_label(t)
    for a in insns:
        for ins in insns[a]:
            for op in ins.operands:
                if op.type == x86.X86_OP_IMM and is_branch(ins):
                    cs_label(op.imm & 0xFFFF)
                elif op.type == x86.X86_OP_MEM and op.mem.segment == x86.X86_REG_CS \
                        and op.mem.base == 0 and op.mem.index == 0:
                    cs_label(op.mem.disp & 0xFFFF)

    def ds_name(v):
        if v in ds_syms:
            n = ds_syms[v]
            externs.setdefault(n, typ.get(n, "BYTE"))
            return n
        for k in (1, 2, 3):   # inside a DWORD
            n = ds_syms.get(v - k)
            if n and typ.get(n) == "DWORD":
                externs.setdefault(n, "DWORD")
                return f"{n}+{k}"
        unnamed.add(v)
        n = f"_dat_{v:04X}"
        externs.setdefault(n, "BYTE")
        return n

    def fmt_mem(ins, op):
        m = op.mem
        size = {1: "BYTE PTR ", 2: "WORD PTR ", 4: "DWORD PTR "}.get(op.size, "")
        if ins.mnemonic in ("lds", "les"):
            size = "DWORD PTR "
        regs = [ins.reg_name(r) for r in (m.base, m.index) if r]
        seg = ins.reg_name(m.segment) + ":" if m.segment else ""
        if not regs:
            disp = m.disp & 0xFFFF
            if seg == "cs:":
                return f"{size}cs:{cs_label(disp)}"
            if ds_raw and seg in ("", "ds:"):
                return f"{size}ds:[{hexn(disp)}]"
            return f"{size}{seg}{ds_name(disp)}"
        inner = "+".join(regs)
        disp = m.disp
        if not seg and not ds_raw and disp >= 0x200 and disp in ds_syms:
            return f"{size}{ds_name(disp)}[{inner}]"
        num = lambda v: hexn(v) if v > 9 else str(v)
        if disp > 0:
            inner += f"+{num(disp)}"
        elif disp < 0:
            inner += f"-{num(-disp)}"
        return f"{size}{seg}[{inner}]"

    body = []
    for a, b, kind in items:
        if kind != "code":
            if kind == "dw":
                vals = struct.unpack_from(f"<{(b - a) // 2}H", img, tbase + a)
                body.append(f"{labels[a]}\tdw\t" + ",".join(hexn(v) for v in vals))
            else:
                body.append(f"{labels[a]}\tdb\t" + ",".join(hexn(v) for v in img[tbase + a: tbase + b]))
            continue
        name = labels[a]
        body.append(f"\tPUBLIC\t{name}")
        d = dist
        if dist == "FAR" and not any(i.mnemonic in ("retf", "iret") for i in insns[a]):
            d = "NEAR"    # an internal routine of far code
        body.append(f"{name}\tPROC {d}")
        lst = insns[a]
        skip_nop = False
        for k, ins in enumerate(lst):
            if skip_nop:
                skip_nop = False
                continue
            if ins.address in labels and ins.address != a:
                lab = labels[ins.address]
                if lab.startswith("L"):
                    body.append(f"{lab}:")
                else:
                    body += [f"\tPUBLIC\t{lab}", f"{lab}\tLABEL\tNEAR"]
            mn = ins.mnemonic
            raw = ("\t; " + " ".join(f"{x:02X}" for x in ins.bytes)) if show_bytes else ""
            parts = mn.split()
            if parts[-1] in STRING_OPS:
                body.append("\t" + "\t".join(parts) + raw)
                continue
            if mn == "int3":
                body.append(f"\tint\t3{raw}")
                continue
            if mn == "xlatb":
                pre = {0x26: "es", 0x2E: "cs", 0x36: "ss"}.get(ins.bytes[0])
                body.append(f"\txlat\tBYTE PTR {pre}:[bx]{raw}" if pre else f"\txlat{raw}")
                continue
            if mn == "lcall" and len(ins.operands) == 2:
                # direct far call: name the target through its relocated frame
                sg = frames.get(ins.operands[0].imm & 0xFFFF)
                off = ins.operands[1].imm & 0xFFFF
                n = dict(far_syms.get(sg, [])).get(off, f"_far_{sg}_{off:04X}")
                externs.setdefault(n, "FAR")
                body.append(f"\tcall\tFAR PTR {n}{raw}")
                continue
            if is_branch(ins) and ins.operands[0].type == x86.X86_OP_IMM:
                t = ins.operands[0].imm & 0xFFFF
                tgt = cs_label(t)
                if mn == "jmp" and ins.size == 2 and t > ins.address:
                    nxt = lst[k + 1] if k + 1 < len(lst) else None
                    if nxt is not None and nxt.mnemonic == "nop":
                        skip_nop = True
                        tgt = tgt
                    else:
                        tgt = "SHORT " + tgt
                elif mn == "jmp" and ins.size == 3 and t <= ins.address and ins.address + 2 - t <= 128:
                    tgt = "NEAR PTR " + tgt
                body.append(f"\t{mn}\t{tgt}{raw}")
                continue
            ops = []
            for op in ins.operands:
                if op.type == x86.X86_OP_REG:
                    ops.append(ins.reg_name(op.reg))
                elif op.type == x86.X86_OP_MEM:
                    ops.append(fmt_mem(ins, op))
                elif op.type == x86.X86_OP_IMM:
                    v = op.imm & (0xFF if op.size == 1 else 0xFFFF)
                    if op.size == 2 and tbase + ins.address + ins.size - 2 in relocs:
                        f = frames.get(v)
                        f = groups.get(f, f) if f else None
                        if f in far_syms:   # any object of the segment gives its frame
                            n = min(far_syms[f])[1]
                            externs.setdefault(n, typ.get(n, "BYTE"))
                            ops.append(f"SEG {n}")
                        else:
                            ops.append(f if f == "DGROUP" else f"SEG {f or 'FIXME'}")
                    elif mn == "mov" and op.size == 2 and v in labels:
                        ops.append(f"OFFSET {labels[v]}")
                    elif op.size == 2 and v >= 0x200 and v in ds_syms and not ds_raw \
                            and mn in ("mov", "add", "cmp", "sub"):
                        ops.append(f"OFFSET DGROUP:{ds_name(v)}")
                    else:
                        ops.append(hexn(v) if v > 9 else str(v))
            if mn in ("cwde", "cwd") and ins.bytes[0] in (0x98, 0x99):
                mn = "cbw" if ins.bytes[0] == 0x98 else "cwd"
            if mn in ("lcall", "ljmp"):
                mn = mn[1:]
                ops = [ops[0] if "DWORD" in ops[0] else ops[0].replace("WORD PTR", "DWORD PTR")]
            if mn == "xchg" and len(ins.bytes) == 2 and ins.bytes[0] in (0x86, 0x87) \
                    and ins.bytes[1] >= 0xC0:
                # MASM puts the first operand in the reg field
                r = 8 if ins.bytes[0] == 0x86 else 16
                names = (["al", "cl", "dl", "bl", "ah", "ch", "dh", "bh"] if r == 8 else
                         ["ax", "cx", "dx", "bx", "sp", "bp", "si", "di"])
                ops = [names[(ins.bytes[1] >> 3) & 7], names[ins.bytes[1] & 7]]
            if mn in SHIFTS and len(ops) == 1:
                ops.append("1")
            if mn == "int":
                ops = [hexn(ins.bytes[1])]
            if mn in ("call", "jmp") and ins.operands[0].type == x86.X86_OP_MEM \
                    and ins.mnemonic not in ("lcall", "ljmp"):
                ops = [ops[0].replace("DWORD PTR", "WORD PTR")]
            body.append(f"\t{mn}\t{','.join(ops)}{raw}".rstrip())
        body.append(f"{name}\tENDP")
        body.append("")

    cseg = "_TEXT" if seg == "_TEXT" else title.split(".")[0].upper() + "_TEXT"
    where = "CS" if seg == "_TEXT" else seg
    out = [f"; {title}: {where}:{lo:04X}-{hi - 1:04X}", "",
           f"\tTITLE\t{title}", f"\tNAME\t{title.split('.')[0].upper()}", "",
           f"{cseg}\tSEGMENT  {text['align']} PUBLIC 'CODE'", f"{cseg}\tENDS",
           "_DATA\tSEGMENT  WORD PUBLIC 'DATA'", "_DATA\tENDS",
           "CONST\tSEGMENT  WORD PUBLIC 'CONST'", "CONST\tENDS",
           "_BSS\tSEGMENT  WORD PUBLIC 'BSS'", "_BSS\tENDS",
           "DGROUP\tGROUP\tCONST, _BSS, _DATA",
           f"\tASSUME  CS: {cseg}, DS: DGROUP, SS: DGROUP"]
    defined = set(labels.values())
    for n in sorted(externs):
        if n not in defined:
            out.append(f"EXTRN\t{n}:{externs[n]}")
    out += [f"{cseg}\tSEGMENT", ""] + body + [f"{cseg}\tENDS", "END"]
    sys.stdout.write("\n".join(out) + "\n")
    if unnamed:
        print("unnamed data: " + " ".join(f"{v:04X}" for v in sorted(unnamed)), file=sys.stderr)


if __name__ == "__main__":
    args = sys.argv[1:]
    flag = "--bytes" in args
    args = [a for a in args if a != "--bytes"]
    raw = "--ds-raw" in args
    args = [a for a in args if a != "--ds-raw"]
    seg = "_TEXT"
    if "--seg" in args:
        i = args.index("--seg")
        seg = args[i + 1]
        del args[i:i + 2]
    main(*args, show_bytes=flag, seg=seg, ds_raw=raw)
