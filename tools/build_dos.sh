#!/bin/sh
# Build NEURO.EXE from source, and compare it with the original if present.
#
# Inputs:  src/common (portable C), src/dos (DOS-only C, assembly, data,
#          layout), src/dos/content/*.inc (the game's own
#          text, music and tables, never committed), tools/MSC50 (cl, link,
#          exepack, SLIBCE.LIB) and tools/MASM50.  The original EXE is not
#          read, except to create src/dos/content once:
#              tools/build_dos.sh --export-content
#          and for the final comparison when orig/dos/neuro.exe exists.
# Outputs: work/build/NEURO.EXE (unpacked) and work/build/NEUROP.EXE (packed)
set -e
root=$(cd "$(dirname "$0")/.." && pwd)
b=$root/work/build
msc=$root/tools/msc.sh
mkdir -p "$b"

export_opt=
if [ "$1" = "--export-content" ]; then
    [ -f "$root/work/dos/neuro_unp.exe" ] || "$root/tools/extract_dos.sh"
    export_opt="--export-content $root/work/dos/neuro_unp.exe"
fi

# Compiler flags Interplay used (confirmed by byte-matching): small model,
# no stack checks.  Optimisation differs per original source file, so each
# .c file names its own switches on a "/* cflags: ... */" first line.
CFLAGS="/c /Gs /Zl /Fa"     # plus /AS unless the file names a model

# Compile reconstructed C to assembly listings (spliced into the scaffold).
mkdir -p "$b/c"
cd "$b/c"
rm -f ./*.asm ./*.obj ./*.ASM ./*.C ./*.H ./*.h
# src/common: the game's portable C (port.h picks DOS from MSC's MSDOS);
# src/dos: C only the DOS version has
for h in "$root"/src/common/*.h; do
    cp "$h" "$(basename "$h" | tr a-z A-Z)"
done
listings=""
for src in "$root"/src/common/*.c "$root"/src/dos/*.c; do
    [ -e "$src" ] || continue
    base=$(basename "$src" .c | tr a-z A-Z)
    cp "$src" "$base.C"
    extra=$(sed -n '1s|^/\* cflags: *\(.*[^ ]\) *\*/$|\1|p' "$src")
    [ -n "$extra" ] || { echo "$src: first line must be /* cflags: ... */"; exit 1; }
    model=/AS
    case " $extra " in *" /A"*) model= ;; esac
    "$msc" cl $CFLAGS $model $extra /IC:\\INCLUDE "$base.C" > "$base.log" 2>&1
    lst=$(ls | grep -i "^$base.asm$" || true)
    [ -n "$lst" ] || { cat "$base.log"; exit 1; }
    listings="$listings $b/c/$lst"
done

# Hand-written assembly sources are spliced the same way as the listings.
mkdir -p "$b/asm"
rm -f "$b"/asm/*
for src in "$root"/src/dos/*.asm; do
    [ -e "$src" ] || continue
    cp "$src" "$b/asm/"
    listings="$listings $b/asm/$(basename "$src")"
done

python3 -I "$root/tools/scripts/gen_blob_asm.py" "$root/src/layout.json" \
    "$root/src/dos" "$b/BLOB.ASM" \
    --content "$root/src/dos/content" $export_opt $listings

cd "$b"
rm -f blob.obj neuro.exe neurop.exe
"$msc" masm /Mx BLOB.ASM\; > masm.log 2>&1 || { cat masm.log; exit 1; }
grep -q ' 0 Severe' masm.log || { cat masm.log; exit 1; }
# the C run-time library supplies start-up, NULL, the stack and the
# library routines, as it did for Interplay
"$msc" link /NOI /MAP BLOB.OBJ,NEURO.EXE,NEURO.MAP,C:\\LIB\\SLIBCE.LIB\; > link.log 2>&1
[ -f neuro.exe ] || { cat link.log; exit 1; }

# LINK's relocation order follows our module's records, not the original
# modules'; EXEPACK keeps whatever order it is given, so set the original's
python3 -I "$root/tools/scripts/order_relocs.py" neuro.exe "$root/src/layout.json" \
    "$root/src/dos/relocs.txt"

# Interplay packed with the stand-alone EXEPACK.EXE (not LINK /E).
"$msc" exepack NEURO.EXE NEUROP.EXE > exepack.log 2>&1
# The shipped file has 0x006B in the MZ checksum word; EXEPACK writes 0 and it
# is not a valid checksum, so it was set afterwards by some other tool.
python3 -I -c '
import sys
p=sys.argv[1]; d=bytearray(open(p,"rb").read()); d[0x12:0x14]=b"\x6b\x00"; open(p,"wb").write(d)' neurop.exe

if [ ! -f "$root/orig/dos/neuro.exe" ]; then
    echo "built work/build/NEUROP.EXE (no original to compare with)"
    exit 0
fi
[ -f "$root/work/dos/neuro_unp.exe" ] || "$root/tools/extract_dos.sh"
echo "== load image vs unpacked original"
python3 -I "$root/tools/scripts/cmpexe.py" neuro.exe "$root/work/dos/neuro_unp.exe" --ignore-tail || true
echo "== packed EXE vs original"
if cmp -s neurop.exe "$root/orig/dos/neuro.exe"; then
    echo "IDENTICAL"
else
    echo "DIFFERENT: $(cmp -l neurop.exe "$root/orig/dos/neuro.exe" | wc -l) bytes"
    exit 1
fi
