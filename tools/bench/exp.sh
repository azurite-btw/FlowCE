#!/bin/bash
# exp.sh <label> [variant]: builds the working tree, installs it as state x-<label>, prints emulated ms of answers (problems.txt) and steps (tmp/exp-steps.txt)
cd "$(dirname "$0")"; . ./env.sh; L=$1; V=${2:-en-steps-p1111-v15-nightly}; . ./env.sh
rm -f src15n/obj/lto.*
./build.sh $V | cut -c1-150; python3 install.py $V x-$L shots >/dev/null || exit 1
JOBS=3 ./bench.sh x-$L x-$L; JOBS=3 python3 stepbench.py x-$L tmp/exp-steps.txt tmp/exp-$L.sb
