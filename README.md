# ec — Ennui C

`ec` is a C compiler written in Meh, targeting Ennui (Cortex-A76 / AArch64) as well as macOS, FreeBSD, Linux, and Windows. It reuses Meh's standard library for object formats (`object/pooka`, `formats/iff`, Mach-O, ELF, COFF/PE, ENCL/ENBU), instruction encoding (`arm64`/`arm64obj`, `amd64`/`amd64obj`), assembly (`nativeasm`), and linking (`macholink`, `elfobj`, `pelink`, `object/pooka`), while allowing external assembler and linker overrides.

## Build

```sh
mehc build
```

## Usage

```sh
./ec hello.c -o hello
./ec -E -Iinclude -DDEBUG=1 hello.c
./ec -c foo.c -o foo.o
./ec -S foo.c -o foo.s
./ec --as=/usr/bin/as --ld=/usr/bin/ld hello.c -o hello
EC_AS=/usr/bin/as EC_LD=/usr/bin/ld ./ec hello.c -o hello
```

Tool override precedence: `--as`/`--ld` > `EC_AS`/`EC_LD` > embedded Meh stdlib (`--as=internal` / `--ld=internal` forces the embedded implementation).

## Test

```sh
mehc test preproc
mehc test lexer
mehc test sema
mehc test driver
mehc test codegen/arm64
```

## Install & Package

```sh
mehc install --prefix /usr/local
mehc package
```
