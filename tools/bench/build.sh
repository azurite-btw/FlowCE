#!/bin/bash
# Builds the repo's working tree here: build.sh [variant=en-steps-p1111-v15-nightly] (the repo's tools/dev/build.sh; output: out/<variant>)
export KB="$(cd "$(dirname "$0")" && pwd)"; exec flock /tmp/flowce-build.lock bash "${REPO:-$HOME/Projects/flowce}/tools/dev/build.sh" "$@"
