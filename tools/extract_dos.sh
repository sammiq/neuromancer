#!/bin/sh
# Regenerate work/dos from orig/dos: unpack the EXEPACKed NEURO.EXE and extract
# + decompress every resource from the two DAT files.
set -e
root=$(cd "$(dirname "$0")/.." && pwd)
out=$root/work/dos
mkdir -p "$out"
/home/sam/Projects/exepack/target/release/exepack -d "$root/orig/dos/neuro.exe" "$out/neuro_unp.exe"
# load image without the MZ header (header size is in paragraphs at offset 8)
python3 -I -c '
import sys,struct
d=open(sys.argv[1],"rb").read(); h=struct.unpack("<H",d[8:10])[0]*16
open(sys.argv[2],"wb").write(d[h:])' "$out/neuro_unp.exe" "$out/neuro_image.bin"
python3 -I "$root/tools/scripts/dos_resources.py" "$out/neuro_unp.exe" "$root/orig/dos" "$out/res"
