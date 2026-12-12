"""Generate MASM 5.0 source that rebuilds NEURO.EXE's load image.

Bytes not yet reconstructed come from the user's own (unpacked) EXE at build
time; the output goes to work/ and must never be committed.  Every relocation
site becomes a symbolic segment reference so that LINK regenerates the
relocation table, emitted in the original EXEPACK table order.

Symbols from symbols.txt become labels at their original addresses, so that
reconstructed code can reference them.  Functions given a size in
symbols.txt are replaced by the code from compiler listings (cl /Fa) passed
on the command line: the original bytes in that range are skipped.  A
function whose size is given as "unmatched" is compiled but left out: its
original bytes stay, under its label.  A far symbol whose offset puts it
past the end of its named segment (the original addressed it from that
segment's frame) gets no label: references become SEG_x_org+offset.  The
segment words MSC puts in CONST
for far objects ($Tnnnnn DW SEG _x) are not emitted: references to them use
the original's word, which symbols.txt names segof__x.  A far
call or SEG constant in that code is emitted without its segment fixup; the
segment word comes from the relocation records instead, keeping the table's
order.

usage: gen_blob_asm.py LAYOUT.JSON SYMBOLS(.TXT|DIR) NEURO_UNPACKED.EXE NEURO_PACKED.EXE
                       OUT.ASM [LISTING.ASM ...]
"""
import glob
import json
import os
import re
import struct
import sys


def load_exe(path):
    d = open(path, "rb").read()
    nrel, hdr = struct.unpack_from("<HH", d, 6)
    relo = struct.unpack_from("<H", d, 0x18)[0]
    img = d[hdr * 16:]
    sites = {}
    for i in range(nrel):
        off, seg = struct.unpack_from("<HH", d, relo + 4 * i)
        a = seg * 16 + off
        sites[a] = struct.unpack_from("<H", img, a)[0]
    return img, sites


def exepack_reloc_order(path):
    """Relocation addresses in the order stored in an EXEPACK stub's table."""
    d = open(path, "rb").read()
    msg = b"Packed file is corrupt"
    i = d.find(msg) + len(msg)
    order = []
    for sec in range(16):
        n = struct.unpack_from("<H", d, i)[0]
        i += 2
        for _ in range(n):
            order.append(sec * 0x10000 + struct.unpack_from("<H", d, i)[0])
            i += 2
    return order


def load_symbols(path, segs):
    """path: a symbols file, or a directory whose symbols*.txt are all read."""
    if os.path.isdir(path):
        files = sorted(glob.glob(os.path.join(path, "symbols*.txt")))
    else:
        files = [path]
    syms, seen = [], {}
    for f in files:
        for x in _load_symbol_file(f, segs):
            prev = seen.get(x["name"])
            if prev and prev["addr"] != x["addr"]:
                raise SystemExit(f"{f}: {x['name']} defined at {x['addr']:#x} and {prev['addr']:#x}")
            if not prev:
                seen[x["name"]] = x
                syms.append(x)
            elif x["size"] or x["unmatched"]:
                prev["size"], prev["unmatched"] = x["size"], x["unmatched"]
    return syms


def _load_symbol_file(path, segs):
    by_name = {s["name"]: s for s in segs}
    syms = []
    for line in open(path):
        line = line.split("#")[0].split()
        if not line:
            continue
        name, loc, typ = line[:3]
        # size "unmatched": compiled, but its original bytes are kept
        unmatched = len(line) > 3 and line[3] == "unmatched"
        size = int(line[3], 0) if len(line) > 3 and not unmatched else None
        seg, off = loc.split(":")
        off = int(off, 16)
        if seg == "CS":
            addr = by_name["_TEXT"]["start"] + off
        elif seg == "DS":
            addr = by_name["_DATA"]["start"] + off
        else:
            addr = (by_name[seg]["start"] & ~0xF) + off
        x = {"name": name, "addr": addr, "type": typ, "size": size,
             "unmatched": unmatched}
        if seg not in ("CS", "DS") and addr >= by_name[seg]["end"]:
            # addressed from seg's frame but lying past its end: referenced
            # as an anchor at the segment's start plus off
            x["beyond"] = (seg, off)
        syms.append(x)
    return syms


def parse_listing(path, tag):
    """Return (code_lines, public_names, extern_names) from a cl /Fa listing."""
    lines = open(path, errors="replace").read().replace("\r", "").split("\n")
    code, publics, externs = [], set(), set()
    segwords = {}     # $Tnnnnn -> label of the original segment word
    in_code = in_const = False
    for ln in lines:
        s = ln.strip()
        if re.match(r"EXTRN\s", s):
            externs.add(s.split()[1].split(":")[0])
            continue
        if re.match(r"_TEXT\s+SEGMENT\b", s):
            in_code = True
            continue
        if re.match(r"_TEXT\s+ENDS\b", s):
            in_code = False
            continue
        if re.match(r"CONST\s+SEGMENT\s*$", s):
            in_const = True
            continue
        if re.match(r"CONST\s+ENDS\b", s):
            in_const = False
            continue
        if in_const:
            # the only data allowed: the segment words MSC makes for far
            # objects; the original's word is named segof_<name>
            m = re.match(r"(\$T\d+)\s+DW\s+SEG\s+(\w+)\s*$", s)
            if not m and re.match(r"ORG\s+\$\+\d+\s*$", s):
                continue    # skips words of earlier $T, which are dropped too
            if not m:
                raise SystemExit(f"{path}: data in listing not supported yet ({s})")
            segwords[m.group(1)] = f"segof_{m.group(2)}"
            continue
        if re.match(r"(_DATA|CONST|_BSS)\s+SEGMENT\b", s) and "PUBLIC" not in s:
            raise SystemExit(f"{path}: data in listing not supported yet ({s})")
        if not in_code or s.startswith("ASSUME") or not s:
            continue
        if s.startswith("PUBLIC"):
            publics.add(s.split()[1])
        ln = re.sub(r"\$T\d+\b", lambda m: segwords.get(m.group(0), m.group(0)), ln)
        # make compiler-local labels ($F123, $EX45, ...) unique per listing
        ln = re.sub(r"\$([A-Z]*\d+)", lambda m: f"${m.group(1)}_{tag}", ln)
        code.append(ln)
    return code, publics, externs


def group_offsets(code, data_names):
    """OFFSET of a DGROUP symbol must be group-relative (as in the compiler's
    own object); MASM makes a plain OFFSET segment-relative."""
    def fix(m):
        return f"OFFSET DGROUP:{m.group(1)}" if m.group(1) in data_names else m.group(0)
    return [re.sub(r"OFFSET\s+(\w+)", fix, ln) for ln in code]


def segment_placeholders(code):
    """Emit segment references in compiled code without a segment fixup:
    'call FAR PTR _f' becomes the same bytes with a zero segment word, and
    'mov dst,SEG _x' becomes 'mov dst,0' (same encoding).  The segment words
    are then written by the relocation records that follow, in the original
    order, so the EXE's relocation table keeps its order.  Returns (code,
    number of segment words left for the relocation records)."""
    out, n = [], 0
    for ln in code:
        m = re.match(r"^\s*call\s+FAR PTR\s+(\w+)\s*$", ln)
        if m:
            out += ["\tdb\t09Ah", f"\tdw\t{m.group(1)}", "\tdw\t0"]
            n += 1
            continue
        if re.search(r"\bSEG\s+\w|\bDGROUP\b(?!:)", ln):
            if not re.match(r"^\s*mov\s", ln):
                raise SystemExit(f"segment reference not supported yet: {ln.strip()}")
            ln = re.sub(r"\bSEG\s+\w+|\bDGROUP\b(?!:)", "0", ln)
            n += 1
        out.append(ln)
    return out, n


def logic_imm16(code):
    """MSC encodes and/or/xor of a word with a full 16-bit immediate (81 /r);
    MASM would pick the sign-extended byte form (83 /r) for a small value.
    Assemble with a placeholder that needs 16 bits, then back up over it
    and write the real value."""
    out = []
    for ln in code:
        m = re.match(r"\t(and|or|xor)\t(WORD PTR [^,]+|bx|cx|dx|si|di|bp|sp),(-?\d+)\s*(;.*)?$", ln)
        if m and -128 <= int(m.group(3)) <= 127:
            op, dst, v = m.group(1), m.group(2), int(m.group(3)) & 0xFFFF
            out += [f"\t{op}\t{dst},7F7Fh", "\tORG\t$-2", f"\tdw\t0{v:04X}h"]
        else:
            out.append(ln)
    return out


def rep_prefix(code):
    """MSC 5.0 lists struct copies as 'rep movsw' but its object code uses
    the F2 prefix (repne), which MASM only emits for 'repne'."""
    return [re.sub(r"^(\s*)rep(\s+movs[bw])", r"\1repne\2", ln) for ln in code]


def near_far_calls(code):
    """The compiler calls a FAR function in its own segment as 'push cs' +
    'call _f'; MASM needs 'call NEAR PTR _f' when _f is defined later."""
    out = []
    for ln in code:
        if out and re.match(r"\s*push\s+cs\s*$", out[-1]):
            ln = re.sub(r"^(\s*call\s+)(\w+)\s*$", r"\1NEAR PTR \2", ln)
        out.append(ln)
    return out


def main(layout_path, sym_path, exe_path, packed_path, out_path, *listings):
    lay = json.load(open(layout_path))
    img, sites = load_exe(exe_path)
    segs = lay["segments"]
    for s in segs:
        s["start"], s["end"] = int(s["start"], 16), int(s["end"], 16)
        if s.get("uninit"):
            s["init_end"] = s["start"]
        else:
            s["init_end"] = int(s["init_end"], 16) if "init_end" in s else s["end"]
    syms = load_symbols(sym_path, segs)
    by_name = {x["name"]: x for x in syms}

    in_group = {n: g for g, ns in lay["groups"].items() for n in ns}
    frame_name = {}
    for s in segs:
        frame_name.setdefault(s["start"] >> 4, in_group.get(s["name"], s["name"]))

    beyond = {x["name"]: x["beyond"] for x in syms if x.get("beyond")}
    anchors = {}
    for seg, _ in beyond.values():
        anchors[seg] = next(t for t in segs if t["name"] == seg)["start"]
    syms = [x for x in syms if not x.get("beyond")]
    syms += [{"name": f"{seg}_org", "addr": a, "type": "BYTE", "size": None,
              "unmatched": False} for seg, a in anchors.items()]

    def beyond_refs(code):
        if not beyond:
            return code
        names = "|".join(map(re.escape, beyond))
        seg_pat = re.compile(r"\bSEG\s+(" + names + r")\b")
        pat = re.compile(r"\b(" + names + r")\b")
        def fix(m):
            seg, off = beyond[m.group(1)]
            return f"({seg}_org+0{off:X}h)"
        return [pat.sub(fix, seg_pat.sub(lambda m: f"SEG {beyond[m.group(1)][0]}_org", ln))
                for ln in code]

    spliced = {}      # addr -> (size, code lines)
    far_calls = 0     # segment words left for the relocation records
    defined = set()
    for i, lst in enumerate(listings):
        code, publics, externs = parse_listing(lst, i)
        code = beyond_refs(code)
        skip = set()  # functions compiled here whose original bytes are kept
        for name in publics:
            if name in by_name and by_name[name].get("unmatched"):
                skip.add(name)
                continue
            if name not in by_name or not by_name[name]["size"]:
                raise SystemExit(f"{lst}: {name} needs an address and size in symbols.txt")
            defined.add(name)
        dgroup = [x for x in segs if in_group.get(x["name"]) == "DGROUP"]
        data_names = {x["name"] for x in syms if x["type"] in ("BYTE", "WORD", "DWORD")
                      and any(d["start"] <= x["addr"] < d["end"] for d in dgroup)}
        code = logic_imm16(rep_prefix(near_far_calls(group_offsets(code, data_names))))
        kept, cur = [], None
        for ln in code:   # drop the unmatched functions and their PUBLICs
            m = re.match(r"\s*(\w+)\s+PROC\b", ln)
            if m:
                cur = m.group(1)
            p = re.match(r"\s*PUBLIC\s+(\w+)", ln)
            if cur not in skip and not (p and p.group(1) in skip):
                kept.append(ln)
        code, nfar = segment_placeholders(kept)
        far_calls += nfar
        cur = None
        for ln in code:   # a listing may hold several functions: split at PROC
            m = re.match(r"\s*(\w+)\s+PROC\b", ln)
            if m:
                cur = by_name[m.group(1)]
                spliced[cur["addr"]] = (cur["size"], [])
            if cur:
                spliced[cur["addr"]][1].append(ln)
        missing = externs - set(by_name) - set(beyond) - {"__acrtused"}
        if missing:
            raise SystemExit(f"{lst}: unknown externals {sorted(missing)}; add them to symbols.txt")

    labels = {}
    for x in syms:
        if x["name"] not in defined:
            labels.setdefault(x["addr"], []).append(x)
    seg_name, off = lay["entry"]
    entry = next(s for s in segs if s["name"] == seg_name)["start"] + int(off, 16)
    labels.setdefault(entry, []).append({"name": "__blob_entry", "type": "NEAR"})

    in_spliced = set()
    for a, (size, _) in spliced.items():
        in_spliced.update(range(a, a + size))
    n = sum(1 for a in sites if a in in_spliced)
    if n != far_calls:
        raise SystemExit(f"spliced code covers {n} relocation sites but has {far_calls} segment references")

    out = ["; GENERATED from the user's own NEURO.EXE -- do not commit", ""]
    for g, names in lay["groups"].items():
        out.append(f"{g} GROUP {','.join(names)}")
    out.append("")

    for s in segs:
        out.append(f"{s['name']} SEGMENT {s['align']} {s.get('combine', 'PUBLIC')} '{s['class']}'")
        if s["class"] == "CODE":
            out.append(f"ASSUME CS:{s['name']}")
        out.append("ASSUME DS:DGROUP, SS:DGROUP")
        emit(out, img, s, labels, spliced)
        out.append(f"{s['name']} ENDS")
        out.append("")

    out.append("; relocations in original order (also the segment words of far calls in spliced code)")
    order = exepack_reloc_order(packed_path)
    assert sorted(order) == sorted(sites), "relocation sets differ"
    for a in order:
        s = next(x for x in segs if x["start"] <= a < x["end"])
        out += [f"{s['name']} SEGMENT", f"\tORG {a - s['start']}",
                f"\tdw {frame_name[sites[a]]}", f"{s['name']} ENDS"]
    out.append("")
    out.append("END __blob_entry")
    open(out_path, "w", newline="\r\n").write("\n".join(out) + "\n")


def emit(out, img, seg, labels, spliced):
    a, end, init_end = seg["start"], seg["end"], seg["init_end"]
    stops = sorted(b for b in list(labels) + list(spliced) if seg["start"] <= b < end)
    run = []

    def flush():
        if run:
            out.append("\tdb " + ",".join(f"{b:03X}h" for b in run))
            run.clear()

    while a < end:
        if a in labels:
            flush()
            for x in labels[a]:
                out.append(f"{x['name']} LABEL {x['type']}")
                out.append(f"PUBLIC {x['name']}")
        if a in spliced:
            flush()
            size, code = spliced[a]
            # The compiler pads each object's code to a WORD boundary with
            # a trailing nop; keep it only if the original has it too, i.e.
            # if the function's size has room for it.  MASM checks the size.
            mark = f"SPLICE_{a:05X}"
            out.append(f"{mark} LABEL BYTE")
            if code and re.match(r"^\s*nop\s*$", code[-1]):
                out.extend(code[:-1])
                out += [f"IF ($ - {mark}) LT {size}", "\tnop", "ENDIF"]
            else:
                out.extend(code)
            out.append(f"\t.ERRNZ ($ - {mark}) - {size}")
            a += size
            continue
        nxt = next((b for b in stops if b > a), end)
        if a >= init_end:
            flush()
            # ORG emits no data records, so LINK leaves this space to the
            # loader (counted in minalloc) instead of writing zeros
            out.append(f"\tORG {nxt - seg['start']}")
            a = nxt
            continue
        z = a
        while z < min(nxt, init_end) and img[z] == 0:
            z += 1
        if z - a >= 32:
            flush()
            out.append(f"\tdb {z - a} dup (0)")
            a = z
            continue
        run.append(img[a])
        a += 1
        if len(run) == 16:
            flush()
    flush()


if __name__ == "__main__":
    main(*sys.argv[1:])
