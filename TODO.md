# EC / ECP Roadmap

- **`ecp` C++20/26 compiler (M8)**: Large real-world C++ codebase gauntlet — expand `libecxx` and C++17–26 compatibility to compile large external C++ codebases (including Qt and other real-world libraries/applications).
  - **Qt 6 bring-up order of operations**:
    1. **Claim Clang to CMake**: Let `ecp` match Clang's `--version` / `__clang__` identification (or pass `-DCMAKE_CXX_COMPILER_ID=Clang`) so Qt 6's CMake accepts the compiler and macOS Apple/Clang flag vocabulary (`-fvisibility=hidden`, `libc++`).
    2. **Disable PCH and unity builds up front**: Configure with `-DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF` to avoid `.pch` / `-x c++-header` plumbing before compiling `.cpp` files.
    3. **Split `.mm` files on macOS**: Use a small wrapper script that delegates Objective-C++ (`.mm`, e.g. `qcore_mac.mm`, `qstandardpaths_mac.mm`) to `clang++` while routing `.cpp`/`.c` to `ecp` so `QtCore` can link without an Objective-C++ frontend.
    4. **Swallow unrecognised `-W*` / `-f*` flags**: Ignore unknown warning and tuning flags in `ecp` rather than patching `CMakeLists.txt` across `qtbase`.

## Codegen & Runtime Optimisations (Deferred — `libwebp` ≤ 1.00× vs Scalar Clang)

- **Remaining `libwebp` scalar gaps**: `zlib`, `libpng`, and 4/5 Lua 5.4 benchmarks are at or ahead of Clang `-O2`; remaining `libwebp` gaps vs scalar Clang `-O2 -fno-vectorize -fno-slp-vectorize` have narrowed to `wle` ~1.10×, `wld` ~1.08×, `wlle` ~1.08×, `wlld` ~1.11× (with `dsp/enc.c` and `dsp/dec.c` already at `1.00×`, and `sieve` at `1.12×`). Raising the `1536`-vreg Chaitin-Briggs cutoff and enabling `split.meh` on linear-scan functions were evaluated and reverted due to `+30–94 MiB` `sqlite3.c -O2` RSS regressions; pressure-aware constant hoisting was also dropped due to `wle` spills on ARM64's 23-GPR ceiling. Remaining headroom is mostly NEON loop vectorisation (e.g. `VP8LAddGreenToBlueAndRed_C` / `PredictorAdd*_C` in `dsp/lossless.c`) and VP8 residual/entropy hot paths (`_DecodeImageData`, `_GetBackwardReferences`).

## Compile-Time Parallelism & Throughput

- **Dead `static` / `static inline` function pruning before lowering**: Run a lightweight call/address-taken reachability BFS over AST/sema declarations (starting from externally visible functions, constructors/destructors, and global initialisers) to skip lowering, optimising, and emitting unreachable `static` / `static inline` helpers from headers.
- **Batch / daemon mode with shared header caching (automatic multi-PCH)**: Support compiling multiple translation units in one process or a warm local daemon that caches preprocessed/parsed header state across TUs to avoid re-lexing and re-parsing common system and project headers.
- **Structural brace indexing for parallel parsing**: Pre-scan `{ ... }` pairs to parse top-level declarations first, then parse independent function bodies in parallel across worker threads to reduce serial frontend time (`lex + parse + sema`).
