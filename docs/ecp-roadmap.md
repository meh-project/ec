# `ecp` C++20/26 Compiler Roadmap

`ecp` is a module-first C++20/26 compiler sharing `ec`'s IR (`ir`), SSA optimiser, ARM64/AMD64 codegen, ELF/Mach-O/COFF backends, linkers, and `ecup` sysroot discovery.

## Design Principles

- **Shared helpers over duplication**: Extract common plumbing (driver resource discovery, CLI flags, IR/backend helpers, preprocessor/search paths) into shared packages with thin C (`ec`) and C++ (`ecp`) consumers.
- **`-fno-runtime` (`-fno-exceptions -fno-rtti`) by default**: Zero hidden unwind-table or RTTI overhead out of the box. `-fno-exceptions`, `-fno-rtti`, and `-fno-runtime` are accepted as explicit confirmations; `-fexceptions`, `-frtti`, and `-fruntime` opt in once M6 lands, keeping `__cpp_exceptions` and `__cpp_rtti` strictly in sync.
- **Single `.bmi` body format**: One lazy, indexed AST-blob table in `.bmi` v2 serves both `inline` functions (M2) and templates (M3) without format churn.

## Milestones

- **M1 (Done)** — Preprocessor-free C++20/26 modules (`export module`, `import`, `export { ... }`), flat `"ECBM"` `.bmi`, Itanium module mangling (`W<len><name>`, `C1`/`C2`/`D1`/`D2`), classes with `public`/`private`, ctors/dtors/member init lists, deterministic RAII cleanup stack, overloading, default args, `enum class`, `using`, `constexpr`, `static_assert`, 3-module smoke test.
- **M2 (Done)** — Core value semantics, operators, and bundled auto-cached `std` module:
  - **Language**: operator overloading, `T&&` rvalue references, compiler-intrinsic `std::move`, copy/move constructors & assignment, `= default` / `= delete`, `auto` deduction, `new`/`delete` & placement `new`, range-`for`, `static` class members, `inline` functions, module partitions (`export module M:part;`, `export import :part;`).
  - **ABI & Infrastructure**: 16-byte register-pair (`dst`/`dst2`) & >16-byte hidden `sret` struct returns, weak/`linkonce_odr` linkage across ELF/Mach-O/COFF, basic Argument-Dependent Lookup (ADL), lazy indexed AST-blob table in `.bmi` v2, `-fno-runtime` default flag, auto-discovered & per-target cached `modules/std/`.
  - **Library (`modules/std/`)**: `std:cstdint`, `std:memory`, `std:string_view`, `std:string`, `std:io` (fixed `std::println` overloads).
- **M3 (Done)** — Templates & generic `libecxx` foundation:
  - **Language**: function & class templates, partial/full specialisation, template parameter packs (`Args...`, `sizeof...(Args)`), `typename`, alias & variable templates, `decltype`, `constexpr` functions, `if constexpr`, `alignas` & unrestricted `union`, basic `concepts` / `requires`-clauses, explicit destructor calls (`ptr->~T()`), `.bmi` v3 template declaration blobs, Itanium template argument mangling (`I...E`, `L...E`).
  - **Library (`modules/std/`)**: `std:type_traits`, `std:utility` (`pair`, `tuple`, `get`, `swap`, `exchange`), `std:memory` (`unique_ptr`, `make_unique`), `std:span`, `std:array`, `std:vector`, `std:optional`, `std:expected`, `std:algorithm`, variadic `std:io` (`print`/`println`), re-exported from `std`.
- **M4 (Done)** — Inheritance, polymorphism & lambdas:
  - **Language**: single & multiple inheritance (with `this`-adjustment thunks and deleting destructors), `virtual` methods & destructors, Itanium vtables (`_ZTV`, `_ZThn`), `override`/`final`, pure virtual (`= 0`) & abstract classes, `friend` classes/functions (out-of-line and inline), lambdas (value/ref/`[this]`/`[=]`/`[&]` captures, `mutable`, `noexcept`, captureless → function-pointer conversion), function/function-pointer types (`R(Args...)`, `R(*)(Args...)`), `noexcept` specifier & `noexcept(expr)` operator, `.bmi` v4 vtable/base metadata.
  - **Library (`modules/std/`)**: `std:functional` (`std::function<R(Args...)>`, `std::hash<T>`), `std:format` (`std::format`, `std::to_string`), `std:map`, `std:unordered_map`, `std:filesystem`, `std:thread` (`std::mutex`, `std::lock_guard`, `std::thread`), re-exported from `std`.
- **M5** — Preprocessor bridge, C++11–17 header compatibility & Third-Party Gauntlet:
  - **Language**: reuse `ec`'s `preproc` for `#include`, global module fragment (`module;`), header units, C `va_list` (`...`), bitfields, `goto` (`cppsema` rejects jumping over non-trivial variable initialisations; `cpplower` unwinds RAII scopes crossed by backward/exiting jumps).
  - **Library**: thin compatibility headers (`<vector>`, `<string>`, `<cstdint>`, `<algorithm>`, `<memory>`, flat non-virtual `<iostream>`).
  - **Gauntlet**: build & pass `fmt` (`FMT_EXCEPTIONS=0`), `nlohmann/json` (`JSON_NOEXCEPTION`), and `Catch2` (`CATCH_CONFIG_NO_EXCEPTIONS`) before touching unwind tables.
- **M6** — Opt-in `-fruntime` (`-fexceptions` / `-frtti`) & legacy C++98:
  - Zero-cost Itanium exceptions (`try`/`catch`/`throw`, `.eh_frame`/LSDA unwind tables, `_Unwind_Resume`, `__cxa_throw`), `dynamic_cast`/`typeid` RTTI.
