#!/bin/sh
# Build or independently verify a native macOS Installer (.pkg) from an existing ec tarball.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
if [ $# -ne 5 ]; then
	echo "usage: $0 <build|check> <tag> <arm64|x86_64> <archive> <output.pkg>" >&2
	exit 2
fi
mode=$1 tag=$2 arch=$3 archive=$4 output=$5
case $tag in *'|'*|*'&'*|*'\'*) echo "error: invalid tag '$tag'" >&2; exit 2 ;; esac

team_id=${EC_TEAM_ID:-${MEH_TEAM_ID:-}}
signing_identity=${EC_SIGNING_IDENTITY:-${MEH_SIGNING_IDENTITY:-}}
installer_identity=${EC_INSTALLER_IDENTITY:-${MEH_INSTALLER_IDENTITY:-}}
notary_profile=${EC_NOTARY_PROFILE:-${MEH_NOTARY_PROFILE:-Meh}}

signed=no
if [ -n "$team_id" ]; then
	case $team_id in *[!A-Z0-9]*) echo "error: invalid team ID" >&2; exit 2 ;; esac
	signed=yes
fi
case $arch in arm64|x86_64) ;; *) echo "error: unsupported arch '$arch'" >&2; exit 2 ;; esac
case $mode in build|check) ;; *) echo "error: unsupported mode '$mode'" >&2; exit 2 ;; esac
[ -s "$archive" ] || { echo "error: missing archive: $archive" >&2; exit 1; }

work=$(mktemp -d "${TMPDIR:-/tmp}/ec-installer.XXXXXX")
trap 'rm -rf "$work"' EXIT
trap 'exit 1' HUP INT TERM
fail() { echo "$output: expected $*" >&2; exit 1; }

mkdir -p "$work/archive" "$work/root/usr/local" "$work/root/private/etc/paths.d" "$work/scripts"
tar -xzf "$archive" -C "$work/archive"
[ -d "$work/archive/ec" ] && [ -f "$work/archive/ec/bin/ec" ] || fail 'ec/bin/ec inside archive'

prefix=$work/root/usr/local/ec
mv "$work/archive/ec" "$prefix"
install -m 755 "$root/scripts/uninstall-ec.sh" "$prefix/bin/ec-uninstall"
sed "s|@TAG@|$tag|g" "$root/scripts/installer/preinstall" > "$work/scripts/preinstall"
chmod 755 "$work/scripts/preinstall"
cp "$root/scripts/installer/postinstall" "$work/scripts/postinstall"
chmod 755 "$work/scripts/postinstall"
printf '/usr/local/ec/bin\n' > "$work/root/private/etc/paths.d/ec"
plutil -create xml1 "$prefix/InstallInfo.plist"
plutil -insert Version -string "$tag" "$prefix/InstallInfo.plist"
sed -e "s|@TAG@|$tag|g" -e "s|@VERSION@|${tag#v}|g" -e "s|@ARCH@|$arch|g" "$root/scripts/installer/distribution.xml" > "$work/Distribution"

if [ "$mode" = build ]; then
	if [ "$signed" = yes ]; then
		: "${signing_identity:?expected EC_SIGNING_IDENTITY or MEH_SIGNING_IDENTITY}"
		: "${installer_identity:?expected EC_INSTALLER_IDENTITY or MEH_INSTALLER_IDENTITY}"
		for file in "$prefix"/bin/* "$prefix"/lib/*.dylib; do
			[ -e "$file" ] || continue
			[ ! -L "$file" ] || continue
			[ "$file" != "$prefix/bin/ec-uninstall" ] || continue
			codesign --force --options runtime --timestamp --sign "$signing_identity" "$file"
		done
		pkgbuild --root "$work/root" --ownership recommended --install-location / --identifier se.meh.ec --version "${tag#v}" --scripts "$work/scripts" "$work/compiler.pkg"
		productbuild --distribution "$work/Distribution" --package-path "$work" --sign "$installer_identity" "$work/product.pkg"
		xcrun notarytool submit "$work/product.pkg" --keychain-profile "$notary_profile" --wait --output-format plist > "$work/notary.plist"
		[ "$(plutil -extract status raw "$work/notary.plist")" = Accepted ] || fail 'Apple notarisation status Accepted'
		xcrun stapler staple "$work/product.pkg"
	else
		pkgbuild --root "$work/root" --ownership recommended --install-location / --identifier se.meh.ec --version "${tag#v}" --scripts "$work/scripts" "$work/compiler.pkg"
		productbuild --distribution "$work/Distribution" --package-path "$work" "$work/product.pkg"
	fi
	pkg=$work/product.pkg
else
	pkg=$output
fi

if [ "$signed" = yes ]; then
	pkgutil --check-signature "$pkg" > "$work/signature" || fail 'valid Installer signature'
	grep -E "^[[:space:]]*1\. Developer ID Installer: .* \($team_id\)$" "$work/signature" >/dev/null || fail "Developer ID Installer team $team_id"
	xcrun stapler validate "$pkg" || fail 'a valid stapled ticket'
	spctl --assess --type install "$pkg" || fail 'Gatekeeper install acceptance'
fi

pkgutil --expand-full "$pkg" "$work/expanded"
expanded=$work/expanded/compiler.pkg
cmp "$expanded/Scripts/preinstall" "$work/scripts/preinstall" || fail 'matching preinstall script'
cmp "$expanded/Scripts/postinstall" "$work/scripts/postinstall" || fail 'matching postinstall script'
actual=$expanded/Payload/usr/local/ec
[ -f "$actual/bin/ec" ] && [ -L "$actual/bin/ecp" ] && [ -L "$actual/bin/ecup" ] && [ -x "$actual/bin/ec-uninstall" ] || fail 'expected ec binaries and symlinks in payload'
cmp "$expanded/Payload/private/etc/paths.d/ec" "$work/root/private/etc/paths.d/ec" || fail 'matching paths.d entry'
cmp "$actual/InstallInfo.plist" "$prefix/InstallInfo.plist" || fail 'matching InstallInfo.plist'

if [ "$signed" = yes ]; then
	for file in "$actual"/bin/* "$actual"/lib/*.dylib; do
		[ -e "$file" ] || continue
		[ ! -L "$file" ] || continue
		[ "$file" != "$actual/bin/ec-uninstall" ] || continue
		codesign --verify --strict -R="anchor apple generic and certificate leaf[subject.OU] = \"$team_id\" and certificate leaf[field.1.2.840.113635.100.6.1.13] exists" "$file" || fail "$file signed by $team_id"
	done
fi

if [ "$pkg" != "$output" ]; then
	mv -f "$pkg" "$output"
fi
