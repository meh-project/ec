#!/bin/sh
# Installed with ec. Only remove ec's own tree, PATH entry, and receipt.
set -eu
force=no
prefix=/usr/local/ec
for arg do
	case $arg in --force) force=yes ;; /*/ec) prefix=$arg ;; *) echo 'usage: ec-uninstall [--force] [/absolute/prefix/ec]' >&2; exit 2 ;; esac
done
case $prefix/ in *//*|*/../*|*/./*) echo "$prefix: expected a canonical absolute path" >&2; exit 2 ;; esac
# Follow no prefix components. A symlink inside the tree is removed as a link.
parent=$prefix
while [ "$parent" != / ]; do
	[ ! -L "$parent" ] || { echo "$parent: expected a real ec installation directory" >&2; exit 1; }
	parent=$(dirname "$parent")
done
[ -e "$prefix" ] || exit 0
[ ! -L "$prefix/bin" ] && [ -f "$prefix/bin/ec" ] && [ ! -L "$prefix/bin/ec" ] ||
	{ echo "$prefix: expected a recognisable ec installation" >&2; exit 1; }
[ "$force" = yes ] || { echo "Run ec-uninstall --force to remove $prefix." >&2; exit 1; }
rm -rf -- "$prefix"
case $prefix in
*/usr/local/ec)
	volume=${prefix%/usr/local/ec}
	entry=$volume/private/etc/paths.d/ec
	if [ ! -L "$volume/private" ] && [ ! -L "$volume/private/etc" ] && [ ! -L "$volume/private/etc/paths.d" ] &&
		[ ! -L "$entry" ] && [ -f "$entry" ] && printf '/usr/local/ec/bin\n' | cmp -s - "$entry"; then rm -f "$entry"; fi
	if pkgutil --volume "${volume:-/}" --pkg-info se.meh.ec >/dev/null 2>&1; then
		pkgutil --volume "${volume:-/}" --forget se.meh.ec >/dev/null
	fi ;;
esac
