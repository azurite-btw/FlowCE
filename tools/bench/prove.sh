#!/bin/bash
# prove.sh save|cmp: keeps the binaries of the smallest and the fullest pack set, or rebuilds and compares them byte for byte (dead code removed = identical)
cd "$(dirname "$0")"; . ./env.sh; mkdir -p tmp/prove; rc=0
for p in ${2:-0000 1111}; do v=en-steps-p$p-v15-nightly; rm -f out/$v/_DEMO.bin; ./build.sh $v | grep -E 'OK|FAILED|error|room|unknown' | cut -c1-160
  [ "$1" = save ] && cp out/$v/_DEMO.bin tmp/prove/$p.bin; cmp out/$v/_DEMO.bin tmp/prove/$p.bin && echo "$p identical" || rc=1; done; exit $rc
