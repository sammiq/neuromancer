"""Compare the code of a compiled object against the original image.

usage: fncmp.py OBJ IMAGE.BIN ADDR [SEGNAME]
Compares the OBJ's _TEXT (or SEGNAME) with IMAGE[ADDR:], treating bytes
patched by fixups in the OBJ as wildcards.  Prints a side-by-side
disassembly of the first difference.
"""
import os
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from omf import read_modules  # noqa: E402


def disasm(code, org):
    with tempfile.NamedTemporaryFile(delete=False) as f:
        f.write(code)
    try:
        return subprocess.run(["ndisasm", "-b16", "-o", str(org), f.name],
                              capture_output=True, text=True).stdout.splitlines()
    finally:
        os.unlink(f.name)


def main(obj, image, addr, segname="_TEXT"):
    addr = int(addr, 0)
    img = open(image, "rb").read()
    seg = next(s for m in read_modules(obj) for s in m.segments if s.name == segname)
    ours = bytes(seg.data)
    theirs = img[addr:addr + len(ours)]
    bad = [i for i in range(len(ours)) if not seg.fixed[i] and ours[i] != theirs[i]]
    if not bad:
        print(f"MATCH ({len(ours)} bytes at {addr:#x})")
        return 0
    print(f"DIFFER: {len(bad)} of {len(ours)} bytes, first at +{bad[0]:#x}")
    a, b = disasm(ours, addr), disasm(theirs, addr)
    for x, y in zip(a, b):
        mark = "  " if x.split()[1] == y.split()[1] else "!!"
        print(f"{mark} {x[:46]:46} | {y[10:]}")
    return 1


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
