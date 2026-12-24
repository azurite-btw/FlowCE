#!/bin/bash
# The step-by-step build's pack combinations (3.0): builds each (series, vectors, statistics,
# differential equations: makefile SERIES VECTORS STATS DIFFEQ) from the current working tree and
# writes their sizes to $KB/out/packs-sizes.txt: code, _DEMO.bin bytes, the link's inline threshold,
# fits or too-big. A combination fits when its app is at most 2,818,045 B (43 flash pages: INST's
# limit). The link inlines at 50 (makefile LTOINL); a combination too big at 50 is built again at 0, -10,
# -20, then -30 (less inlining: smaller, slower, the same answers; the size is not
# monotonic in it: the series pack alone is smallest at -20, 2026-11-27). Still too big: -20, then -30,
# with BARRETT=1 (makefile: tommath's Barrett reduction only, 7.6 KB less; prime tests of very large
# numbers slower), so the default and the others keep the full speed.
# usage: tools/dev/packs_build.sh [codes...]   (default: all 16)
set -u
cd "$(dirname "$0")/../.."
SIZES=${KB:-$HOME/Projects/flowce-bench}/out/packs-sizes.txt
MAX=2818045
codes=${*:-0000 0001 0010 0011 0100 0101 0110 0111 1000 1001 1010 1011 1100 1101 1110 1111}
: > "$SIZES"
for c in $codes; do
  size="" inl=""
  for i in 50 0 10 20 30 20b 30b; do
    v="en-steps-p$c-v15-nightly"
    [ "$i" = 50 ] || v="en-steps-p$c-i$i-v15-nightly"
    line=$(bash tools/dev/build.sh "$v" 2>&1 | grep -E '\[build\] (OK|FAILED)' | tail -1)
    size=$(printf '%s' "$line" | grep -o '_DEMO.bin=[0-9]*' | cut -d= -f2)
    inl=$([ "$i" = 50 ] || [ "$i" = 0 ] && echo "$i" || echo "-$i")
    [ -n "$size" ] && [ "$size" -le "$MAX" ] && break
    [ -n "$size" ] && [ "$size" -gt $((MAX + 80000)) ] && break # (far too big: less inlining saves about 60 KB)
  done
  if [ -z "$size" ]; then echo "$c FAILED" | tee -a "$SIZES"; continue; fi
  fits=$([ "$size" -le "$MAX" ] && echo fits || echo too-big)
  echo "$c $size $inl $fits" | tee -a "$SIZES"
done
