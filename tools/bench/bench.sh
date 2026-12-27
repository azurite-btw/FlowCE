#!/bin/bash
# Times problems.txt on the emulated calculator (emulated ms, enter to answer; the same on every run).
# Usage: bench.sh <label> [state=base] [problem file]    Compare: compare.py <label1> <label2>
set -eu; cd "$(dirname "$0")"; . ./env.sh
L=$1; S=${2:-base}; P=${3:-problems.txt}; D=results/$L; mkdir -p "$D/parts"; rm -f "$D"/parts/*
grep -v '^#' "$P" | awk 'NF' | awk -v d="$D/parts" '{f=sprintf("%s/%03d",d,NR); print > f; close(f)}'
ls "$D"/parts/??? | xargs -P "${JOBS:-12}" -I{} sh -c \
  'python3 "$HOME/Projects/flowce/tools/emu/batch.py" '"$S"' {}.out {} -r 1 -t 90 -b "$KB/host/bin/hostgiac-worktree" >{}.log 2>&1 || echo "failed: {}"'
cat "$D"/parts/*.out > "$D/times.txt"
grep -hE '^(DIFF|HANG|TIMEOUT|    )' "$D"/parts/*.diff > "$D/problems.txt" || true
awk -F'@@' '{n++; s+=$NF} END{printf "%d problems, %.1f s emulated in all\n", n, s/1000}' "$D/times.txt"
