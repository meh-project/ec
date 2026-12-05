---
name: compiler-gauntlet-debugging
description: >-
  Workflow for building and debugging large external C codebases or test suites
  against a compiler under development (such as EC). Use when compiling
  third-party C libraries/applications, triaging build failures, or verifying
  optional hardware/SIMD/128-bit code paths.
---

# Compiler Gauntlet Debugging Workflow

Follow this workflow when compiling and verifying external C projects against `ec` (or another compiler under development).

## 1. Harvest All Failures in One Pass

- Run the build with keep-going enabled: `make -k` (or `ninja -k 0`) so the build continues past the first failing translation unit.
- Save or capture the log and group failures by unique compiler error or ICE message.
- Fix an entire class of compiler bugs per round rather than patching one `.c` file at a time.

## 2. Verify Fixes Against Single Translation Units First

- Extract the exact compiler invocation for each failing file (from verbose `make` output or `ninja -v`).
- After rebuilding the compiler, re-run that exact command directly on the failing `.c` file(s) until the isolated batch passes.
- For runtime bugs, remove and rebuild only the affected `.o` file(s) and relink the target binary to verify the fix before running a full tree rebuild.
- Only trigger a full clean rebuild once the batch of isolated failures is cleared (or when a layout/ABI fix affects many object files).

## 3. Verify Configured Feature & Hardware Paths

- After `./configure` (or `cmake`/`meson`), inspect `config.log` or generated config headers whenever the project has optional 128-bit, SIMD, or hardware-crypto paths (e.g. `HAVE_TI_MODE`, `HAVE_ARMCRYPTO`, AES-NI/PCLMUL).
- Do not declare success if configure silently fell back to a portable C implementation when hardware support is expected.
- Verify via disassembly (`otool -tV` / `objdump -d`) or runtime execution that the hardware path is actually emitted and executed.
