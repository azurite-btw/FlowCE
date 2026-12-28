# ----------------------------------------
# Makefile Options for build configuration
# ----------------------------------------

# The app: English, the step-by-step build (no Python syntax, no units), its graphs on its own
# screen (src/focus_graph.cc). giac still tests these two.
FEATURE_DEFS = -DWITH_EQW -DFLOWCE_STEPS

# The step-by-step build's packs (3.0, 2026-11-27): each 1 (in, the default) or 0 (out). A pack's code is reached only through
# its menus and calls, so a pack left out is dropped by the link.
#   SERIES=1   series and sequences: convergence tests, Taylor series in sigma notation, intervals,
#              f^(n)(a), sequences by a recurrence (FLOWCE_SERIES)
#   VECTORS=1  vectors and space curves: dot, cross, projections, lines, curves, arc length (FLOWCE_VECTORS)
#   STATS=1    statistics and probability (WITH_STATS)
#   DIFFEQ=1   differential equations: desolve, Laplace (WITH_DESOLVE, WITH_LAPLACE)
SERIES ?= 1
VECTORS ?= 1
STATS ?= 1
DIFFEQ ?= 1
ifeq ($(SERIES),1)
    FEATURE_DEFS += -DFLOWCE_SERIES
endif
ifeq ($(VECTORS),1)
    FEATURE_DEFS += -DFLOWCE_VECTORS
endif
ifeq ($(STATS),1)
    FEATURE_DEFS += -DWITH_STATS
endif
ifeq ($(DIFFEQ),1)
    FEATURE_DEFS += -DWITH_DESOLVE -DWITH_LAPLACE
endif

NAME = DEMO
COMPRESSED = NO
ARCHIVED = NO

CFLAGS = -Wall -Wextra -Oz -DMP_16BIT -DTICE -Isrc/tommath -Wno-unused-command-line-argument
CXXFLAGS = -std=c++14 -fno-rtti -fno-threadsafe-statics -Wall -Wextra -Oz -Iustl -Isrc/tommath -DMP_16BIT -DTICE -DFLOWCE -DHAVE_CONFIG_H -DXLIGHT -DCOMPILE_FOR_STABILITY \
    -Wno-unknown-pragmas -Wno-unneeded-internal-declaration -Wno-sign-compare -Wno-unused-function -Wno-unused-parameter \
    -Wno-unused-variable -Wno-unused-but-set-variable -Wno-deprecated-register -Wno-reorder-ctor -Wno-inline-new-delete \
    -Wno-deprecated-copy-with-user-provided-copy $(FEATURE_DEFS) $(INLFILE)
# The LTO code generation (CEdev: LTOFLAGS ?= CFLAGS) merges identical functions (uSTL vectors of
# same-size types, copy constructors...): 3.8 KB less; a function whose address is used keeps it.
# It inlines less: a small helper called from many places (context accessors, gen(vecteur),
# evalf...) stays a call, smaller than its copies on the eZ80: 33 KB less
LTOFLAGS = $(CFLAGS) -Xclang -fmerge-functions -mllvm -inline-threshold=-10

# CE toolchain v15 (clang 19, GNU as/ld; tools/dev/wsl_build_v15.sh): src/toolchain_compat.h first
# in every C++ file (giac's #define std ustl and v15's headers). At the LTO step, the frame pointer
# bias, new in v15: in a function with a big frame, ix points inside it rather than at its top,
# so more locals are reached with a one-byte offset (ix-129 and beyond take several instructions):
# giac's big functions shrink by 10%. The LTO step keeps the default inlining: the 898 problems
# on the emulator (same answers) take 1.0% less time than with v14.2 for an app 5.6% smaller
# (2,561,255 B vs 2,712,385); inline thresholds -10 and -20 save 56 and 76 KB more but cost
# 4.7% and 9.6% of time (calls to small helpers such as unary_function_ptr::operator==).
# DeltaCE 1.2: threshold 0 saves 29 KB at no measurable cost (the quick suite's median time 1.00,
# the same answers); -5 saves 36 KB but costs 4%.
CEDEV_VERSION := $(shell cedev-config --version 2>/dev/null)
CEDEV_MAJOR := $(firstword $(subst ., ,$(patsubst v%,%,$(CEDEV_VERSION))))
ifneq ($(filter-out v%,$(CEDEV_VERSION)),) # (the nightly toolchain gives its commit: newer than v15)
CEDEV_MAJOR := 99
endif
ifeq ($(shell [ "0$(CEDEV_MAJOR)" -ge 15 ] && echo y),y)
CXXFLAGS += -include src/toolchain_compat.h
# (the nightly toolchain's clang 22 has not shown v15's miscompile, tools/dev/v15_biascheck.py)
LTOFLAGS = $(CFLAGS) -Xclang -fmerge-functions -mllvm -z80-frame-bias-policy=auto -mllvm -inline-threshold=$(LTOINL)
endif
LTOINL ?= 50
# (the functions where the time goes, tools/dev/hot.txt; 90 does not fit)
LTOCOLD ?= -10
# (all others, tools/dev/cold_ir.py: with it the four packs fit. 5 takes 27 KB more, one setting of 50 for all 160 KB more; -40 is refused by v15_flagcheck.py)
# giac's files inline as little as the LTO step (a small helper stays a call on the eZ80): 24 KB
# less; FlowCE's own files keep the default inlining, except (DeltaCE 2.1) the ones not drawing
# per pixel: answer, console, the catalog, the menus, main, menufr, the steps page (0.9 KB less;
# file.cc stays: with less inlining v15 miscompiled load_console_state_smem, v15_biascheck.py)
INLFILE = -mllvm -inline-threshold=-10
%/fake.cc.bc %/file.cc.bc %/focus.cc.bc %/focus_edit.cc.bc %/focus_graph.cc.bc %/mathedit.cc.bc %/mathinput.cc.bc %/mathinput_glue.cc.bc %/tiinput.cc.bc %/tiinput_glue.cc.bc %/ui_math.cc.bc: INLFILE :=

# The Focus drawing code works per pixel: compiled for speed (with -Oz, shifts and multiplies
# become helper calls). Small files: a few KB of flash.
%ui_font.c.bc %ui_gfx.c.bc: CFLAGS := $(subst -Oz,-O2,$(CFLAGS))

CPP_EXTENSION = cc
APP_NAME = FlowCE
APP_VERSION = 5.0.0.0000
DESCRIPTION = FlowCE - calculus CAS - GNU GPL

EXTRA_LDFLAGS = -e 9999
ALLOCATOR = CUSTOM
SKIP_LIBRARY_LDFLAGS = YES
PREFER_OS_CRT = YES
PREFER_OS_LIBC = NO
LIBLOAD_OPTIONAL = fileioc

# ----------------------------

include app_tools/makefile

# Then repeated instruction runs become shared functions (tools/dev/share.py), except in the functions where the
# time goes (HOT): without that list 143 KB less, and everything 35% slower. SHARE=5: 41 KB more and 1% faster; 1: larger and slower.
SHARE ?= 3
HOT ?= tools/dev/hot.txt
# The link step's code generation, with the float comparisons as calls (tools/dev/fcmp_ir.py), the inlining set by function (cold_ir.py) and
# everything private to the program (intern_ir.py) first. Optimized and turned into assembly in two steps: share.py reads each function's
# parameters from the optimized program. It replaces the toolchain's rule for this file: make's "overriding recipe" warnings are expected.
$(LTO_SRC): $(LTO_BC) tools/dev/fcmp_ir.py tools/dev/cold_ir.py tools/dev/intern_ir.py tools/dev/share.py $(HOT)
	$(Q)$(CC) -S -emit-llvm -Xclang -disable-llvm-passes $< -o $(OBJDIR)/lto.ll
	$(Q)python3 tools/dev/fcmp_ir.py $(OBJDIR)/lto.ll $(OBJDIR)/lto_f.ll
	$(Q)python3 tools/dev/cold_ir.py $(OBJDIR)/lto_f.ll $(HOT) $(LTOCOLD) $(OBJDIR)/lto_i.ll
	$(Q)python3 tools/dev/intern_ir.py $(OBJDIR)/lto_i.ll $(OBJDIR)/lto_p.ll
	$(Q)$(CC) -S -emit-llvm $(EZLTOFLAGS) $(OBJDIR)/lto_p.ll -o $(OBJDIR)/lto_o.ll
	$(Q)$(CC) -S -Xclang -disable-llvm-passes $(EZLTOFLAGS) $(OBJDIR)/lto_o.ll -o $(OBJDIR)/lto_c.s
	$(Q)python3 tools/dev/share.py $(OBJDIR)/lto_c.s $(OBJDIR)/lto_o.ll $(AS) $@ min=$(SHARE) hot=$(HOT) rounds=3 tail=5
