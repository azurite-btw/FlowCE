#!/bin/bash
# hb.sh: the PC build, its errors only
cd ~/Projects/flowce-bench; HG_BUILD=$PWD/host SAN= OPT=-O2 flock /tmp/flowce-build.lock bash ../flowce/tools/hostgiac/build.sh worktree > tmp/hb.log 2>&1; grep -A3 'error' tmp/hb.log | head -${1:-12}
