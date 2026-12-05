#!/bin/sh
set -e
EC="${EC:-./ec}"
LJ="test-suite/luajit"
S="$LJ/src"
OUT="/tmp/ec_luajit_suite"
mkdir -p "$OUT/host" "$OUT/obj"
trap 'rm -rf "$OUT"' EXIT

LJ_DEFS="-D__GNUC__=4 -D__GNUC_MINOR__=8 -DTARGET_CPU_ARM64=1 -DTARGET_OS_OSX=1 -DLUAJIT_NO_UNWIND"

# Stage 1: minilua + DynASM + luajit.h
"$EC" $ECFLAGS -o "$OUT/minilua" "$S/host/minilua.c"
echo "1733317200" > "$OUT/luajit_relver.txt"
"$OUT/minilua" "$S/host/genversion.lua" "$S/luajit_rolling.h" "$OUT/luajit_relver.txt" "$OUT/luajit.h"
"$OUT/minilua" "$LJ/dynasm/dynasm.lua" -D ENDIAN_LE -D P64 -D JIT -D FFI -D FPU -D HFABI -D NO_UNWIND -D VER=80 -o "$OUT/host/buildvm_arch.h" "$S/vm_arm64.dasc"

# Stage 2: buildvm + generated headers & lj_vm.S
for f in buildvm buildvm_asm buildvm_peobj buildvm_lib buildvm_fold; do
	"$EC" $ECFLAGS -c $LJ_DEFS -I"$OUT" -I"$OUT/host" -I"$S" -I"$LJ/dynasm" -o "$OUT/$f.o" "$S/host/$f.c"
done
"$EC" $ECFLAGS -o "$OUT/buildvm" "$OUT"/buildvm*.o

LJLIB="$S/lib_base.c $S/lib_math.c $S/lib_bit.c $S/lib_string.c $S/lib_table.c $S/lib_io.c $S/lib_os.c $S/lib_package.c $S/lib_debug.c $S/lib_jit.c $S/lib_ffi.c $S/lib_buffer.c"
"$OUT/buildvm" -m machasm -o "$OUT/lj_vm.S"
"$OUT/buildvm" -m bcdef -o "$OUT/lj_bcdef.h" $LJLIB
"$OUT/buildvm" -m ffdef -o "$OUT/lj_ffdef.h" $LJLIB
"$OUT/buildvm" -m libdef -o "$OUT/lj_libdef.h" $LJLIB
"$OUT/buildvm" -m recdef -o "$OUT/lj_recdef.h" $LJLIB
"$OUT/buildvm" -m folddef -o "$OUT/lj_folddef.h" "$S/lj_opt_fold.c"

# Stage 3: assemble lj_vm.S, compile all 70 C sources with ec, link & run
clang -c "$OUT/lj_vm.S" -o "$OUT/lj_vm.o"

SRCS="lj_assert lj_gc lj_err lj_char lj_bc lj_obj lj_buf lj_str lj_tab lj_func lj_udata lj_meta lj_debug lj_prng lj_state lj_dispatch lj_vmevent lj_vmmath lj_strscan lj_strfmt lj_strfmt_num lj_serialize lj_api lj_profile lj_lex lj_parse lj_bcread lj_bcwrite lj_load lj_ir lj_opt_mem lj_opt_fold lj_opt_narrow lj_opt_dce lj_opt_loop lj_opt_split lj_opt_sink lj_mcode lj_snap lj_record lj_crecord lj_ffrecord lj_asm lj_trace lj_gdbjit lj_ctype lj_cdata lj_cconv lj_ccall lj_ccallback lj_carith lj_clib lj_cparse lj_lib lj_alloc lib_aux lib_base lib_math lib_bit lib_string lib_table lib_io lib_os lib_package lib_debug lib_jit lib_ffi lib_buffer lib_init luajit"
for f in $SRCS; do
	"$EC" $ECFLAGS -c $LJ_DEFS -I"$OUT" -I"$S" -o "$OUT/obj/$f.o" "$S/$f.c"
done

"$EC" $ECFLAGS -o "$OUT/luajit" "$OUT/lj_vm.o" "$OUT/obj"/*.o
"$OUT/luajit" test-suite/luajit_smoke.lua
