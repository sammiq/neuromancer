"""Compare each public function of a compiled object with the original.

usage: objcmp.py OBJ IMAGE.BIN SYMBOLS_DIR [FUNCTION]

Every public in the OBJ's code segment (_TEXT, or a medium-model NAME_TEXT)
is looked up in the symbols files (CS: or SEG_xxxx: addresses, the latter
through ../layout.json) and its bytes, up to the next public, are compared with the
image at that address.  Bytes written by fixups are not compared directly;
instead each 16-bit offset fixup whose target is known (a CS:/DS: symbol, or
code of this object) is checked against the word in the image, so a wrong
field offset or callee is caught.  Prints MATCH or DIFFER per function;
with FUNCTION, also a side-by-side disassembly of that one.
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from omf import read_modules  # noqa: E402
from fncmp import disasm  # noqa: E402


def symbols(symdir, prefix):
    """prefix "CS:" also takes far code (SEG_xxxx: of a CODE segment) as
    image addresses."""
    lay = os.path.join(symdir, "..", "layout.json")
    segs = {}
    if os.path.exists(lay):
        for sg in json.load(open(lay))["segments"]:
            if sg["class"] == "CODE":
                segs[sg["name"]] = int(sg["start"], 16) & ~0xF
    addrs = {}
    if prefix == "CS:":
        frame.clear()
    for f in sorted(os.listdir(symdir)):
        if not (f.startswith("symbols") and f.endswith(".txt")):
            continue
        for line in open(os.path.join(symdir, f)):
            w = line.split("#")[0].split()
            if len(w) < 3:
                continue
            if w[1].startswith(prefix):
                addrs[w[0]] = int(w[1][3:], 16)
            elif prefix == "CS:" and w[1].split(":")[0] in segs:
                sg, off = w[1].split(":")
                addrs[w[0]] = segs[sg] + int(off, 16)
                frame[w[0]] = segs[sg]
    return addrs


frame = {}   # far code symbol -> image address of its segment's frame


def main(obj, image, symdir, show=None):
    img = open(image, "rb").read()
    addrs = symbols(symdir, "CS:")
    data = symbols(symdir, "DS:")
    mod = next(iter(read_modules(obj)))
    seg = next(s for s in mod.segments if s.name.endswith("_TEXT"))
    pubs = sorted((off, n) for n, (s, off) in mod.publics.items() if s is seg)

    def image_addr(o):
        """Original address of offset o in our _TEXT (via its function)."""
        for i, (off, name) in enumerate(pubs):
            end = pubs[i + 1][0] if i + 1 < len(pubs) else len(seg.data)
            if off <= o < end and name in addrs:
                return addrs[name] + o - off
        return None

    def fixup_errors(off, end, a):
        errs = []
        for f in seg.fixups:
            if not off <= f.loc < end or f.kind not in (1, 9):
                continue
            stored = seg.data[f.loc] | seg.data[f.loc + 1] << 8
            if f.tkind == "ext" and f.target in data and f.seg_rel:
                want = (data[f.target] + f.disp + stored) & 0xFFFF
            elif f.tkind == "ext" and f.target in addrs:
                want = addrs[f.target] + f.disp + stored
                if not f.seg_rel:
                    want -= a + (f.loc - off) + 2
                else:
                    want -= frame.get(f.target, 0)
            elif f.tkind == "seg" and f.target is seg:
                t = image_addr(f.disp + stored)
                if t is None:
                    continue
                want = t
                if not f.seg_rel:
                    want -= a + (f.loc - off) + 2
                else:
                    want -= frame.get(name, 0)
            else:
                continue
            at = a + f.loc - off
            got = img[at] | img[at + 1] << 8
            if want & 0xFFFF != got:
                errs.append(f"+{f.loc - off:#x}: {f.target if isinstance(f.target, str) else 'local'}"
                            f" gives {want & 0xFFFF:#06x}, original has {got:#06x}")
        return errs

    bad = 0
    for i, (off, name) in enumerate(pubs):
        end = pubs[i + 1][0] if i + 1 < len(pubs) else len(seg.data)
        if name not in addrs:
            print(f"{name:24} no CS: address in symbols")
            bad += 1
            continue
        a = addrs[name]
        ours = bytes(seg.data[off:end])
        theirs = img[a:a + len(ours)]
        diff = [j for j in range(len(ours))
                if not seg.fixed[off + j] and ours[j] != theirs[j]]
        errs = fixup_errors(off, end, a)
        print(f"{name:24} {a:04X} {len(ours):5d}  " +
              ("MATCH" if not diff and not errs else
               f"DIFFER {len(diff)} bytes" + (f", first +{diff[0]:#x}" if diff else "")
               + (f", {len(errs)} fixups" if errs else "")))
        for e in errs[:5]:
            print("    fixup " + e)
        bad += bool(diff or errs)
        if name == show:
            x, y = disasm(ours, a), disasm(img[a:a + len(ours) + 16], a)
            for p, q in zip(x, y):
                mark = "  " if p.split()[1] == q.split()[1] else "!!"
                print(f"{mark} {p[:46]:46} | {q[10:]}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
