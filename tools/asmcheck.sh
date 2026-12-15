#!/bin/sh
# asmcheck.sh FILE.asm [FUNC]: assemble one hand-written source with MASM 5.0
# and compare its PROCs with the user's original (unpacked) image.
set -e
root=$(cd "$(dirname "$0")/.." && pwd)
t=$root/work/asmcheck
mkdir -p "$t"
base=$(basename "$1" .asm | tr a-z A-Z)
# the build's rewrite for and/or/xor with a 16-bit immediate (see
# logic_imm16 in gen_blob_asm.py) applies here too; "name ORIGINAL" (data
# taken from the EXE at build time) becomes a bare label, so it must come
# after every object the code addresses
python3 -I -c '
import sys; sys.path.insert(0, sys.argv[1])
from gen_blob_asm import logic_imm16
import re
src = open(sys.argv[2]).read().split("\n")
src = [re.sub(r"^(\w+)\s+ORIGINAL\s*$", r"\1 LABEL BYTE", l, flags=re.I) for l in src]
open(sys.argv[3], "w").write("\n".join(logic_imm16(src)))' "$root/tools/scripts" "$1" "$t/$base.ASM"
cd "$t"
rm -f "$base.OBJ" "$(echo $base | tr A-Z a-z).obj"
"$root/tools/msc.sh" masm /Mx "$base.ASM"\; > "$base.log" 2>&1 || true
obj=$(ls | grep -i "^$base.obj$" || true)
if [ -z "$obj" ] || ! grep -q ' 0 Severe' "$base.log"; then
    grep -v '^ *$' "$base.log"; exit 1
fi
python3 -I "$root/tools/scripts/objcmp.py" "$t/$obj" "$root/work/dos/neuro_image.bin" "$root/src/dos" $2
