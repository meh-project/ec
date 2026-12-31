# EC / ECP Roadmap

## Immediate

- **x86-64 parallel codegen (`codegen/amd64`)**: Mirror `arm64`'s `emitAllFunctions` + `cgWorker` worker fan-out (and optionally streaming `-O0` parallel emission) in `codegen/amd64/codegen.meh` so ELF and COFF x86-64 builds run per-function codegen across `ir.ParallelJobs()` workers instead of sequentially.

- **`ecp` C++20/26 compiler (M8)**: Large real-world C++ codebase gauntlet — expand `libecxx` and C++17–26 compatibility to compile large external C++ codebases (including Qt and other real-world libraries/applications).
  - **Qt 6 bring-up order of operations**:
    1. **Claim Clang to CMake**: Let `ecp` match Clang's `--version` / `__clang__` identification (or pass `-DCMAKE_CXX_COMPILER_ID=Clang`) so Qt 6's CMake accepts the compiler and macOS Apple/Clang flag vocabulary (`-fvisibility=hidden`, `libc++`).
    2. **Disable PCH and unity builds up front**: Configure with `-DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF` to avoid `.pch` / `-x c++-header` plumbing before compiling `.cpp` files.
    3. **Split `.mm` files on macOS**: Use a small wrapper script that delegates Objective-C++ (`.mm`, e.g. `qcore_mac.mm`, `qstandardpaths_mac.mm`) to `clang++` while routing `.cpp`/`.c` to `ecp` so `QtCore` can link without an Objective-C++ frontend.
    4. **Swallow unrecognised `-W*` / `-f*` flags**: Ignore unknown warning and tuning flags in `ecp` rather than patching `CMakeLists.txt` across `qtbase`.

## Compile-Time Parallelism & Throughput

- **Dead `static` / `static inline` function pruning before lowering**: Run a lightweight call/address-taken reachability BFS over AST/sema declarations (starting from externally visible functions, constructors/destructors, and global initialisers) to skip lowering, optimising, and emitting unreachable `static` / `static inline` helpers from headers.
- **Batch / daemon mode with shared header caching (automatic multi-PCH)**: Support compiling multiple translation units in one process or a warm local daemon that caches preprocessed/parsed header state across TUs to avoid re-lexing and re-parsing common system and project headers.
- **Structural brace indexing for parallel parsing**: Pre-scan `{ ... }` pairs to parse top-level declarations first, then parse independent function bodies in parallel across worker threads to reduce serial frontend time (`lex + parse + sema`).
