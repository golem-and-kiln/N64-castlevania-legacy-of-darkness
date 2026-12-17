# Castlevania - Legacy of Darkness (U) [!] â€” Explorer's Guide

A plain-English map of the **Castlevania - Legacy of Darkness (U) [!]** semantic C99 codebase for researchers, modders, and contributors.

## Quick Stats

- **Source Units:** `300` C99 files (`162,135` lines, `0` readability lint findings)
- **Functions & Symbols:** `5,301` lifted functions / `5,601` named symbols
- **Recovered Types:** `2,622` structs, `16,799` named fields, `2,614` named globals

## Where to Find Things (`src/game/`)

| Subsystem | Files | What It Controls | Example Entry Points |
|---|---:|---|---|
| [`actor/`](../src/game/actor/) | 10 | Actor allocation, movement weights, hit effects, and entity spawning | `ActorCore_Math_0016`, `ActorCore_Leaf_0017`, `ActorCore_Leaf_0018` |
| [`audio/`](../src/game/audio/) | 5 | Sound banks, SPU2 channels, voice streams, and music playback | `Audio_Step_0026`, `Audio_Step_0027`, `Audio_Step_0028` |
| [`boot/`](../src/game/boot/) | 16 | Main loop, GS/VIF1 DMA setup, display buffers, and scene submission | `Archive_Step_0027`, `Archive_Step_0028`, `Archive_Step_0029` |
| [`camera/`](../src/game/camera/) | 5 | Camera projection, target tracking, and viewport math | `Camera_Leaf_0027`, `Camera_Leaf_0028`, `Camera_Math_0029` |
| [`characters/`](../src/game/characters/) | 22 | Characters subsystem routines and state | `CharCarrie_Step_0021`, `CharCarrie_Leaf_0022`, `CharCarrie_Step_0023` |
| [`combat/`](../src/game/combat/) | 5 | Action timelines, hit detection, and combat prompt flow | `CombatCore_Leaf_0007`, `CombatCore_Leaf_0008`, `CombatCore_Math_0009` |
| [`core/`](../src/game/core/) | 18 | Core engine tasks, draw slots, overlays, and mesh submission | `CoreMath_Math_0015`, `CoreMath_Leaf_0016`, `CoreMath_Step_0017` |
| [`enemy/`](../src/game/enemy/) | 9 | Enemy subsystem routines and state | `EnemyCore_Math_0012`, `EnemyCore_Step_0013`, `EnemyCore_Step_0014` |
| [`gfx/`](../src/game/gfx/) | 32 | Gfx subsystem routines and state | `GfxModel_Leaf_0026`, `Audio_TriggerIndexedEntry`, `GfxModel_Math_0027` |
| [`input/`](../src/game/input/) | 4 | Controller polling, pad remapping, and input state | `InputSave_Step_0025`, `InputSave_Step_0026`, `InputSave_Step_0027` |
| [`player/`](../src/game/player/) | 9 | Player state machine, actions, and movement physics | `PlayerCore_Leaf_0027`, `PlayerCore_Leaf_0028`, `PlayerCore_Leaf_0029` |
| [`stages/`](../src/game/stages/) | 101 | Stages subsystem routines and state | `StageArtTower_Leaf_0027`, `StageArtTower_Math_0028`, `StageArtTower_Step_0029` |
| [`ui/`](../src/game/ui/) | 21 | HUD elements, text rendering, and screen transitions | `UiHud_Leaf_0027`, `UiHud_Step_0028`, `UiHud_Leaf_0029` |
| [`world/`](../src/game/world/) | 43 | World state, sound bank/save tasks, pad polling, and channel management | `WorldDoor_Leaf_0027`, `WorldDoor_Leaf_0028`, `WorldDoor_Leaf_0029` |

## Repository Layout Explained

- **`src/game/`** â€” The readable C99 game code, organized by subsystem folder. Every file is standard C99 with named functions, structs, and fields.
- **`include/`** â€” Header files (`*.h`) defining recovered game structs, constants, and function prototypes, mirroring `src/game/`.
- **`config/symbol_addrs.txt`** â€” Master address-to-name map (`Symbol = 0xADDR;`) for every function and global variable. Ideal for importing into Ghidra or Binary Ninja.
- **`bridge/`** â€” Auto-generated ABI glue (`semantic_bridge.c` / `.h`) that connects these C99 functions to a local static recompiler. You do **not** need to read or edit these files to understand the game.
- **`docs/`** â€” Progress telemetry (`progress/`), hardware/memory documentation, and this guide.

## Browsing & Local Syntax Check

- **Search a function or global address:** look up any name in `config/symbol_addrs.txt` (or `config/functions_catalog.json`).
- **Compile-check any C file locally** (requires Clang):

```sh
clang -std=gnu99 -fsyntax-only -Wall -Wextra -Werror -Iinclude -Isrc/game src/game/<subsystem>/<file>.c
```

