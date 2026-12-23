# EC / ECP Roadmap

- **`ecp` C++20/26 compiler (M8)**: Tracked in [docs/ecp-roadmap.md](docs/ecp-roadmap.md).

## Focused `ecp` Audits (Deferred)

- **Scope-parity matrix (`cppparse/`)**: Compare what is accepted across top-level, class-member, friend, local-block, and template-parameter positions — specifically variadic `...`, `static`/`constexpr`/`inline`/`volatile`/`noexcept`, GNU attributes, function-pointer/ref-to-array declarators, and `using`/`typedef`.
- **AST-field liveness (`cppparse` → `cppsema` → `cpplower`)**: Audit every flag and field on `Decl`, `Stmt`, `Expr`, and `Type` (like `Stmt.isStatic`) to confirm it is actually consumed in both `cppsema` and `cpplower`, rather than parsed and silently dropped.
- **Template substitution & `.clone()` completeness (`cppsema/template_ast.meh`)**: Check that every AST and `Type` field is copied in `.clone()` and traversed in `substDecl`, `substStmt`, `substExpr`, and `substType`.
- **Speculative state & SFINAE hygiene (`cppsema/`)**: Check every path that swaps `c.diags` for silent probing (partial specialisation matching, implicit copy fallback, overload checks) to verify a failed probe cannot mutate `c.types`, `c.aliases`, or `c.instantiatedDecls` before rolling back.
- **Lowering & ABI edge cases (`cpplower/`)**: Verify hidden `this` accounting in variadic member calls (especially Darwin ARM64 stack spills), local `static` storage + `__cxa_guard_*` emission, union member lifetime/dtors, and non-char string literal array sizing.
- **Scratch workspace signal cleanup (`driver/scratch.meh`)**: Wire `os.OnSignal(os.SIGINT/os.SIGTERM, ...)` to remove the active `ScratchWorkspace` on killed builds once the `mehc` direct-backend failure with `os.OnSignal` in multi-module builds is resolved.

## Compile-Time & ARC Optimisations (Pending `mehc` Updates)

- **Borrowed field getters (`borrow(self) T`)**: Once `mehc` supports returning borrowed fields/slices from methods without requiring `ret self` or blocking subsequent read-only calls, annotate hot getters (`cppparse/parser.meh` `peekText`/`peekAtText`, `cpplex.Stream.textAt`, `cppsema` `lookupType`/`resolveType`) to eliminate per-call `strRetain`/`retain` pairs in the ARC build.
- **Release packaging flags (`-O aggressive`, `--memory arena` vs `--memory arc`)**: Evaluate whether release tarballs/installers should default to `-O aggressive` and/or offer both `arc` (low-RAM CI) and `arena` (max-speed) builds.

## Codegen & Runtime Optimisations (Deferred — `libwebp` ≤ 1.00× vs Scalar Clang)

- **TBAA / type-based alias analysis (`ir/opt.meh`, `lower/`)**: Carry C type-aliasing tags on `OpLoadMem`/`OpStoreMem` to eliminate redundant struct-field reloads across non-aliasing stores (e.g. `v->mode` across `uint32_t` histogram stores in `_HistogramAddSinglePixOrCopy`, `br->range_/bits_/value_` across branches in `_GetCoeffsFast`, and `br->len_/pos_/eos_` across `*src++` in `_DecodeImageData`).
- **Live-range splitting around inner loops (`codegen/arm64/regalloc.meh`)**: Split outer-loop-only variables around hot inner loops so depth-2 inner-loop pointers (`packed_table` in `_DecodeImageData`, `chain` in `_VP8LHashChainFill`) stay in callee-saved registers while outer-loop values (`dec`, `htree_group`, `xsize`) spill outside the inner loop.
- **Register-pressure-aware constant hoisting (`ir/opt.meh`)**: Estimate loop register pressure before hoisting `OpConst` in `hoistReadOnlyLoopLoads` so wide leaf loops like `_UpsampleRgbLinePair_C` (10 YUV-to-RGB constants reloaded 4× per iteration = 40 `mov #imm`/iter) can hoist constants without triggering extra spills in register-tight loops.
