#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/linux/linux-6.12.120/Makefile" linux

JOBS="$(ec_jobs)"
LDIR="$SUITE_DIR/linux"
SRC="$LDIR/linux-6.12.120"
BDIR="$LDIR/build"
HINC="$LDIR/host-include"
mkdir -p "$BDIR" "$HINC"

# On macOS, Kbuild host tools need <elf.h>; copy from musl or Homebrew libelf if absent.
if [ "$(uname -s)" = "Darwin" ] && [ ! -f "$HINC/elf.h" ]; then
	if [ -f "$SUITE_DIR/musl/include/elf.h" ]; then
		cp "$SUITE_DIR/musl/include/elf.h" "$HINC/elf.h"
	elif [ -f /opt/homebrew/opt/libelf/include/elf.h ]; then
		cp /opt/homebrew/opt/libelf/include/elf.h "$HINC/elf.h"
	else
		echo "error: missing $HINC/elf.h (run download.sh musl or install libelf)" >&2
		exit 1
	fi
fi

LD_BIN="$(find_tool ld.lld /opt/homebrew/bin/ld.lld /opt/homebrew/opt/llvm/bin/ld.lld)"
AR_BIN="$(find_tool llvm-ar /opt/homebrew/opt/llvm/bin/llvm-ar)"
NM_BIN="$(find_tool llvm-nm /opt/homebrew/opt/llvm/bin/llvm-nm)"
OBJCOPY_BIN="$(find_tool llvm-objcopy /opt/homebrew/opt/llvm/bin/llvm-objcopy)"
OBJDUMP_BIN="$(find_tool llvm-objdump /opt/homebrew/opt/llvm/bin/llvm-objdump)"
STRIP_BIN="$(find_tool llvm-strip /opt/homebrew/opt/llvm/bin/llvm-strip)"
READELF_BIN="$(find_tool llvm-readelf /opt/homebrew/opt/llvm/bin/llvm-readelf)"
HOSTCC_BIN="$(find_tool clang /usr/bin/clang gcc /usr/bin/gcc)"

export PATH="$(gnu_tool_path)"

MAKE_ARGS=(
	-j"$JOBS"
	-C "$SRC"
	"O=$BDIR"
	ARCH=arm64
	"CC=$EC --target=aarch64-linux-gnu"
	"LD=$LD_BIN"
	"AR=$AR_BIN"
	"NM=$NM_BIN"
	"OBJCOPY=$OBJCOPY_BIN"
	"OBJDUMP=$OBJDUMP_BIN"
	"STRIP=$STRIP_BIN"
	"READELF=$READELF_BIN"
	"HOSTCC=$HOSTCC_BIN"
	"HOSTCFLAGS=-I$HINC"
)

if [ ! -f "$BDIR/.config" ]; then
	make "${MAKE_ARGS[@]}" tinyconfig
	"$SRC/scripts/config" --file "$BDIR/.config" \
		-e 64BIT -e SMP -e PRINTK -e EARLY_PRINTK \
		-e TTY -e SERIAL_AMBA_PL011 -e SERIAL_AMBA_PL011_CONSOLE \
		-e SERIAL_EARLYCON -e DEVTMPFS -e DEVTMPFS_MOUNT \
		-e BLK_DEV_INITRD -e BINFMT_ELF -e BINFMT_SCRIPT \
		-e PROC_FS -e SYSFS -e TMPFS \
		-e OF -e ARM_AMBA -e ARM_GIC -e ARM_GIC_V3 -e ARM_ARCH_TIMER -e ARM_PSCI_FW \
		-e VIRTIO -e VIRTIO_MMIO -e PCI -e PCI_HOST_GENERIC
	make "${MAKE_ARGS[@]}" olddefconfig
fi

make "${MAKE_ARGS[@]}" Image
ls -lh "$BDIR/arch/arm64/boot/Image"
