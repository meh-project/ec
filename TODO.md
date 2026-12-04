# EC (Ennui C) Roadmap

## Future Improvements
- Full DWARF `.debug_line` line-number tables and local variable location lists
- Graph-colouring / hardware register allocation across basic blocks
- Native `aarch64-ennui` host target suffix once `mehc` adds `ennui` target-file filtering
- Using Cocoa from C (Apple API interop test)
- Linking with Objective-C (cross-language interop test)
- Robust inline `asm` support: reject unsupported non-empty inline `asm` (or lower constraints/templates properly) instead of silently emitting no-ops, so `configure` probes (e.g. FFmpeg `HAVE_INLINE_ASM`) do not get tricked into enabling inline assembly paths
- ELF symbol alias and top-level `asm` emission: emit `__attribute__((weak, alias("...")))` and top-level `__asm__("...")` blocks into ELF objects so static linking against EC-built musl `libc.a` / `crt1.o` resolves `weak_alias` and `_start`
