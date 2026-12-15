#!/bin/sh
# Run an MSC 5.0 / MASM 5.0 tool under emu2.
#   C: = tools/MSC50, M: = tools/MASM50, D: = current directory (default drive)
# emu2 does not pass PATH/INCLUDE/LIB through to DOS, so give paths explicitly
# and use "cl /c" + "link" separately (cl cannot find LINK.EXE by itself).
#
#   tools/msc.sh cl /c /AS /IC:\\INCLUDE FOO.C
#   tools/msc.sh link /NOI /MAP FOO.OBJ,FOO.EXE,FOO.MAP,C:\\LIB\\SLIBCE.LIB\;
#   tools/msc.sh masm /Mx FOO.ASM\;
#
# emu2 is taken from PATH; set EMU2 to use another.
set -e
here=$(cd "$(dirname "$0")" && pwd)
tool=$(echo "$1" | tr a-z A-Z); shift
case $tool in
  MASM) exe=$here/MASM50/BIN/MASM.EXE ;;
  *)    exe=$here/MSC50/BIN/$tool.EXE ;;
esac
exec env EMU2_DRIVE_C="$here/MSC50" EMU2_DRIVE_M="$here/MASM50" EMU2_DRIVE_D="$PWD" \
  EMU2_DEFAULT_DRIVE=D "${EMU2:-emu2}" "$exe" "$@" </dev/null
