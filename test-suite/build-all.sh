#!/usr/bin/env bash
set -euo pipefail

source "$(cd "$(dirname "$0")" && pwd)/common.sh"

ALL_BUILDERS=(
	objc-interop
	cocoa-c
	zlib
	png-webp
	sqlite
	lua
	luajit
	quickjs
	redis
	musl
	libsodium
	cpython
	postgresql
	ffmpeg
	git
	qemu
	linux
)

usage() {
	cat <<EOF
Usage: $(basename "$0") [options] [project...]

Build and test EC against the third-party integration suite.
With no project names, runs every builder in order.

Compiler discovery order:
  1. --ec <path> or EC=<path>
  2. Locally compiled ./ec
  3. ec on PATH

Options:
  --ec <path>    Path or command name for ec
  --keep-going   Continue running remaining projects after a failure
  --list         List available builder names
  -h, --help
EOF
}

KEEP_GOING=0
TARGETS=()

while [ $# -gt 0 ]; do
	case "$1" in
		--ec)
			shift
			[ $# -gt 0 ] || { echo "error: --ec requires an argument" >&2; exit 1; }
			EC="$1"
			;;
		--ec=*)
			EC="${1#--ec=}"
			;;
		--keep-going)
			KEEP_GOING=1
			;;
		--list)
			printf '%s\n' "${ALL_BUILDERS[@]}"
			exit 0
			;;
		-h|--help)
			usage
			exit 0
			;;
		*)
			TARGETS+=("$1")
			;;
	esac
	shift
done

resolve_ec
echo "=== EC test suite using: $EC ($("$EC" --version 2>&1 | head -n 1)) ==="

if [ ${#TARGETS[@]} -eq 0 ]; then
	TARGETS=("${ALL_BUILDERS[@]}")
fi

PASSED=()
FAILED=()

for p in "${TARGETS[@]}"; do
	script="$SUITE_DIR/build-$p.sh"
	if [ ! -f "$script" ]; then
		echo "error: unknown project '$p' (try --list)" >&2
		exit 1
	fi
	echo ""
	echo ">>> [$p] building with $EC"
	if EC="$EC" bash "$script"; then
		echo "<<< [$p] PASS"
		PASSED+=("$p")
	else
		echo "<<< [$p] FAIL" >&2
		FAILED+=("$p")
		if [ "$KEEP_GOING" -eq 0 ]; then
			break
		fi
	fi
done

echo ""
echo "=== Summary ==="
echo "Passed (${#PASSED[@]}): ${PASSED[*]:-none}"
echo "Failed (${#FAILED[@]}): ${FAILED[*]:-none}"

[ ${#FAILED[@]} -eq 0 ]
