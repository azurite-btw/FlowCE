#!/bin/bash
# Builds FlowCE on Linux from the working tree, committed or not (new files too).
# Each repo's working tree is snapshotted into a commit at refs/devbuild/snapshot (index and branch
# untouched) and built in $KB by wsl_build_v15.sh.
# Usage: build.sh [variant=en-steps-p1111-v15-nightly]   Output: $KB/out/<variant>
#   en-steps-p<series><vectors><stats><diffeq>-v15[-nightly]: the packs, each 0 or 1
# KB: the build folder; CEDEV15, CEDEVN: the v15 and nightly toolchains
set -euo pipefail
export GIT_AUTHOR_NAME=devbuild GIT_AUTHOR_EMAIL=devbuild@localhost GIT_COMMITTER_NAME=devbuild GIT_COMMITTER_EMAIL=devbuild@localhost # (local snapshots only)
export KB="${KB:-$HOME/Projects/flowce-bench}" CEDEV15="${CEDEV15:-$HOME/CEdev}"
# nightly compiler and libraries with v15.0 headers: the 2026-11-22 nightly moved to libc++, which src/toolchain_compat.h does not know
export CEDEVN="${CEDEVN:-$KB/nightly/CEdev-v15headers}"
REPO="$(cd "$(dirname "$0")/../.." && pwd)"; VARIANT="${1:-en-steps-p1111-v15-nightly}"
snapshot() {
  local idx tree commit; idx=$(mktemp -u)
  tree=$(cd "$1" && GIT_INDEX_FILE=$idx git read-tree HEAD && GIT_INDEX_FILE=$idx git add -A . && GIT_INDEX_FILE=$idx git write-tree)
  rm -f "$idx"
  commit=$(git -C "$1" commit-tree "$tree" -p HEAD -m "devbuild snapshot")
  git -C "$1" update-ref refs/devbuild/snapshot "$commit"; echo "$commit"
}
giac=$(snapshot "$REPO/src/giac"); super=$(snapshot "$REPO")
case "$VARIANT" in *-nightly) export NIGHTLY=1; VARIANT=${VARIANT%-nightly} ;; esac
exec bash "$REPO/tools/dev/wsl_build_v15.sh" "$REPO" "$VARIANT" "$super" "$giac"
