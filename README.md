# ec — Ennui C

`ec` (C) and `ecp` (C++20/26) are compilers written in Meh, targeting Ennui (Cortex-A76 / AArch64) as well as macOS, FreeBSD, Linux, and Windows. They reuse Meh's standard library for object formats (`object/pooka`, `formats/iff`, Mach-O, ELF, COFF/PE, ENCL/ENBU), instruction encoding (`asm/arm64`, `asm/arm64obj`, `asm/amd64`, `asm/amd64obj`), assembly (`asm/nativeasm`), and linking (`link/macholink`, `object/elfobj`, `link/pelink`, `object/pooka`), while allowing external assembler and linker overrides. Both are designed for a low memory footprint (under half of `clang++` RSS on heavy C++ headers), making them well-suited for memory-constrained CI/CD runners.

In addition to its own unit tests, `ec` is validated against a suite of unmodified real-world C codebases — including zlib, libpng, libwebp, SQLite, Lua, LuaJIT, QuickJS, Redis, CPython, musl, libsodium, PostgreSQL, FFmpeg, Git, QEMU, and Linux 6.12 LTS (`ARCH=arm64`, which boots cleanly to `/sbin/init` on `ec`-compiled `qemu-system-aarch64`).

## Build

```sh
# Low-memory build (default in mehkfile: -O aggressive --memory arc) —
# choose this if you're short on RAM or running on CI/CD runners:
mehc build

# Maximum-speed build (arena) — choose this if you bought RAM before 2025:
mehc build -O aggressive --memory arena

ln -sf ec ecp
ln -sf ec ecup
```

`ec` is a single multi-call binary providing `ec` (C), `ecp` (C++), and `ecup` (sysroot manager) via symlinks on Unix-like systems (`ec --ecp ...` / `ec --ecup ...` also select the mode explicitly, and Windows packages include `ecp.cmd` and `ecup.cmd` wrappers).

The ARC build beats `clang++` compile times on heavy `libc++` headers while using under half the RAM (~62 MB vs ~160 MB); the arena build compiles ~40% faster than `clang++` with a smaller binary (~4.8 MB vs ~7.8 MB) while still staying below `clang++` peak RSS (~159 MB).

## Usage

```sh
./ec hello.c -o hello
./ec -O2 -g hello.c -o hello
./ec -E -Iinclude -DDEBUG=1 hello.c
./ec -c foo.c -o foo.o
./ec -S foo.c -o foo.s
./ec main.c -Llib -lmylib -o app
./ec --target=aarch64-ennui --emit-pooka app.c -o app.pooka
./ec --target=aarch64-ennui --emit-enbu app.c -o app.enbu
./ec --target=x86_64-linux app.c -o app.elf
./ec --target=x86_64-freebsd app.c -o app.freebsd
./ec --target=x86_64-windows app.c -o app.exe
./ec --as=/usr/bin/as --ld=/usr/bin/ld hello.c -o hello
EC_AS=/usr/bin/as EC_LD=/usr/bin/ld ./ec hello.c -o hello
```

Tool override precedence: `--as`/`--ld` > `EC_AS`/`EC_LD` > embedded Meh stdlib (`--as=internal` / `--ld=internal` forces the embedded implementation).

## Cross-Compilation Sysroots (`ecup`)

`ec` auto-discovers cached Linux musl and FreeBSD sysroots from the shared Meh toolchain cache when `--sysroot` is omitted (`--sysroot` always wins; `*-linux-gnu` never substitutes musl). Use the companion `ecup` tool (built and packaged alongside `ec`) to manage cached sysroots:

```sh
./ecup list
./ecup install x86_64-linux-musl freebsd/amd64
./ecup update
./ec --target=x86_64-linux-musl hello.c -o hello
```

## Test

Unit tests:

```sh
mehc test .
```

Third-party integration suite (sources are fetched on demand and excluded from Git):

```sh
./test-suite/download.sh          # or: ./test-suite/download.sh zlib sqlite lua
./test-suite/build-all.sh         # uses ./ec if present, otherwise ec on PATH
./test-suite/build-all.sh zlib sqlite lua
```

## Install & Package

```sh
mehc install --prefix /usr/local
mehc package
```
