#!/usr/bin/env bash
# Remove untracked/ignored test build directories and binaries under test-suite/.
# Usage:
#   ./test-suite/clean.sh          Remove build outputs and test binaries (~640 MB)
#   ./test-suite/clean.sh --all    Also remove downloaded third-party source trees (~1.1 GB)
#   ./test-suite/clean.sh -n       Dry-run: show what would be removed

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DRY_RUN=0
REMOVE_ALL=0

for arg in "$@"; do
	case "$arg" in
		--all|-a)
			REMOVE_ALL=1
			;;
		--dry-run|-n)
			DRY_RUN=1
			;;
		-h|--help)
			sed -n '2,6p' "$0" | sed 's/^# \{0,1\}//'
			exit 0
			;;
		*)
			echo "clean.sh: unknown option '$arg' (try --help)" >&2
			exit 1
			;;
	esac
done

BUILD_DIRS=(
	meh-bootstrap-build
	qt-calc
	qt-gallery
	qt-gui-tests
	qtbase-build
	qtbase-static-build
)

SOURCE_DIRS=(
	libpng
	libwebp
	lua
	luajit
	qtbase
	quickjs
	sqlite
	zlib
)

TARGETS=("${BUILD_DIRS[@]}")
if [ "$REMOVE_ALL" -eq 1 ]; then
	TARGETS+=("${SOURCE_DIRS[@]}")
fi

removed_any=0
for name in "${TARGETS[@]}"; do
	path="$SCRIPT_DIR/$name"
	if [ -e "$path" ]; then
		size="$(du -sh "$path" | awk '{print $1}')"
		if [ "$DRY_RUN" -eq 1 ]; then
			echo "[dry-run] rm -rf test-suite/$name ($size)"
		else
			echo "Removing test-suite/$name ($size)"
			rm -rf "$path"
		fi
		removed_any=1
	fi
done

if [ "$removed_any" -eq 0 ]; then
	echo "Nothing to clean in test-suite/."
fi
