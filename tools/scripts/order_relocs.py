"""Put a linked EXE's relocation table into a given order.

usage: order_relocs.py NEURO.EXE LAYOUT.JSON RELOCS.TXT

LINK writes relocations in the order it meets the fixups, which depends on
how each object module was split into records.  Our build links one MASM
module (plus the C library), so that order differs from the original's,
and EXEPACK keeps the order it is given.  RELOCS.TXT lists the sites in the
wanted order (CS:off, DS:off or SEGNAME:off, as in symbols.txt); the EXE's
own entries (segment:offset pairs, as LINK wrote them) are permuted to
match.  Entries not in the list keep LINK's order, after the listed ones;
listed sites the EXE does not have are reported.
"""
import json
import struct
import sys


def site(loc, bases, segs):
    seg, off = loc.split(":")
    off = int(off, 16)
    if seg in bases:
        return bases[seg] + off
    return (segs[seg] & ~0xF) + off


def main(exe, layout, relocs):
    lay = json.load(open(layout))
    bases = {k: int(v, 16) for k, v in lay["bases"].items()}
    segs = {s["name"]: int(s["start"], 16) for s in lay["segments"]}
    want = []
    for ln in open(relocs):
        ln = ln.split("#")[0].strip()
        if ln:
            want.append(site(ln, bases, segs))

    d = bytearray(open(exe, "rb").read())
    n, = struct.unpack_from("<H", d, 6)
    tab, = struct.unpack_from("<H", d, 0x18)
    entries = [struct.unpack_from("<HH", d, tab + 4 * i) for i in range(n)]
    by_site = {}
    for off, seg in entries:
        by_site.setdefault(seg * 16 + off, []).append((off, seg))

    out = []
    missing = []
    for a in want:
        if by_site.get(a):
            out.append(by_site[a].pop(0))
        else:
            missing.append(a)
    rest = [e for a, es in by_site.items() for e in es]   # not listed, LINK order kept
    rest.sort(key=lambda e: entries.index(e))
    out += rest
    if missing:
        print(f"order_relocs: {len(missing)} listed sites not in the EXE, e.g. {missing[0]:#x}")
    if rest:
        print(f"order_relocs: {len(rest)} sites not listed, kept in LINK's order")
    for i, (off, seg) in enumerate(out):
        struct.pack_into("<HH", d, tab + 4 * i, off, seg)
    open(exe, "wb").write(d)


if __name__ == "__main__":
    main(*sys.argv[1:])
