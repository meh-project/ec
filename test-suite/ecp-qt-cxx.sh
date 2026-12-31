#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ECP_BIN="${ECP:-$SCRIPT_DIR/../ecp}"

FILTERED_ARGS=()
HAS_COMPILE=0
HAS_FRAMEWORK=0
for a in "$@"; do
	case "$a" in
		--version)
			echo "clang version 17.0.6 (ecp)"
			echo "Target: arm64-apple-darwin"
			echo "Thread model: posix"
			exit 0
			;;
		*.mm|*.m|objective-c|objective-c++)
			exec /usr/bin/clang++ -Wno-implicit-function-declaration "$@"
			;;
		-c)
			HAS_COMPILE=1
			FILTERED_ARGS+=("$a")
			;;
		-framework)
			HAS_FRAMEWORK=1
			FILTERED_ARGS+=("$a")
			;;
		-L/opt/homebrew/opt/llvm/lib/c++|-Wl,-rpath,/opt/homebrew/opt/llvm/lib/c++)
			;;
		-Wl,-z,*|-Wl,--no-undefined)
			;;
		*)
			FILTERED_ARGS+=("$a")
			;;
	esac
done

if [ "$HAS_COMPILE" -eq 0 ] && [ "$HAS_FRAMEWORK" -eq 1 ]; then
	exec /usr/bin/clang++ "${FILTERED_ARGS[@]}"
fi

exec "$ECP_BIN" -stdlib=libc++ -frtti -D__clang__=1 -D__clang_major__=17 -D__clang_minor__=0 -D__clang_patchlevel__=6 "${FILTERED_ARGS[@]}"
