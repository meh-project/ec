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

- **No-ARC / bump-arena build mode**: Re-benchmark `ec` and `ecp` once `mehc` exposes its upcoming no-ARC / arena memory mode (ARC `retain`/`release`/`strRetain`/`strRelease`/`listRelease`/`mapTeardown` currently accounts for ~25–30% of compile time, ~200–250 ms on a 13-header `libc++` TU) and measure speed vs peak RSS trade-offs.
- **Borrowed field getters (`borrow(self) T`)**: Once `mehc` supports returning borrowed fields/slices from methods without requiring `ret self` or blocking subsequent read-only calls, annotate hot getters (`cppparse/parser.meh` `peekText`/`peekAtText`, `cpplex.Stream.textAt`, `cppsema` `lookupType`/`resolveType`) to eliminate per-call `strRetain`/`retain` pairs.
- **Release build flags (`-O aggressive --static-runtime --static-stdlib`)**: Evaluate adopting `-O aggressive` + embedded runtime/stdlib for release builds (already measured at -70 ms / -632 M instructions on `ecp`, down to ~0.91 s real / ~78.8 MB Max RSS).
