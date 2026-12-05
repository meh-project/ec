#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/musl/configure" musl

JOBS="$(ec_jobs)"
AR_BIN="$(find_tool llvm-ar /opt/homebrew/opt/llvm/bin/llvm-ar /usr/bin/ar)"
RANLIB_BIN="$(find_tool llvm-ranlib /opt/homebrew/opt/llvm/bin/llvm-ranlib /usr/bin/ranlib)"

for triple in aarch64-linux-musl x86_64-linux-musl; do
	arch="${triple%%-*}"
	bdir="$SUITE_DIR/musl/build-$arch"
	mkdir -p "$bdir"
	if [ ! -f "$bdir/config.mak" ]; then
		(
			cd "$bdir"
			../configure \
				CC="$EC --target=$triple" \
				AR="$AR_BIN" \
				RANLIB="$RANLIB_BIN" \
				--target="$triple" \
				--disable-shared
		)
	fi
	make -C "$bdir" -j"$JOBS"
done
