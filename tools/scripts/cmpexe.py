"""Compare two DOS MZ executables: header fields, relocation set, load image.

usage: cmpexe.py BUILT.EXE TARGET.EXE [--ignore-tail]
  --ignore-tail  ignore trailing zero bytes of the load image (the unpacked
                 target is padded to a paragraph by the EXEPACK decompressor)
Exit status 0 if identical (under the chosen options).
"""
import struct
import sys

FIELDS = ["last", "pages", "nrel", "hdr", "minalloc", "maxalloc", "ss", "sp",
          "csum", "ip", "cs", "relo", "ovl"]


def load(p):
    d = open(p, "rb").read()
    h = dict(zip(FIELDS, struct.unpack_from("<13H", d, 2)))
    size = (h["pages"] - 1) * 512 + h["last"] if h["last"] else h["pages"] * 512
    img = d[h["hdr"] * 16:size]
    rel = sorted(struct.unpack_from("<HH", d, h["relo"] + 4 * i)[::-1]
                 for i in range(h["nrel"]))
    return h, img, rel


def main(a, b, *opts):
    ha, ia, ra = load(a)
    hb, ib, rb = load(b)
    ok = True
    for f in ("ss", "sp", "ip", "cs", "minalloc", "maxalloc", "nrel"):
        if ha[f] != hb[f]:
            print(f"header {f}: {ha[f]:#x} vs {hb[f]:#x}")
            ok = False
    if "--ignore-tail" in opts:
        ia, ib = ia.rstrip(b"\0"), ib.rstrip(b"\0")
    if ia != ib:
        ok = False
        print(f"image size {len(ia):#x} vs {len(ib):#x}")
        n = 0
        for i in range(min(len(ia), len(ib))):
            if ia[i] != ib[i]:
                print(f"  diff at {i:#07x}: {ia[i]:02x} vs {ib[i]:02x}")
                n += 1
                if n >= 20:
                    print("  ...")
                    break
    norm = lambda r: sorted(s * 16 + o for s, o in r)
    if norm(ra) != norm(rb):
        ok = False
        sa, sb = set(norm(ra)), set(norm(rb))
        print(f"relocs only in built: {[hex(x) for x in sorted(sa - sb)][:10]}")
        print(f"relocs only in target: {[hex(x) for x in sorted(sb - sa)][:10]}")
    print("MATCH" if ok else "DIFFERENT")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
