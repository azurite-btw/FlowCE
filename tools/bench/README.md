# The bench

The scripts that build, install, compare and time FlowCE, with their lists of problems. They run in `~/Projects/flowce-bench`, where `setup.sh` puts links to them; what they make (builds, emulator states, references) stays there, outside of git. Each script's first lines explain its arguments; [CLAUDE.md](../../CLAUDE.md) lists what to use for what.

A script is edited here or through its link (`sed -i` on a link replaces it by a file: use `--follow-symlinks`). After adding one, run `setup.sh` again.

## A new computer

**To keep from the old one** (not in git, and not to be put there):

| What | Where | Why |
|---|---|---|
| The compiler | `~/Projects/flowce-bench/nightly/CEdev-Linux-nightly.tar.gz` (57 MB) | the CE toolchain's nightly of 2026-11-22: nightlies are replaced, this one may be gone |
| Its headers | `~/CEdev` (146 MB) | toolchain 15.0; also on its releases page |
| The calculator's ROM | `~/Downloads/TI-84 Plus CE v5.4.0.rom` | TI's copyright: dump it from your own calculator, never publish it |
| The emulator's states | `~/Projects/flowce-bench/emu/states` (76 MB) | they hold the ROM too. `base` is the original FlowCE 3.0 (`aa2c5cb`, giac `95bfe97`), for comparisons; the others can be made again |
| The original's PC build | `~/Projects/flowce-bench/host/bin/hostgiac-orig` | the same, on the PC |

Copying the whole `flowce-bench` folder (1.1 GB) covers all but the headers and the ROM.

**Needed:** bash, git, make, g++, GNU binutils (`ld.bfd`), GNU coreutils, findutils, grep and sed, util-linux (`flock`), curl, Python 3.12 or later with Pillow.

**On Alpine Linux** (in use since 2026-12-26): its C library is musl, and the CE toolchain is built for glibc. So everything below runs in a Debian container that shares the home folder: `distrobox create --name flowce --image docker.io/library/debian:testing`, then `distrobox enter flowce`, and the packages above installed inside it.

**Steps**, tried from an empty home folder on Arch Linux (2026-12-26); the app came out byte-identical:

1. Put the compiler's archive, `~/CEdev` and the ROM where the table says.
2. Get the sources and set the bench up. It checks the archive, builds the emulator (CEmu at `4c1b33b6`) and says what is missing:

       git clone --recurse-submodules -b speed https://github.com/azurite-btw/FlowCE.git ~/Projects/flowce
       bash ~/Projects/flowce/tools/bench/setup.sh

3. Build both versions, the PC's and the app (1 to 2 minutes each):

       cd ~/Projects/flowce-bench; . ./env.sh
       HG_BUILD=$PWD/host SAN= OPT=-O2 bash ../flowce/tools/hostgiac/build.sh worktree
       ./build.sh

4. Install the app twice, as the build under test and as the reference (`<n>`: the build's number), and make that the reference:

       python3 install.py en-steps-p1111-v15-nightly dev shots
       python3 install.py en-steps-p1111-v15-nightly v<n> shots
       python3 check.py ref v<n>

5. Check that nothing differs: `NOBUILD=1 python3 check.py quick ui steps math`.

Before work goes on, in both repositories: `upstream` as a second remote ([tommyb3ll/FlowCE](https://github.com/tommyb3ll/FlowCE); giac's is in its README), a `gh auth login`, and the branch `speed` checked out in `src/giac` (a fresh clone leaves it on a bare commit).

## The Evo's tools

In `~/Projects/flowce-bench/evo-tools`, not in git; `evo/app/env.sh` looks for them there. 1.1 GB, all of it can be fetched again:

| What | Where | From |
|---|---|---|
| The compiler | `evo-tools/arm/root` | Arm GNU Toolchain 14.2.Rel1, `arm-none-eabi`, x86_64 Linux (developer.arm.com), extracted so that `bin` is in `root` |
| The emulated processor | `evo-tools/uc` | `python3 -m pip install --target uc unicorn==2.1.4` |
| rEVOluTIon, for its SDK | `evo/rEVOluTIon` in the repository's folder (ignored by git; a link will do) | [its repository](https://github.com/Adamkadaban/rEVOluTIon), `7484db9` |

On Alpine all of it runs in the container. The build also needs the PC build's tree (`hb.sh`). `flowce-bench/evo` holds what the build makes, and the released apps.

## Good to know

- An app built with toolchain 15.0 itself (`*-v15`) resets at its first key: use it for its size only.
- Times are for hardware before revision M, with parallel flash. `CACHE=1 bash setup.sh` also builds `CEmu-cache`, with the flash of revision M (a model): `CEMU_HEADLESS=$KB/CEmu-cache/tests/autotester/cemu-headless ./bench.sh <label> <state>`.
- Only the PC build named `worktree` takes giac edits that are not committed.
- The PC build with function times: build it with `SAN="-fno-omit-frame-pointer -no-pie" OPT="-O1 -fno-inline" HG_BUILD=$PWD/hostpg`, run it with `HOSTPROF=<file> LD_PRELOAD=$PWD/hostprof.so`, read it with `hostprof.py`.
- Flash lines used: `hist.py <state> <file> <out>`, then `hot.py <map> <hist files>`.
- `intcheck/check.py <PC build> corpus.txt <out>` (from its folder) checks giac's own integrals against the integrand, 1,112 of them in two lists (20 s), before FlowCE's own tables and corrections: a "wrong" there may be right in the app. `intcheck/selftest.py` checks the checker.
- `reader/` compares the line reader with the generated one; `problems/` holds the longer lists.
