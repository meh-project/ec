# EC (Ennui C) Roadmap

## Cross-Compilation Toolchains & `ecup`

- **Shared sysroot discovery (pending Meh stdlib module):** Once `mehc`'s sysroot/plugin registry and cache logic moves into Meh's stdlib, wire `ec` to auto-discover already-installed target sysroots (e.g. `x86_64-linux-musl`, `aarch64-linux-musl`, `freebsd-amd64`, `freebsd-arm64`, and any future Windows sysroot) when `--sysroot` is omitted, without performing implicit network downloads during compilation.
- **`ecup` companion tool:** Build and ship a separate updater/sysroot manager (`ecup`) in `ec`'s release distributions to list, install, update, and remove target sysroots in the shared cache (and optionally update `ec` itself) without requiring `mehc` to be installed.
- **Target C headers:** Ensure shared sysroot archives include `usr/include` (or a header layer) so `ec` can preprocess and compile C against them out of the box.
