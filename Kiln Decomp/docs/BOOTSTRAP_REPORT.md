# N64 Semantic Bootstrap — Castlevania - Legacy of Darkness (`ND4E`)

- **ROM (Read-Only):** `Castlevania - Legacy of Darkness (U) [!].v64` (16.0 MiB, `v64 (byte-swapped)`, `.z64` SHA-1 `879ead98f197fd05edda867655da5b1ce25aa5b8`)
- **CIC / Entry:** `CIC-6102 / 7101` | `0x80000400`
- **Source Compiler Fingerprint:** `IDO` (semantic host build uses `clang -std=gnu99`)
- **Code Span:** `~1538 KB` `.text` across `19` regions (`6069` `jr $ra`, `4422` non-leaf prologs)
- **Markers:** Nisitenma-Ichigo, RNC1, zlib

## Semantic-Only Workflow
1. Generate the untouched `N64Recomp` + `RT64` oracle inside `recomp/`.
2. Quarantine `libultra` / RSP microcodes / decompression first in `config/symbol_addrs.txt`.
3. Lift studio C99 into `decomp/src/game/` via `splat64` + `m2c` + Ghidra 12.2 (`MIPS:BE:32:default`).
4. Register lifted functions in `config/overrides.json` and run `python tools/decomp_tools.py bridge`.
5. Run `python tools/decomp_tools.py verify --observer` after each milestone.
