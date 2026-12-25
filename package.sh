#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"

VERSION="${1:-}"
if [ -z "$VERSION" ]; then
	VERSION="$(sed -n 's/^const Version:string = "\([^"]*\)"/\1/p' driver/driver.meh | head -n 1)"
fi
VERSION="${VERSION#v}"
if [ -z "$VERSION" ]; then
	echo "error: could not determine version (pass version as argument or set Version in driver/driver.meh)" >&2
	exit 1
fi

DIST_DIR="$ROOT/dist"
mkdir -p "$DIST_DIR"

# Build macOS arm64 first, then the remaining supported platforms.
TARGETS=(
	"darwin/arm64|darwin-arm64|tar.gz"
	"darwin/x86_64|darwin-amd64|tar.gz"
	"x86_64-linux-musl|linux-amd64|tar.gz"
	"aarch64-linux-musl|linux-arm64|tar.gz"
	"freebsd/x86_64|freebsd-amd64|tar.gz"
	"freebsd/arm64|freebsd-arm64|tar.gz"
	"windows/amd64|windows-amd64|zip"
)

echo "Packaging ec v${VERSION} into ${DIST_DIR}/"
STAGE_ROOT="$(mktemp -d "${TMPDIR:-/tmp}/ec-package.XXXXXX")"
trap 'rm -rf "$STAGE_ROOT"' EXIT

for entry in "${TARGETS[@]}"; do
	IFS='|' read -r target label fmt <<< "$entry"
	out="${DIST_DIR}/ec-${VERSION}-${label}.${fmt}"
	echo "==> ${label} (${target}) -> $(basename "$out")"
	mehc package --static -T "$target" --format "$fmt" -F -o "$out" .

	stage="${STAGE_ROOT}/${label}"
	rm -rf "$stage"
	mkdir -p "$stage"
	if [ "$fmt" = "zip" ]; then
		mkdir -p "$stage/ec/bin" "$stage/ec/share/ec/modules"
		cp "$ROOT/scripts/win/ecp.cmd" "$stage/ec/bin/ecp.cmd"
		cp "$ROOT/scripts/win/ecup.cmd" "$stage/ec/bin/ecup.cmd"
		cp -R "$ROOT/include" "$stage/ec/share/ec/include"
		cp -R "$ROOT/modules/std" "$stage/ec/share/ec/modules/std"
		cp -R "$ROOT/libecxx" "$stage/ec/share/ec/libecxx"
		(cd "$stage" && zip -rq "$out" ec/bin/ecp.cmd ec/bin/ecup.cmd ec/share/ec)
	else
		tar -xzf "$out" -C "$stage"
		ln -sf ec "$stage/ec/bin/ecp"
		ln -sf ec "$stage/ec/bin/ecup"
		mkdir -p "$stage/ec/share/ec/modules"
		cp -R "$ROOT/include" "$stage/ec/share/ec/include"
		cp -R "$ROOT/modules/std" "$stage/ec/share/ec/modules/std"
		cp -R "$ROOT/libecxx" "$stage/ec/share/ec/libecxx"
		COPYFILE_DISABLE=1 tar -czf "$out" -C "$stage" ec
		if [ "$(uname -s)" = "Darwin" ] && [[ "$target" == darwin/* ]]; then
			pkg_arch="${target#darwin/}"
			pkg_out="${DIST_DIR}/ec-${VERSION}-${label}.pkg"
			rm -f "$pkg_out"
			echo "==> ${label} installer (${pkg_arch}) -> $(basename "$pkg_out")"
			"$ROOT/scripts/installer/package.sh" build "v${VERSION}" "$pkg_arch" "$out" "$pkg_out"
		fi
	fi
done

# Clean up any cross-built binaries left in the working tree.
rm -f "$ROOT/ec.exe" "$ROOT/ecup.exe" "$ROOT/ecp.exe"

echo ""
echo "Packages created in ${DIST_DIR}/:"
ls -lh "$DIST_DIR"/ec-"${VERSION}"-*
