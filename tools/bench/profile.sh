#!/bin/bash
# Where the calculator spends its time on one input. Usage: profile.sh '<input>' [profile.py options: -i MS -t S -n TOP]
cd "$(dirname "$0")"; . ./env.sh; f=$(mktemp); trap 'rm -f "$f"' EXIT; printf '%s\n' "$1" > "$f"; shift
python3 ./profile.py "${STATE:-base}" "$f" "$@"
