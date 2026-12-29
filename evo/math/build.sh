#!/bin/bash
# build.sh: giac, steps and Analyze with the PC build's test driver (tools/hostgiac) for the Evo's Cortex-M33, as
# flowce-bench/evo/math.elf; run.py runs it. Compiled as an EVOKER app is (rEVOluTIon, evoker/tools/build_app.py). 
# With SDK=<rEVOluTIon folder>: the speed test app instead (evo/speed), with the SDK's C library; with APP=1 too, FlowCE itself
# (evo/app). Needs the PC
# build's tree (hb.sh) and arm-none-eabi-gcc in PATH or ARM=<its bin folder>.
set -e; H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../.." && pwd); B=${BENCH:-$(cd "$R/../flowce-bench" && pwd)}; W=$B/evo; HG=$R/tools/hostgiac
export PATH=${ARM:+$ARM:}$PATH; X=arm-none-eabi; T=$W/tree; O=$W/obj${SDK:+-sdk}${APP:+-app}; mkdir -p "$O"
rm -rf "$W/new"; cp -r "$B/host/tree-worktree" "$W/new"; python3 "$H/patch.py" "$W/new"
mkdir -p "$T"; (cd "$W/new"; find . -type f) | while read -r f; do cmp -s "$W/new/$f" "$T/$f" || { mkdir -p "$(dirname "$T/$f")"; cp "$W/new/$f" "$T/$f"; }; done; rm -rf "$W/new"
EVO="-mcpu=cortex-m33+nodsp -mthumb -mfloat-abi=soft -fPIC -msingle-pic-base -mpic-register=r9 -mno-pic-data-is-text-relative -fvisibility=hidden ${OPT:--Os} -ffunction-sections -fdata-sections -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-common"
API=${SDK:+$(cd "$SDK/api" && pwd)}; ST=${APP:+65536}; ST=${ST:-49152}; INC=${API:+-isystem $API/include -I$API -DSTACK=$ST}; PRE=${API:+-include $H/../sdk_compat.h}; [ -z "$API" ] || python3 "$H/../speed/problems.py" "$B" "$O/problems.h"
DEFS=$(sed -n '/^DEFS :=/,/[^\\]$/p' "$HG/Makefile" | sed 's/^DEFS :=//; s/\\$//' | tr '\n' ' ')
AINC=${APP:+-DFLOWCE_EVO -I$H/../app/include}; [ -z "$APP" ] || DEFS="${DEFS/-DHOSTGIAC_TT/} $AINC"
FILES="tiinput tiinput_glue steps analyze focus_steps ui_math mathinput answer ui_gfx ui_font ui_fontdata"
[ -z "$APP" ] || FILES=$(cd "$R/src"; ls *.cc *.c | sed 's/\.[a-z]*$//' | grep -vE '^(allocator_custom|graphic|ramcode|fcmp)$') # (the CE's memory, screen and assembly: evo/app/sys.c)
FONT=$R/src/ui_fontdata.c; [ -z "$APP" -o -n "$CEFONTS" ] || FONT=$(cd "$H/../app" && pwd)/ui_fontdata.c # (CEFONTS=1: the CE's letters, for compare_ce.py)
[ "$(cat "$O/.font" 2>/dev/null)" = "$FONT" ] || { rm -f "$O/app/ui_fontdata.o"; echo "$FONT" > "$O/.font"; }
cat > "$W/Makefile" <<M
CXX := $X-g++ $EVO $PRE -std=gnu++14 -nostdinc++ -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-sized-deallocation -D_GNU_SOURCE -D_POSIX_TIMERS=1 -D_POSIX_MONOTONIC_CLOCK=1 $DEFS -I$T/src -I$T/ustl -I$R/src/tommath -isystem $HG/include $INC -I$O -w -MMD -MP
CC := $X-gcc $EVO $INC -w -MMD -MP
GIAC := \$(patsubst $T/giac/%.cc,$O/giac/%.o,\$(wildcard $T/giac/*.cc))
USTL := \$(patsubst $T/ustlsrc/%.cc,$O/ustl/%.o,\$(wildcard $T/ustlsrc/*.cc))
TOM := \$(patsubst $R/src/tommath/%.c,$O/tom/%.o,\$(wildcard $R/src/tommath/*.c))
APP := \$(addprefix $O/app/,$(for f in $FILES; do printf '%s.o ' $f; done))
TEST := \$(addprefix $O/test/,$([ -n "$APP" ] || echo stubs_ui.o khicas_post.o stubs.o) $([ -n "$SDK" ] || echo driver.o))
LIBC := \$(patsubst $API/libc/%.c,$O/libc/%.o,\$(wildcard ${API:-/none}/libc/*.c))
all: \$(GIAC) \$(USTL) \$(TOM) \$(APP) \$(TEST) \$(LIBC) $O/port.o $([ -n "$SDK" ] && echo $O/crt0.o $O/$([ -n "$APP" ] && echo sys.o || echo speed.o) || echo $O/shim.o)
$O/giac/%.o: $T/giac/%.cc ; @mkdir -p \$(@D); \$(CXX) -c \$< -o \$@
$O/ustl/%.o: $T/ustlsrc/%.cc ; @mkdir -p \$(@D); \$(CXX) -c \$< -o \$@
$O/tom/%.o: $R/src/tommath/%.c ; @mkdir -p \$(@D); \$(CC) -DMP_16BIT -I$R/src/tommath -c \$< -o \$@
$O/app/%.o: $R/src/%.cc ; @mkdir -p \$(@D); \$(CXX) -I$T -c \$< -o \$@
$O/app/%.o: $R/src/%.c ; @mkdir -p \$(@D); \$(CC) $AINC -isystem $HG/include -I$T/src -c \$< -o \$@
$O/test/%.o: $HG/%.cc ; @mkdir -p \$(@D); \$(CXX) -iquote $T/giac -I$T -c \$< -o \$@
$O/speed.o: $H/../speed/speed.cc $O/problems.h ; \$(CXX) -iquote $T/giac -I$T -c \$< -o \$@
$O/libc/%.o: $API/libc/%.c $H/build.sh ; @mkdir -p \$(@D); \$(CC) -std=gnu11 -I$API/libc -Dqsort=sdk_qsort -Drand=sdk_rand -Dsrand=sdk_srand ${APP:+-Dclock=sdk_clock -Dos_GetCSC=sdk_GetCSC -Dti_Read=sdk_Read -Dti_GetC=sdk_GetC \$(if \$(filter malloc,\$*),-Dmalloc=sdk_malloc -Drealloc=sdk_realloc)} -c \$< -o \$@
$O/app/ui_fontdata.o: $FONT ; @mkdir -p \$(@D); \$(CC) $AINC -I$R/src -c \$< -o \$@
$O/sys.o: $H/../app/sys.c ; \$(CC) $AINC -c \$< -o \$@
$O/crt0.o: $API/crt0.S ; \$(CC) -c \$< -o \$@
$O/shim.o: $H/shim.c ; \$(CC) -c \$< -o \$@
$O/port.o: $H/../libc.c ; \$(CC) -c \$< -o \$@
-include \$(wildcard $O/*/*.d)
M
[ "$(cat "$O/.flags" 2>/dev/null)" = "$EVO $DEFS $INC" ] || { find "$O" -name '*.o' -delete; echo "$EVO $DEFS $INC" > "$O/.flags"; }
[ -n "$SDK" ] || rm -f "$W/math.elf"; make -s -k -f "$W/Makefile" -j"${JOBS:-8}" all
[ -z "$SDK" ] || exec python3 "$H/../speed/link.py" "$SDK" "$O" $APP
cat > "$W/link.ld" <<'L'
SECTIONS {
  .text 0x08000000 : { KEEP(*(.text.entry)) *(.text .text.* .rodata .rodata.*) . = ALIGN(8); }
  .got 0x20000000 : { got_start = .; *(.got.plt) *(.got) . = ALIGN(8); }
  .data : { *(.data.rel.ro* .data.rel.local* .data.rel*) . = ALIGN(4); __init_array_start = .; KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*))) KEEP(*(.init_array)) __init_array_end = .; *(.data .data.*) . = ALIGN(8); }
  .bss : { __bss_start = .; *(.bss .bss.* COMMON) . = ALIGN(8); __bss_end = .; }
  /DISCARD/ : { *(.ARM.exidx* .ARM.extab* .eh_frame* .comment .note* .ARM.attributes) }
}
L
L() { $X-gcc $EVO -print-file-name=$1; }
$X-ld --gc-sections --wrap=malloc --wrap=free --wrap=calloc --wrap=realloc -T "$W/link.ld" --entry _start -Map "$W/math.map" -o "$W/math.elf" "$O"/*/*.o "$O/shim.o" "$O/port.o" --start-group "$(L libc_nano.a)" "$(L libm.a)" "$(L libgcc.a)" --end-group 2>&1 | grep -v 'RWX\|warning' || true
$X-nm "$W/math.elf" > "$W/math.sym"
$X-size -A "$W/math.elf" | grep -E 'text|got|data|bss'
