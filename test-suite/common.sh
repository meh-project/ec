#!/usr/bin/env bash
# Shared helpers for EC's third-party test suite scripts.

SUITE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SUITE_DIR/.." && pwd)"

# resolve_ec finds the ec binary:
#   1. Explicit EC environment variable (path or command name)
#   2. Locally built $REPO_ROOT/ec
#   3. ec on PATH
resolve_ec() {
	if [ -n "${EC:-}" ]; then
		if [ -x "$EC" ]; then
			EC="$(cd "$(dirname "$EC")" && pwd)/$(basename "$EC")"
			export EC
			return 0
		fi
		if command -v "$EC" >/dev/null 2>&1; then
			EC="$(command -v "$EC")"
			export EC
			return 0
		fi
		echo "error: EC='$EC' is not executable or on PATH" >&2
		return 1
	fi

	if [ -x "$REPO_ROOT/ec" ]; then
		EC="$REPO_ROOT/ec"
		export EC
		return 0
	fi

	if command -v ec >/dev/null 2>&1; then
		EC="$(command -v ec)"
		export EC
		return 0
	fi

	echo "error: could not find ec (build ./ec with 'mehc build', install ec on PATH, or set EC=/path/to/ec)" >&2
	return 1
}

ec_jobs() {
	if [ -n "${JOBS:-}" ]; then
		echo "$JOBS"
		return
	fi
	if command -v nproc >/dev/null 2>&1; then
		nproc
	elif command -v sysctl >/dev/null 2>&1; then
		sysctl -n hw.ncpu 2>/dev/null || echo 4
	else
		echo 4
	fi
}

require_src() {
	local path="$1"
	local name="$2"
	if [ ! -e "$path" ]; then
		echo "error: missing $name sources at $path" >&2
		echo "       run: $SUITE_DIR/download.sh $name" >&2
		return 1
	fi
}

find_tool() {
	local name="$1"
	shift
	if command -v "$name" >/dev/null 2>&1; then
		command -v "$name"
		return 0
	fi
	local candidate
	for candidate in "$@"; do
		if [ -x "$candidate" ]; then
			echo "$candidate"
			return 0
		fi
	done
	return 1
}

gnu_tool_path() {
	local extra=""
	local dir
	for dir in \
		/opt/homebrew/opt/gnu-sed/libexec/gnubin \
		/opt/homebrew/opt/coreutils/libexec/gnubin \
		/opt/homebrew/opt/findutils/libexec/gnubin \
		/opt/homebrew/opt/gawk/libexec/gnubin \
		/opt/homebrew/opt/grep/libexec/gnubin \
		/opt/homebrew/opt/make/libexec/gnubin; do
		if [ -d "$dir" ]; then
			extra="${extra:+$extra:}$dir"
		fi
	done
	if [ -n "$extra" ]; then
		echo "$extra:$PATH"
	else
		echo "$PATH"
	fi
}
