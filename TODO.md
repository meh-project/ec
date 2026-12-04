# EC (Ennui C) Roadmap

## Milestone 7 — C11 / C17 / C23 Compliance
- `_Generic`, `static_assert`, `alignas`/`alignof`, `_Atomic`, `thread_local`
- `nullptr`, `bool`/`true`/`false`, `typeof`, `constexpr`, `#embed`, `auto`, `[[attributes]]`, `_BitInt(N)`
- Binary literals, digit separators

## Milestone 8 — Optimising Mid-End & Native Host Execution
- SSA IR passes (mem2reg, constant folding, DCE, register allocation)
- DWARF debug info (`-g` via `object/dwarf`) and static archive support (`ar`)
- Host-native `ec` execution on FreeBSD, Linux, Windows, and Ennui
