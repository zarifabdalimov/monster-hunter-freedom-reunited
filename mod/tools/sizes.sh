#!/bin/bash
# Compile the changed units and compare their sections with the original ones.   mod/tools/sizes.sh <unit file>...
D=build/host-binutils/mips-ps2-decompals-objdump
O=""; for f in "$@"; do O="$O build/ULES01213/$f.o"; done
mod/build.sh ninja $O | grep -iE -A6 'error|FAILED' | head -${LINES_MAX:-60}
for f in "$@"; do
  a=$((16#$(basename "$f" | sed -E "s/unit_([0-9A-F]{8}).*/\1/"))); b=$((16#$(ls "$(dirname "$f")" | sed -nE "s/^unit_([0-9A-F]{8})\..*/\1/p" | sort -u | grep -A1 "$(basename "$f" | cut -c6-13)" | tail -1)))
  n=$($D -h "build/ULES01213/$f.o" | awk '$2==".text"{print $3}' | while read x; do echo $((16#$x)); done | awk '{s+=int(($1+7)/8)*8}END{print s}')
  echo "$f code $n of $((b-a)), left $((b-a-n)); data: $($D -h "build/ULES01213/$f.o" | awk '$2 ~ /^\.(ro)?data/{printf "%s ",$3}')"
done
