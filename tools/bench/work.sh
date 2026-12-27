#!/bin/bash
# work.sh <function> [part...]: an analysis' work as text (PC build), all its parts without names
H=~/Projects/flowce-bench/host/bin/hostgiac-worktree; q=$1; shift; b=$($H -A -e "$q" | wc -l)
[ $# = 0 ] && set -- "Vertex form" Domain Intercepts Symmetry Asymptotes Joins Slope Extrema Concavity
for p in "$@"; do echo "#### $p  $q"; WORK=$p $H -A -e "$q" | tail -n +$((b+1)); done
