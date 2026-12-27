#!/bin/bash
# Same answers on the PC? pccmp.sh <old binary> <new binary>: every corpus of tools/hostgiac as calculator input (~2,300 problems), in 12 parts.
cd "$(dirname "$0")"; H=$HOME/Projects/flowce/tools/hostgiac; D=$PWD/results/pccmp; mkdir -p "$D"
awk -F' *; *' '/^#/||!NF{next} FNR==1{} {k=$1}
 k=="int"{print "integrate(" $2 ",x)";next} k=="defint"{print "integrate(" $2 ",x," $3 "," $4 ")";next} k=="diff"{print "diff(" $2 ",x)";next}
 k=="solve"{print "solve(" $2 ",x)";next} k=="lim"||k=="limit"{print "limit(" $2 ",x," $3 ")";next} NF==1{print}' \
 "$H"/corpus_calc1_web.txt "$H"/corpus_calc23.txt "$H"/corpus_calc23_web.txt "$H"/corpus_holdout.txt "$H"/corpus_gen_*.txt "$H"/exprs_{cases,catalog,more,default,extra}.txt | grep -v 'ran[mvd]' | awk '!s[$0]++' > "$D/all"
split -n r/12 -d "$D/all" "$D/in."
for b in old new; do B=$([ $b = old ] && echo "$1" || echo "$2"); s=$(date +%s%N)
  for i in "$D"/in.??; do (cd /tmp; timeout 200 "$B" -p -k -f "$i" 2>/dev/null > "$i.$b") & done; wait; echo "$b: $(( ($(date +%s%N)-s)/1000000 )) ms, $(cat "$D"/in.??.$b | grep -c ' -> ') answers of $(wc -l < "$D/all")"; done
for i in "$D"/in.??; do diff "$i.old" "$i.new"; done | tee "$D/diff" | grep -c '^>'; head -${3:-30} "$D/diff" | cut -c1-300
