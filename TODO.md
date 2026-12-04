# EC (Ennui C) Roadmap

## Milestone 2 — C Preprocessor & Standard Headers
- `#include` (`-I`, `-isystem`, macOS SDK headers)
- `#define` (object-like and function-like macros, `#` stringification, `##` token pasting)
- Conditional compilation (`#if`, `#ifdef`, `#ifndef`, `#elif`, `#else`, `#endif`), `#undef`, `#pragma`
- `-E`, `-D`, `-U`, and predefined target/standard macros

## Milestone 3 — C89/C99 Types & Aggregates
- `struct`, `union`, `enum`, `typedef`, arrays, `sizeof` on expressions/types
- `switch`/`case`/`default`, `goto`, labels
- `static`/`extern`/`const` globals, `DATA`/`BSS` sections, global and static initialisers
- Variadic functions (`va_list`, Darwin AAPCS64 stack varargs)
- Scalar floating-point (`float`/`double`) via `arm64` SIMD S/D instructions

## Milestone 4 — POOKA & Ennui (Cortex-A76) Target
- Lower ARM64 backend to `object/pooka` (`CODE`/`DATA`/`BSS `, `pooka.Relocation`, IFF `META` chunks)
- `--emit-pooka` for POOKA object inspection/roundtripping with `mob`
- ENCL linking (`pooka.Link`, `pooka.LinkChunked`) and ENBU packaging (`formats/enbu`)
- Freestanding and Ennui SDK target (`--target=aarch64-ennui`)

## Milestone 5 — Linux & FreeBSD ELF Targets
- ARM64 ELF emission via `arm64obj`
- AMD64 SysV ABI codegen via `amd64`/`amd64obj`
- Hosted ELF linking via `elfobj.LinkLinuxHosted` (including FreeBSD ABI notes)
- Targets: `aarch64-linux`, `aarch64-freebsd`, `x86_64-linux`, `x86_64-freebsd`

## Milestone 6 — Windows PE/COFF Target
- Win64 ABI codegen via `amd64`/`amd64obj.EncodeCOFF`
- PE linking via `pelink.Link` and COFF assembly via `nativeasm.AssembleAMD64COFF`
- Target: `x86_64-windows`

## Milestone 7 — C11 / C17 / C23 Compliance
- `_Generic`, `static_assert`, `alignas`/`alignof`, `_Atomic`, `thread_local`
- `nullptr`, `bool`/`true`/`false`, `typeof`, `constexpr`, `#embed`, `auto`, `[[attributes]]`, `_BitInt(N)`
- Binary literals, digit separators

## Milestone 8 — Optimising Mid-End & Native Host Execution
- SSA IR passes (mem2reg, constant folding, DCE, register allocation)
- DWARF debug info (`-g` via `object/dwarf`) and static archive support (`ar`)
- Host-native `ec` execution on FreeBSD, Linux, Windows, and Ennui
