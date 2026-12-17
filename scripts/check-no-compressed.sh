#!/usr/bin/env bash
# Check that objects, archives or ELF files hold no 16-bit instruction, for
# the library build without compressed instructions (rv32imaf, the H41x's
# V5F). Disassembles with C, Zcf and XW all on, so any 16-bit encoding shows
# as one, and counts each instruction by its length; anything the
# disassembler cannot decode counts as a failure as well.
#
#   scripts/check-no-compressed.sh <llvm-objdump> <file>...
#
# Prints the counts per file and exits 1 if any file has a 16-bit or an
# undecodable instruction, or cannot be disassembled. (picolibc's libm.a is
# an empty stub: 0 instructions is fine.)
set -euo pipefail

OBJDUMP=${1:?llvm-objdump}
shift
[ $# -gt 0 ] || { echo "no files given" >&2; exit 2; }

bad=0
for f in "$@"; do
  # "   a: 4509      	li	a0, 0x2": 4 hex digits a 16-bit instruction, 8 a 32-bit one.
  dis=$("$OBJDUMP" -d --mattr=+c,+zcf,+xwchc "$f")
  read -r n32 n16 nunknown < <(printf '%s\n' "$dis" | awk '
    /^ *[0-9a-f]+: [0-9a-f]+ / {
      if ($0 ~ /<unknown>/) u++
      else if (length($2) == 4) c++
      else if (length($2) == 8) w++
      else u++
    }
    END { printf "%d %d %d\n", w, c, u }')
  printf '%s: %d 32-bit, %d 16-bit, %d undecodable\n' "$f" "$n32" "$n16" "$nunknown"
  if [ "$n16" -ne 0 ] || [ "$nunknown" -ne 0 ]; then
    bad=1
  fi
done
exit $bad
