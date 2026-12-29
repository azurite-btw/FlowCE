#!/bin/bash
# check.sh [folder]: all that the CE's `check.py full` asks, of out/flowce.evapp and the CE's state "dev" (build and install both first): screens,
# every key, quick presses, answers. 20 minutes; what differs: <folder>/screens.txt and screens/, answers.res, known.res. README.md says what is known to differ.
set -e; cd "$(dirname "$0")/../.."; . evo/app/env.sh; O=${1:-$ET/check}; mkdir -p "$O"
python3 evo/app/ce_tests.py "$O" > "$O/parts.txt"
python3 evo/app/compare_ce.py -j ${JOBS:-17} -o "$O/screens" "$O/all.txt" > "$O/screens.txt"; tail -1 "$O/screens.txt"
python3 evo/app/keytest.py | tee "$O/keys.txt" || true
python3 evo/app/quick.py > "$O/quick.txt" || true; tail -1 "$O/quick.txt"
python3 evo/app/answers.py -j 16 -t 60 -o "$O/answers.res" "$O/answers.txt"
python3 evo/app/answers.py -j 16 -t 60 -o "$O/known.res" tools/hostgiac/known.txt
