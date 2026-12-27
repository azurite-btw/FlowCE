#!/bin/bash
# setup.sh: makes or refreshes the bench folder ~/Projects/flowce-bench, for a repository at ~/Projects/flowce. Run it again after adding a script.
# The scripts and lists there are links to this folder; what they make (builds, states, results) stays there, outside of git.
# Not in git, from a backup: nightly/CEdev-Linux-nightly.tar.gz (the 2026-11-22 nightly), ~/CEdev (the CE toolchain 15.0, or its release), the ROM (env.sh says where)
set -euo pipefail
S="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"; . "$S/env.sh"; mkdir -p "$KB"; cd "$KB"
mkdir -p emu/states host/bin out logs shots tmp/kl results ref nightly test-on-calculator/files
find . -type l ! -exec test -e {} \; -lname "$S/*" -exec rm {} + # (scripts that are gone)
(cd "$S"; find . -type f ! -name '*.patch' ! -path '*/__pycache__/*') | while read -r f; do mkdir -p "$(dirname "$f")"; [ -e "$f" ] && [ ! -L "$f" ] && { echo "kept, not a link: $f"; continue; }; ln -sf "$S/${f#./}" "$f"; done

# the compiler: the nightly with version 15.0's headers (the nightly's C++ library is one src/toolchain_compat.h does not know)
if [ ! -d nightly/CEdev-v15headers ]; then
  if [ -f nightly/CEdev-Linux-nightly.tar.gz ] && [ -d ~/CEdev/include ]; then
    echo '24a92bb0a2c8dada5e9b3a06fc2c223128b76531265e9edb044e239b1a944be3  nightly/CEdev-Linux-nightly.tar.gz' | sha256sum -c -
    mkdir nightly/x; tar xzf nightly/CEdev-Linux-nightly.tar.gz -C nightly/x; mv nightly/x/CEdev nightly/CEdev-v15headers; rmdir nightly/x
    rm -r nightly/CEdev-v15headers/include; cp -r ~/CEdev/include nightly/CEdev-v15headers/include
  else echo 'MISSING: nightly/CEdev-Linux-nightly.tar.gz or ~/CEdev'; fi
fi

# the emulator, at the version all states were saved with. CACHE=1: also CEmu-cache, flash timed as revision M's cached one (a model)
emulator(){
  [ -x "$1/tests/autotester/cemu-headless" ] && return
  [ -d "$1" ] || { git clone -q https://github.com/CE-Programming/CEmu.git "$1"; git -C "$1" checkout -q 4c1b33b6; git -C "$1" submodule update -q --init core/debug/zdis; }
  grep -q 'include stdlib.h' "$1/core/Makefile" || sed -i 's/^CFLAGS = -Wall.*/&\nCFLAGS += -include stdlib.h/' "$1/core/Makefile"
  sed -i 's/-Werror=shadow/-Wno-shadow/' "$1/core/Makefile" "$1/tests/autotester/Makefile" # (its debugger's header does not pass)
  [ "$1" = CEmu ] || git -C "$1" apply "$S/cemu-cache.patch"
  make -s -j"$(nproc)" -C "$1/core" DEBUG_SUPPORT=1 && make -s -C "$1/tests/autotester" DEBUG_SUPPORT=1 cemu-headless # (debugging: install.py waits for what INST prints to the debug console)
}
emulator CEmu; [ -z "${CACHE:-}" ] || emulator CEmu-cache

[ -f "$KHICAS_ROM" ] || echo "MISSING: the ROM, $KHICAS_ROM"
[ -s ref/STATE ] || echo 'No reference build yet: see "A new computer" in tools/bench/README.md'
echo ready
