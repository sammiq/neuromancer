"""Extract (and decompress) resources from the DOS NEURO1.DAT / NEURO2.DAT.

The resource directory lives in the data segment of the *unpacked* NEURO.EXE as
22-byte records: char name[14]; uint32 offset; uint32 size.  The NEURO1.DAT table
starts at the "R1.BIH" record, the NEURO2.DAT table at "COPEN0.BIH".

BIH/ANH/TXH resources are Huffman-compressed (see dehuff.py); they are written
to <out>/dec.  Every resource is also written raw to <out>/raw.

usage: python3 -I dos_resources.py NEURO_UNPACKED.EXE ORIG_DOS_DIR OUT_DIR
"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dehuff import dehuff  # noqa: E402

TABLES = ((b"R1.BIH", "neuro1.dat"), (b"COPEN0.BIH", "neuro2.dat"))
COMPRESSED = {"BIH", "ANH", "TXH"}


def read_table(exe, first):
    p = exe.find(first + b"\0")
    if p < 0:
        raise SystemExit(f"table start {first!r} not found (is the EXE unpacked?)")
    while True:
        name = exe[p:p + 14].split(b"\0")[0]
        if not re.fullmatch(rb"[A-Z0-9_]+\.[A-Z]{3}", name):
            return
        off, size = struct.unpack("<II", exe[p + 14:p + 22])
        yield name.decode(), off, size
        p += 22


def main(exe_path, dat_dir, out):
    exe = open(exe_path, "rb").read()
    raw_dir, dec_dir = os.path.join(out, "raw"), os.path.join(out, "dec")
    os.makedirs(raw_dir, exist_ok=True)
    os.makedirs(dec_dir, exist_ok=True)
    with open(os.path.join(out, "resources.tsv"), "w") as idx:
        idx.write("dat\tname\toffset\tsize\tunpacked\n")
        for first, dat in TABLES:
            data = open(os.path.join(dat_dir, dat), "rb").read()
            used = 0
            for name, off, size in read_table(exe, first):
                blob = data[off:off + size]
                used += size
                open(os.path.join(raw_dir, name), "wb").write(blob)
                unpacked = ""
                if name.rsplit(".", 1)[1] in COMPRESSED:
                    dec = dehuff(blob)
                    open(os.path.join(dec_dir, name), "wb").write(dec)
                    unpacked = str(len(dec))
                idx.write(f"{dat}\t{name}\t{off:#x}\t{size}\t{unpacked}\n")
            status = "ok" if used == len(data) else f"MISMATCH ({used} of {len(data)} bytes)"
            print(f"{dat}: {status}")


if __name__ == "__main__":
    main(*sys.argv[1:4])
