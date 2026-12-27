#!/bin/bash
# reader/build.sh [out=now]: reader/tree-<out> (trees of stdin's lines), reader/log-<out> (hostgiac that logs what it parses to $READLOG) and reader/cmp (the old and the new reader side by side), from the PC build's objects
cd "$(dirname "$0")"; O=../host/obj-worktree; T=../host/tree-worktree; n=${1:-now}
F=$(make -n -f ../../flowce/tools/hostgiac/Makefile T=$PWD/$T OBJ=/none EXE=/none/x SAN= OPT=-O2 2>/dev/null | grep 'host/driver.o' | grep -o 'g++ .* -c ' | head -1 | sed 's/^g++//;s/ -c $//;s/-MMD -MP//')
L=$(find $O -name '*.o' | grep -v driver.o)
if [ ! -s old_lexer.o ]; then # (the flex reader as it was in giac's 34e39e0, its names changed)
  git -C ../../flowce/src/giac show 34e39e0:input_lexer.cc > old_lexer.cc
  echo 'char old_yy_next(yyscan_t s){ return ((struct yyguts_t *)s)->yy_hold_char; } // for cmp.cc' >> old_lexer.cc
  D=$(for x in set_lexer_string delete_lexer_string syms tri1 tri2 lexer_tab_int_values lexer_tab_int_values_begin lexer_tab_int_values_n lexer_tab_int_values_end doing_insmod lock_syms_mutex unlock_syms_mutex increment_lexer_line_number_setcol isatty; do echo -n "-D$x=old_$x "; done
      grep -oh 'giac_yy[a-z_]*' old_lexer.cc | sort -u | sed 's/giac_\(.*\)/-Dgiac_\1=old_\1/')
  g++ $F $D -c old_lexer.cc -o old_lexer.o || exit 1
fi
echo 'int prob_call(const char *,const float *,int,float &){ return 0; } // (in driver.cc; not needed to read a line)' > prob.cc; g++ -c prob.cc -o prob.o; L="$L prob.o"
g++ $F -c tree.cc -o tree.o && g++ $F -c log.cc -o log.o && g++ $F -c cmp.cc -o cmp.o || exit 1
g++ -o tree-$n tree.o $L -lm && g++ -o cmp cmp.o old_lexer.o $L -lm && g++ -o log-$n log.o ${L% prob.o} ../host/obj-worktree/host/driver.o -Wl,--wrap=_ZN4giac16set_lexer_stringERKN4ustl6stringERPvPKNS_7contextEi -lm && echo built tree-$n log-$n cmp
