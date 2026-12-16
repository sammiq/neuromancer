#!/bin/sh
# Test the C versions of the room blocks' and site scripts' 8086 code
# (src/common/scripts.c) against that code run in the interpreter
# (src/common/cpu8086.c): every routine, many random starting states, the
# whole data segment and every call to site_handler compared.
# Needs your unpacked NEURO.EXE and resources (tools/extract_dos.sh): the
# test reads them at run time and holds nothing of the game itself.
#   tools/test_scripts.sh [IMAGE [RESDIR [TRIALS]]]
set -e
cd "$(dirname "$0")/.."
image=${1:-work/dos/neuro_image.bin}
resdir=${2:-work/dos/res/dec}
if [ ! -f "$image" ] || [ ! -d "$resdir" ]; then
    echo "test_scripts: no $image or $resdir (run tools/extract_dos.sh first); skipped"
    exit 0
fi
CC=${CC:-cc}
out=${TMPDIR:-/tmp}/neuro-scripttest.$$
mkdir -p "$out"
trap 'rm -rf "$out"' EXIT
flags="-O1 -fsigned-char -fno-strict-aliasing -Wno-builtin-declaration-mismatch -std=gnu89 -Isrc/common"
$CC $flags -c src/common/cpu8086.c -o "$out/cpu8086.o"
$CC $flags -DSCRIPTS_TEST -c src/common/scripts.c -o "$out/scripts.o"
$CC -O1 -std=gnu99 -c tests/scripts/compare.c -o "$out/compare.o"
# the image, and the game's variables at their DS offsets in it
nm -u "$out/scripts.o" "$out/cpu8086.o" | awk '{print $NF}' | sort -u > "$out/undef"
awk -v list="$out/undef" '
    BEGIN { while ((getline n < list) > 0) want[n] = 1
        print ".bss\n.balign 16\n.globl dos_image\ndos_image:\n.zero 0x60000"
        print ".globl ds_arena\n.set ds_arena, dos_image + 0x45dc0" }
    $2 ~ /^DS:/ { n = substr($1, 2); if ((n in want) && !(n in done)) {
        done[n] = 1
        printf ".globl %s\n.set %s, dos_image + 0x45dc0 + 0x%s\n", n, n, substr($2, 4) } }
' src/dos/symbols.txt > "$out/vars.S"
$CC -c "$out/vars.S" -o "$out/vars.o"
$CC -no-pie "$out/compare.o" "$out/scripts.o" "$out/cpu8086.o" "$out/vars.o" -o "$out/compare"
"$out/compare" "$image" "$resdir" "${3:-2000}"
