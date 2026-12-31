# EC / ECP Roadmap

## Immediate

- **`ecp` C++20/26 compiler (M8)**: Large real-world C++ codebase gauntlet — expand `libecxx` and C++17–26 compatibility to compile large external C++ codebases (QtGui/QtWidgets and other real-world libraries/applications).
- **Itanium ABI diamond virtual-base / VTT layout**: Implement full virtual-base table (VTT), construction vtables, and vbase-offset thunks so libc++ diamond-inheritance streams such as `std::stringstream` / `std::iostream` work cleanly.

## Compile-Time Parallelism & Throughput

- **Dead `static` / `static inline` function pruning before lowering**: Run a lightweight call/address-taken reachability BFS over AST/sema declarations (starting from externally visible functions, constructors/destructors, and global initialisers) to skip lowering, optimising, and emitting unreachable `static` / `static inline` helpers from headers.
- **Batch / daemon mode with shared header caching (automatic multi-PCH)**: Support compiling multiple translation units in one process or a warm local daemon that caches preprocessed/parsed header state across TUs to avoid re-lexing and re-parsing common system and project headers.
- **Structural brace indexing for parallel parsing**: Pre-scan `{ ... }` pairs to parse top-level declarations first, then parse independent function bodies in parallel across worker threads to reduce serial frontend time (`lex + parse + sema`).
