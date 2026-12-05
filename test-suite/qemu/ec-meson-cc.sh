#!/bin/sh
# Meson compiler wrapper for QEMU: presents GCC-compatible --version / -dM
# probes while delegating all compilation and linking to ec.
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
if [ -n "${EC:-}" ]; then
    EC_BIN="$EC"
elif [ -x "$SCRIPT_DIR/../../ec" ]; then
    EC_BIN="$SCRIPT_DIR/../../ec"
else
    EC_BIN="$(command -v ec)"
fi

if [ "$1" = "--version" ]; then
    echo "ec (Free Software Foundation compatible) 11.0.0"
    exit 0
fi
if [ "$1" = "-Wl,--version" ]; then
    echo "ld: unknown option: --version" >&2
    exit 1
fi
if [ "$1" = "-Wl,-v" ]; then
    exec /usr/bin/ld -v
fi
for a in "$@"; do
    if [ "$a" = "-dM" ]; then
        echo "#define __GNUC__ 11"
        echo "#define __GNUC_MINOR__ 0"
        echo "#define __GNUC_PATCHLEVEL__ 0"
        exec "$EC_BIN" "$@"
    fi
done
exec "$EC_BIN" "$@"
