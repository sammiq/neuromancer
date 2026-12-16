#!/bin/sh
# Test the music driver (src/common/sound.c) used by ports against the DOS
# driver's own code, run in the 8086 interpreter: every song, then songs
# switched at random, comparing the speaker and the voices every tick.
# Needs your unpacked NEURO.EXE (tools/extract_dos.sh): the test reads it
# at run time and holds nothing of the game itself.
set -e
cd "$(dirname "$0")/.."
image=${1:-work/dos/neuro_image.bin}
if [ ! -f "$image" ]; then
    echo "test_sound: no $image (run tools/extract_dos.sh first); skipped"
    exit 0
fi
CC=${CC:-cc}
out=${TMPDIR:-/tmp}/neuro-soundtest.$$
mkdir -p "$out"
trap 'rm -rf "$out"' EXIT
flags="-O1 -fsigned-char -Wno-builtin-declaration-mismatch -std=gnu89 -Isrc/common"
$CC $flags -DCPU_TEST_PORTS -c src/common/cpu8086.c -o "$out/cpu8086.o"
$CC $flags -c src/common/sound.c -o "$out/sound.o"
$CC -O1 -std=gnu99 -c tests/sound/driver.c -o "$out/driver.o"
$CC -no-pie "$out/driver.o" "$out/cpu8086.o" "$out/sound.o" -o "$out/driver"
"$out/driver" "$image" "${2:-20000}" | tail -1
