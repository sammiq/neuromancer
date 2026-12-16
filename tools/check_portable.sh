#!/bin/sh
# check_portable.sh: compile src/common for a non-DOS target with the host's
# C compiler (syntax and types only; there is no port to link with yet).
# The DOS build (tools/build_dos.sh) checks the PLAT_DOS side.
#   CC=clang tools/check_portable.sh     another compiler
#   tools/check_portable.sh -Wall        extra options are passed on
set -e
root=$(cd "$(dirname "$0")/.." && pwd)
cc=${CC:-cc}
status=0
for f in "$root"/src/common/*.c; do
    # the game redeclares library functions K&R style (memcpy and so on),
    # as MSC 5.0 allowed; any other warning fails the check
    "$cc" -fsyntax-only -std=gnu89 -Werror -Wno-builtin-declaration-mismatch \
        -Wno-unknown-warning-option -I"$root/src/common" "$@" "$f" || status=1
done
[ $status = 0 ] && echo "src/common: OK for a non-DOS target"
exit $status
