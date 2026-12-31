#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ECP_BIN="${ECP:-$SCRIPT_DIR/../ecp}"

for a in "$@"; do
	case "$a" in
		--version)
			echo "clang version 17.0.6 (ecp)"
			echo "Target: arm64-apple-darwin"
			echo "Thread model: posix"
			exit 0
			;;
		*.mm|*.m|objective-c|objective-c++)
			exec /usr/bin/clang++ "$@"
			;;
	esac
done

exec "$ECP_BIN" -stdlib=libc++ -D__clang__=1 -D__clang_major__=17 -D__clang_minor__=0 -D__clang_patchlevel__=6 "$@"
