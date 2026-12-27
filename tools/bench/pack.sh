#!/bin/bash
# pack.sh <n>: packs the current build as test-on-calculator/FlowCE-speed-<n>.b84 with the loose files in files/ (the previous set: files-<n-1>), and checks the bundle
set -euo pipefail; cd "$(dirname "$0")"; . ./env.sh; n=$1; O=$PWD/out/en-steps-p1111-v15-nightly; D=test-on-calculator
[ ! -e "$D/FlowCE-speed-$n.b84" ] || { echo "build $n exists"; exit 1; }
# the sources of out/ are those of the tree now (a failed build leaves the last one there; docs may differ)
R=../flowce; read -r a b <"$O/SNAPSHOT"
for x in "$R $a src/*.cc src/*.c src/*.h src/*.inc makefile tools/dev" "$R/src/giac $b ."; do set -f; set -- $x; d=$1 c=$2; shift 2; i=$(mktemp -u); t=$(cd "$d"; export GIT_INDEX_FILE=$i; git read-tree HEAD; git add -A .; git write-tree); rm -f "$i"; git -C "$d" diff --quiet "$c" "$t" -- "$@" || { echo "out/ was not built from the present sources: run check.py full"; exit 1; }; set +f; done
mv "$D/files" "$D/files-$((n-1))"; mkdir "$D/files"; cp "$O"/AppIns*.8xv ../flowce/app_tools/INST.8xp "$D/files/"
cb=${CONVBIN:-$(ls -d $PWD/nightly/*/bin/convbin | head -1)}; cd "$D/files"; a=(); for f in *; do a+=(-i "$f"); done; "$cb" -j 8x -k b84 "${a[@]}" -o "../FlowCE-speed-$n.b84"
python3 - "../FlowCE-speed-$n.b84" <<'P'
import sys,zipfile,os
z=zipfile.ZipFile(sys.argv[1]); d={os.path.basename(i):z.read(i) for i in z.namelist()}; f={i:open(i,'rb').read() for i in os.listdir('.')}
miss=[i for i in f if d.get(i)!=f[i]]; print(len(f),'files, bundle', 'matches' if not miss else f'DIFFERS: {miss}'); sys.exit(bool(miss))
P
