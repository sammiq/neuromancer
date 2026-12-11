"""Find which modules of an OMF library appear in a DOS image, and where.
usage: libscan.py IMAGE.BIN LIB [text_seg_end]"""
import sys, re, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from omf import read_modules

def pattern(seg):
    return b''.join(b'.' if seg.fixed[i] else re.escape(bytes([seg.data[i]])) for i in range(seg.length))

def main(img_path, lib, text_end=0xfd00):
    img = open(img_path, 'rb').read()
    text = img[:text_end]
    hits = []
    for m in read_modules(lib):
        for s in m.segments:
            if s.name != '_TEXT' or s.length < 6:
                continue
            found = [x.start() for x in re.finditer(pattern(s), text, re.S)]
            if found:
                hits.append((found, s.length, m.name))
    for found, ln, name in sorted(hits):
        print(f"{found[0]:05x}-{found[0]+ln:05x} {name}{' (also ' + ','.join(hex(f) for f in found[1:]) + ')' if len(found) > 1 else ''}")

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2], *(int(a, 0) for a in sys.argv[3:]))
