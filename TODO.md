# EC / ECP Roadmap

- **`ecp` C++20/26 compiler (M8)**: Tracked in [docs/ecp-roadmap.md](docs/ecp-roadmap.md).

## Focused `ecp` Audits (Deferred)

- **Scope-parity matrix (`cppparse/`)**: Compare what is accepted across top-level, class-member, friend, local-block, and template-parameter positions — specifically variadic `...`, `static`/`constexpr`/`inline`/`volatile`/`noexcept`, GNU attributes, function-pointer/ref-to-array declarators, and `using`/`typedef`.
- **AST-field liveness (`cppparse` → `cppsema` → `cpplower`)**: Audit every flag and field on `Decl`, `Stmt`, `Expr`, and `Type` (like `Stmt.isStatic`) to confirm it is actually consumed in both `cppsema` and `cpplower`, rather than parsed and silently dropped.
- **Template substitution & `.clone()` completeness (`cppsema/template_ast.meh`)**: Check that every AST and `Type` field is copied in `.clone()` and traversed in `substDecl`, `substStmt`, `substExpr`, and `substType`.
- **Speculative state & SFINAE hygiene (`cppsema/`)**: Check every path that swaps `c.diags` for silent probing (partial specialisation matching, implicit copy fallback, overload checks) to verify a failed probe cannot mutate `c.types`, `c.aliases`, or `c.instantiatedDecls` before rolling back.
- **Lowering & ABI edge cases (`cpplower/`)**: Verify hidden `this` accounting in variadic member calls (especially Darwin ARM64 stack spills), local `static` storage + `__cxa_guard_*` emission, union member lifetime/dtors, and non-char string literal array sizing.

## Next `ecp` Performance, `.o` Size & Memory Optimisations

Profiled on `meh-bootstrap` (`codegen.cpp`, `main.cpp`, `sema.cpp`) against `clang++ -O2`:

- **Lazy / cached Itanium mangling (`cppmangle/`, `cppsema/types.meh`)**: `cppmangle` is ~10–12% of `codegen.cpp` compile time because `buildFuncSig` eagerly mangles every method of every instantiated class template even when never called, and `mangler.encodeType` re-encodes identical `Type` nodes repeatedly. Defer mangling of uncalled class-template methods until referenced (or cache encoded type fragments).
- **Avoid eager `substDecl` cloning of unused class-template method bodies (`cppsema/template.meh`)**: Instantiating `libc++` and `llvm::ADT` class templates clones and substitutes all member function declarations/bodies up front; deferring method-body substitution until the method is actually called cuts both `cppsema` time (66% of `codegen.cpp`) and peak RSS (`2.27 GB` on `codegen.cpp` vs `643 MB` for `clang++`).
- **Intern `Type` wrappers and qualified-name keys (`cppsema/`)**: `resolveType` and `lookupType` dominate `cppsema.Check`; interning common `const T` / `T*` / `T&` wrappers and caching `qualKey` lookups reduces heap churn and peak RSS.
- **Release `unit.rawSrc` and deferred token slices after sema (`cppdriver/driver.meh`, `cppparse/`)**: Ensure raw source buffers and deferred-body token slices are dropped as soon as `cppsema.Check` finishes and before IR lowering / `-O2` / codegen run.
- **Finish flat-slice conversion in `ir/opt.meh` (`foldAndSimplify` main loop)**: The pre-scan and `bp` loop now use flat slices, but the main loop still uses ~15 `map[int64]...` tables keyed by dense `vreg` (`isConst`, `constVal`, `hasBits`, `posBits`, `hasRange`, `minS`, `maxS`, `zextWidth`, `sextWidth`, `isBool01`, etc.). Converting the hottest ones to flat slices indexed by `vreg` will further speed up `OptimizeIR`.
- **Close remaining `.o` size gap (`ir/inline.meh`, `cpplower/`)**: After Wave 1, `main.o` (`1.68 MB` vs `367 KB` clang) and `codegen.o` (`1.83 MB` vs `804 KB` clang) still carry extra size from un-inlined small `sret`/struct-returning wrappers, weak/linkonce template instantiations, and vtable/thunk bloat. Tune `inlineSmallStaticsAtO2` for small `sret` wrappers and prune unreferenced weak/linkonce functions and vtables after inlining.
