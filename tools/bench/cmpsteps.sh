#!/bin/bash
# cmpsteps.sh <old binary> <new binary> [problem file]: the steps' text of every problem, 6 at a time; differing ones to tmp/cs/diff
cd ~/Projects/flowce-bench; F=${3:-stepcorpus/steps-corpus.txt}; rm -rf tmp/cs; mkdir -p tmp/cs/a tmp/cs/b; export A=$1 B=$2
one(){ n=${1%%$'\t'*}; e=${1#*$'\t'}; for k in a b; do b=$A; x=; [ $k = b ] && b=$B && x=$EXP; ASAN_OPTIONS=detect_leaks=0 STEPS_ALARM_MS=3000 timeout 8 env $x $b -S -e "$e" 2>&1 | sed -E 's/, [0-9]+ ms\]/]/' > tmp/cs/$k/$n; done; }
export -f one
awk '{printf "%05d\t%s\n",NR,$0}' $F | tr '\n' '\0' | xargs -0 -P 6 -I{} bash -c 'one "$1"' _ {}
diff -r tmp/cs/a tmp/cs/b > tmp/cs/diff; echo "$(ls tmp/cs/a | wc -l) problems, $(grep -c '^diff' tmp/cs/diff) differ; with steps: $(grep -lr '\[ok' tmp/cs/a | wc -l) -> $(grep -lr '\[ok' tmp/cs/b | wc -l)"
