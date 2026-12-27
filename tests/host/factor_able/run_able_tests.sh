#!/bin/bash
# Which problems offer steps: cases.txt (problem, tab, 1 or 0) against the PC build's -Q. Usage: run_able_tests.sh <binary>. Exit status 1: some differ
cd "$(dirname "$0")"; T=$(mktemp); trap 'rm -f "$T"' EXIT
grep -v '^#' cases.txt | grep . | cut -f1 > "$T"
diff <(grep -v '^#' cases.txt | grep . | awk -F'\t' '{print $2"  "$1}') <("$1" -Q -f "$T") && echo "able: $(wc -l < "$T") cases, all as listed"
