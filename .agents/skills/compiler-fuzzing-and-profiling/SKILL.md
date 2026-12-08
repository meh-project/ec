---
name: compiler-fuzzing-and-profiling
description: >-
  Workflow for differential fuzzing, automated test-case reduction, binary size
  diffing, and Apple Silicon microarchitecture profiling of a C compiler (such
  as EC) against Clang using csmith, creduce, bloaty, llvm-mca, and sample. Use
  when hunting optimiser/codegen miscompilations, shrinking reproducers, or
  auditing code size and runtime gaps against Clang.
---

# Compiler Fuzzing, Reduction, and Profiling Workflow

## 1. Differential Fuzzing with Csmith

- Locate the Homebrew Csmith runtime headers dynamically (e.g. `/opt/homebrew/Cellar/csmith/*/include/csmith-*`).
- Run inside a temporary `/tmp` directory (Csmith writes a stray `platform.info` file into the current working directory — never run it in the repository root, and delete the `/tmp` directory when finished).
- Generate bounded test cases and guard execution with a 2-second timeout using `perl -e 'alarm 2; exec @ARGV'`:
  - `csmith --seed "$s" --max-funcs 5 --max-block-depth 3 > "p_${s}.c"`
  - Compile and run with `clang -O2 -w -I"$CSINC"`; skip the seed if Clang times out or fails.
  - Compile and run with `./ec -O2 -I"$CSINC"`.
  - On checksum mismatch, immediately triage with `./ec -O0`:
    - `ec -O0 == clang -O2` → `-O1`/`-O2` optimiser or codegen-opt bug (also check `-O1` to narrow further).
    - `ec -O0 != clang -O2` → frontend, layout, or `-O0` lowering/codegen bug.
  - Pass `1` as `argv[1]` to a Csmith binary (`./prog 1`) to print per-variable `transparent_crc` hashes and pinpoint the first diverging global.

## 2. Automated Test-Case Reduction with C-Reduce

- Keep `#include "csmith.h"` in the working copy instead of preprocessing — reducing a ~30 KiB file is much faster than a ~200 KiB preprocessed translation unit.
- Guard the interestingness test script with Clang UBSan so `creduce` cannot introduce undefined behaviour:
  ```bash
  clang -O0 -w -Werror=return-type -Werror=implicit-function-declaration \
        -Werror=uninitialized -fsanitize=undefined -fno-sanitize-recover=all \
        -I"$CSINC" r.c -o cl_ub 2>/dev/null || exit 1
  ```
- Verify the interestingness script exits `0` on the unreduced file before invoking `creduce --n 4 ./test.sh r.c`.
- Do not rebuild `./ec` while `creduce` is running if the script invokes the workspace binary directly.

## 3. Code-Size Diffing with Bloaty

- Compile matching `.o` files with `./ec -O2 -c` and `clang -O2 -c -w` into `/tmp` and diff sections and top symbols:
  - `bloaty -d sections ec.o -- clang.o` (catches section-level gaps such as un-deduplicated `,__cstring` or `,__data` vs `,__const`).
  - `bloaty -d symbols -n 20 ec.o -- clang.o` (surfaces the largest per-function `__text` outliers).
- Avoid macOS `awk` `strtonum` (unsupported on BSD awk); use `bloaty` or `perl` for hex size parsing.

## 4. Microarchitecture & Runtime Profiling on Apple Silicon

- **Static pipeline modelling (`llvm-mca`)**: extract hot loop assembly and run `llvm-mca -mtriple=arm64-apple-darwin -mcpu=apple-m1` to compare instruction count, uOp count (e.g. writeback addressing overhead), IPC, and `Block RThroughput` against Clang.
- **Runtime sampling (`sample`)**: always run a single long-running binary loop directly when attaching `sample`; never wrap short runs in a shell `for` loop (which samples `bash` instead of the child binary).
