# EC / ECP Roadmap

- **`ecp` C++20/26 compiler (M8)**: Large real-world C++ codebase gauntlet — expand `libecxx` and C++17–26 compatibility to compile large external C++ codebases (including Qt and other real-world libraries/applications).

## Codegen & Runtime Optimisations (Deferred — `libwebp` ≤ 1.00× vs Scalar Clang)

- **Giant-function register allocation & VP8 decode kernels**: `zlib` and `libpng` are now at parity (`0.997×–1.01×` vs scalar Clang `-O2 -fno-vectorize -fno-slp-vectorize`); remaining `libwebp` gaps (`wle` 1.11×, `wld` 1.30×, `wlle` 1.15×, `wlld` 1.18×) centre on live-hole splitting for `>1536`-vreg linear-scan functions (`_DecodeImageData`, `_GetBackwardReferences`) and VP8 lossy decode kernels. (Pressure-aware constant hoisting was evaluated and dropped: ARM64's 23-GP-register ceiling causes hoisted constants in wide leaf loops like `_UpsampleRgbLinePair_C` to spill/rematerialise and regress `wle`.)
