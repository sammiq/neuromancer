#!/bin/sh
# Test the 8086 interpreter (src/common/cpu8086.c) used by ports:
#   regs    random register-form instructions, compared with the host CPU
#   memory  every addressing mode, string instructions (against the host
#           CPU), calls, the stack and the trap into site_handler
# Needs an x86-64 Linux host (the host CPU is the reference).
set -e
cd "$(dirname "$0")/.."
case "$(uname -s)-$(uname -m)" in
Linux-x86_64) ;;
*) echo "test_cpu: needs an x86-64 Linux host; skipped"; exit 0 ;;
esac
CC=${CC:-cc}
out=${TMPDIR:-/tmp}/neuro-cputest.$$
mkdir -p "$out"
trap 'rm -rf "$out"' EXIT
$CC -O1 -fsigned-char -Wno-builtin-declaration-mismatch -std=gnu89 \
    -Isrc/common -c src/common/cpu8086.c -o "$out/cpu8086.o"
for t in regs memory; do
    $CC -O1 -std=gnu99 -c tests/cpu8086/$t.c -o "$out/$t.o"
    $CC -no-pie "$out/$t.o" "$out/cpu8086.o" -o "$out/$t"
done
"$out/regs" "${1:-1000000}" 1 | tail -1
"$out/memory"
