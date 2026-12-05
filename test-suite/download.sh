#!/usr/bin/env bash
set -euo pipefail

SUITE_DIR="$(cd "$(dirname "$0")" && pwd)"
FORCE=0

ALL_PROJECTS=(
	zlib
	libpng
	libwebp
	sqlite
	lua
	luajit
	quickjs
	redis
	cpython
	musl
	libsodium
	postgresql
	ffmpeg
	git
	qemu
	linux
)

usage() {
	cat <<EOF
Usage: $(basename "$0") [options] [project...]

Fetch third-party C source trees for EC's integration test suite.
With no project names (or 'all'), downloads every project.

Options:
  --list    List available project names
  --force   Re-download even if the target directory already exists
  -h, --help
EOF
}

clone_repo() {
	local dir="$1"
	local url="$2"
	local ref="${3:-}"
	if [ -d "$dir" ] && [ "$FORCE" -eq 0 ]; then
		echo "[skip] $dir already exists"
		return 0
	fi
	rm -rf "$dir"
	echo "[git]  $url -> $dir"
	if [ -n "$ref" ]; then
		git clone --depth 1 --branch "$ref" "$url" "$dir"
	else
		git clone --depth 1 "$url" "$dir"
	fi
}

fetch_tarball() {
	local dir="$1"
	local url="$2"
	local strip="${3:-1}"
	if [ -d "$dir" ] && [ "$FORCE" -eq 0 ]; then
		echo "[skip] $dir already exists"
		return 0
	fi
	rm -rf "$dir"
	mkdir -p "$dir"
	local archive="$SUITE_DIR/$(basename "$url")"
	echo "[curl] $url"
	curl -fL --retry 3 -o "$archive" "$url"
	if [ "$strip" -gt 0 ]; then
		tar -xf "$archive" -C "$dir" --strip-components="$strip"
	else
		tar -xf "$archive" -C "$dir"
	fi
	rm -f "$archive"
}

download_one() {
	local p="$1"
	case "$p" in
		zlib)
			clone_repo "$SUITE_DIR/zlib" "https://github.com/madler/zlib.git"
			;;
		libpng)
			clone_repo "$SUITE_DIR/libpng" "https://github.com/pnggroup/libpng.git"
			;;
		libwebp)
			clone_repo "$SUITE_DIR/libwebp" "https://github.com/webmproject/libwebp.git"
			;;
		sqlite)
			if [ -f "$SUITE_DIR/sqlite/sqlite3.c" ] && [ "$FORCE" -eq 0 ]; then
				echo "[skip] $SUITE_DIR/sqlite already exists"
				return 0
			fi
			rm -rf "$SUITE_DIR/sqlite"
			mkdir -p "$SUITE_DIR/sqlite"
			local url="https://www.sqlite.org/2026/sqlite-amalgamation-3540100.zip"
			local tmpzip="$SUITE_DIR/sqlite-amalgamation.zip"
			echo "[curl] $url"
			if ! curl -fL --retry 3 -o "$tmpzip" "$url"; then
				url="https://www.sqlite.org/2025/sqlite-amalgamation-3490100.zip"
				echo "[curl] fallback $url"
				curl -fL --retry 3 -o "$tmpzip" "$url"
			fi
			unzip -q -j "$tmpzip" -d "$SUITE_DIR/sqlite"
			rm -f "$tmpzip"
			;;
		lua)
			fetch_tarball "$SUITE_DIR/lua" "https://www.lua.org/ftp/lua-5.4.7.tar.gz" 1
			;;
		luajit)
			clone_repo "$SUITE_DIR/luajit" "https://github.com/LuaJIT/LuaJIT.git" "v2.1"
			;;
		quickjs)
			clone_repo "$SUITE_DIR/quickjs" "https://github.com/bellard/quickjs.git"
			;;
		redis)
			clone_repo "$SUITE_DIR/redis" "https://github.com/redis/redis.git"
			;;
		cpython)
			clone_repo "$SUITE_DIR/cpython" "https://github.com/python/cpython.git" "3.13"
			;;
		musl)
			clone_repo "$SUITE_DIR/musl" "https://git.musl-libc.org/git/musl" "v1.2.5"
			;;
		libsodium)
			clone_repo "$SUITE_DIR/libsodium" "https://github.com/jedisct1/libsodium.git" "1.0.20-RELEASE"
			;;
		postgresql)
			fetch_tarball "$SUITE_DIR/postgresql" "https://ftp.postgresql.org/pub/source/v17.4/postgresql-17.4.tar.gz" 1
			;;
		ffmpeg)
			fetch_tarball "$SUITE_DIR/ffmpeg/src" "https://ffmpeg.org/releases/ffmpeg-7.1.1.tar.xz" 1
			;;
		git)
			fetch_tarball "$SUITE_DIR/git/git-2.48.1" "https://mirrors.edge.kernel.org/pub/software/scm/git/git-2.48.1.tar.xz" 1
			;;
		qemu)
			fetch_tarball "$SUITE_DIR/qemu/qemu-9.2.2" "https://download.qemu.org/qemu-9.2.2.tar.xz" 1
			;;
		linux)
			fetch_tarball "$SUITE_DIR/linux/linux-6.12.120" "https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.12.120.tar.xz" 1
			;;
		png-webp)
			download_one zlib
			download_one libpng
			download_one libwebp
			;;
		*)
			echo "error: unknown project '$p' (try --list)" >&2
			return 1
			;;
	esac
}

TARGETS=()
while [ $# -gt 0 ]; do
	case "$1" in
		--list)
			printf '%s\n' "${ALL_PROJECTS[@]}"
			exit 0
			;;
		--force)
			FORCE=1
			;;
		-h|--help)
			usage
			exit 0
			;;
		all)
			TARGETS=("${ALL_PROJECTS[@]}")
			;;
		*)
			TARGETS+=("$1")
			;;
	esac
	shift
done

if [ ${#TARGETS[@]} -eq 0 ]; then
	TARGETS=("${ALL_PROJECTS[@]}")
fi

for p in "${TARGETS[@]}"; do
	download_one "$p"
done
