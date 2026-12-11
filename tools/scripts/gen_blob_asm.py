"""Generate MASM 5.0 source that rebuilds NEURO.EXE's load image.

Bytes not yet reconstructed come from the user's own (unpacked) EXE at build
time; the output goes to work/ and must never be committed.  Every relocation
site becomes a symbolic segment reference so that LINK regenerates the
relocation table, emitted in the original EXEPACK table order.

Symbols from symbols.txt become labels at their original addresses, so that
reconstructed code can reference them.  Functions given a size in
symbols.txt are replaced by the code from compiler listings (cl /Fa) passed
on the command line: the original bytes in that range are skipped.

usage: gen_blob_asm.py LAYOUT.JSON SYMBOLS.TXT NEURO_UNPACKED.EXE NEURO_PACKED.EXE
                       OUT.ASM [LISTING.ASM ...]
"""
import json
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
    by_name = {s["name"]: s for s in segs}
    syms = []
    for line in open(path):
        line = line.split("#")[0].split()
        if not line:
            continue
        name, loc, typ = line[:3]
        size = int(line[3], 0) if len(line) > 3 else None
        seg, off = loc.split(":")
        off = int(off, 16)
        if seg == "CS":
            addr = by_name["_TEXT"]["start"] + off
        elif seg == "DS":
            addr = by_name["_DATA"]["start"] + off
        else:
            addr = (by_name[seg]["start"] & ~0xF) + off
        syms.append({"name": name, "addr": addr, "type": typ, "size": size})
    return syms


def parse_listing(path, tag):
    """Return (code_lines, public_names, extern_names) from a cl /Fa listing."""
    lines = open(path, errors="replace").read().replace("\r", "").split("\n")
    code, publics, externs = [], set(), set()
    in_code = False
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
        if re.match(r"(_DATA|CONST|_BSS)\s+SEGMENT\b", s) and "PUBLIC" not in s:
            raise SystemExit(f"{path}: data in listing not supported yet ({s})")
        if not in_code or s.startswith("ASSUME") or not s:
            continue
        if s.startswith("PUBLIC"):
            publics.add(s.split()[1])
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

    spliced = {}      # addr -> (size, code lines)
    defined = set()
    for i, lst in enumerate(listings):
        code, publics, externs = parse_listing(lst, i)
        for name in publics:
            if name not in by_name or not by_name[name]["size"]:
                raise SystemExit(f"{lst}: {name} needs an address and size in symbols.txt")
            defined.add(name)
        data_names = {x["name"] for x in syms if x["type"] in ("BYTE", "WORD", "DWORD")}
        code = group_offsets(code, data_names)
        cur = None
        for ln in code:   # a listing may hold several functions: split at PROC
            m = re.match(r"\s*(\w+)\s+PROC\b", ln)
            if m:
                cur = by_name[m.group(1)]
                spliced[cur["addr"]] = (cur["size"], [])
            if cur:
                spliced[cur["addr"]][1].append(ln)
        missing = externs - set(by_name) - {"__acrtused"}
        if missing:
            raise SystemExit(f"{lst}: unknown externals {sorted(missing)}; add them to symbols.txt")

    labels = {}
    for x in syms:
        if x["name"] not in defined:
            labels.setdefault(x["addr"], []).append(x)
    seg_name, off = lay["entry"]
    entry = next(s for s in segs if s["name"] == seg_name)["start"] + int(off, 16)
    labels.setdefault(entry, []).append({"name": "__blob_entry", "type": "NEAR"})

    skip = set()
    for a, (size, _) in spliced.items():
        skip.update(range(a, a + size))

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

    out.append("; relocations in original order (spliced code supplies its own)")
    order = exepack_reloc_order(packed_path)
    assert sorted(order) == sorted(sites), "relocation sets differ"
    for a in order:
        if a in skip:
            continue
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
            out.extend(code)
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
