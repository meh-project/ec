# EC / ECP Roadmap

- **`ecp` C++20/26 compiler (M8)**: Large real-world C++ codebase gauntlet — expand `libecxx` and C++17–26 compatibility to compile large external C++ codebases (including Qt and other real-world libraries/applications).

## Codegen & Runtime Optimisations (Deferred — `libwebp` ≤ 1.00× vs Scalar Clang)

- **Giant-function register allocation & VP8 decode kernels**: `zlib` and `libpng` are now at parity (`0.997×–1.01×` vs scalar Clang `-O2 -fno-vectorize -fno-slp-vectorize`); remaining `libwebp` gaps (`wle` 1.11×, `wld` 1.30×, `wlle` 1.15×, `wlld` 1.18×) centre on live-hole splitting for `>1536`-vreg linear-scan functions (`_DecodeImageData`, `_GetBackwardReferences`) and VP8 lossy decode kernels. (Pressure-aware constant hoisting was evaluated and dropped: ARM64's 23-GP-register ceiling causes hoisted constants in wide leaf loops like `_UpsampleRgbLinePair_C` to spill/rematerialise and regress `wle`.)

## Compile-Time Parallelism & Throughput

- **Intra-TU function-level parallelism (lower / opt / codegen)**: Fan out per-function IR optimisation (`optimizeOneFunc`), machine codegen (`emitFunction`), and (for `-O0`) function lowering across CPU cores using per-worker arenas and deterministic output merging. Targets a ~4–5× speedup on large single translation units (e.g. `sqlite3.c -O2` from ~7 s toward ~1.5 s) with byte-for-byte identical output.
- **Dead `static` / `static inline` function pruning before lowering**: Run a lightweight call/address-taken reachability BFS over AST/sema declarations (starting from externally visible functions, constructors/destructors, and global initialisers) to skip lowering, optimising, and emitting unreachable `static` / `static inline` helpers from headers.
- **Batch / daemon mode with shared header caching (automatic multi-PCH)**: Support compiling multiple translation units in one process or a warm local daemon that caches preprocessed/parsed header state across TUs to avoid re-lexing and re-parsing common system and project headers.
- **Structural brace indexing for parallel parsing**: Pre-scan `{ ... }` pairs to parse top-level declarations first, then parse independent function bodies in parallel across worker threads to reduce serial frontend time (`lex + parse + sema`).
