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
for entry in "${TARGETS[@]}"; do
	IFS='|' read -r target label fmt <<< "$entry"
	out="${DIST_DIR}/ec-${VERSION}-${label}.${fmt}"
	echo "==> ${label} (${target}) -> $(basename "$out")"
	mehc package --static -T "$target" --format "$fmt" -F -o "$out" .
done

# Clean up any cross-built binaries left in the working tree.
rm -f "$ROOT/ec.exe" "$ROOT/ecup.exe" "$ROOT/ecp.exe"

echo ""
echo "Packages created in ${DIST_DIR}/:"
ls -lh "$DIST_DIR"/ec-"${VERSION}"-*
