# EC / ECP Roadmap

- **`ecp` C++20/26 compiler (M8)**: Large real-world C++ codebase gauntlet — expand `libecxx` and C++17–26 compatibility to compile large external C++ codebases (including Qt and other real-world libraries/applications).

## Compile-Time & ARC Optimisations (Pending `mehc` Updates)

- **Borrowed field getters (`borrow(self) T`)**: Once `mehc` supports returning non-`self` borrowed fields/slices from methods without blocking subsequent mutating calls on the receiver, annotate hot getters (`cppparse/parser.meh` `peekText`/`peekAtText`, `cpplex.Stream.textAt`, `cppsema` `lookupType`/`resolveType`) to eliminate per-call `strRetain`/`retain` pairs in the ARC build.
- **Outer-phase `mem.Rewind` under `--memory=arena`**: Re-evaluate whole-TU / per-header arena rewinds once Meh runtime and stdlib lazy globals (`runtime/host.meh` `runtimeEnvEnsureState`, `asm/arm64/registers.meh`, `appletools`) allocate outside the rewindable bump arena.

## Codegen & Runtime Optimisations (Deferred — `libwebp` ≤ 1.00× vs Scalar Clang)

- **Giant-function register allocation & VP8 decode kernels**: `zlib` and `libpng` are now at parity (`0.997×–1.01×` vs scalar Clang `-O2 -fno-vectorize -fno-slp-vectorize`); remaining `libwebp` gaps (`wle` 1.11×, `wld` 1.30×, `wlle` 1.15×, `wlld` 1.18×) centre on live-hole splitting for `>1536`-vreg linear-scan functions (`_DecodeImageData`, `_GetBackwardReferences`) and VP8 lossy decode kernels. (Pressure-aware constant hoisting was evaluated and dropped: ARM64's 23-GP-register ceiling causes hoisted constants in wide leaf loops like `_UpsampleRgbLinePair_C` to spill/rematerialise and regress `wle`.)
