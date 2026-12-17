<div align="center">
  <h1>Castlevania: Legacy of Darkness (N64)</h1>
  <h3>Kiln Decomp &amp; Golem PC Port</h3>
  <p>
    <img src="Kiln%20Decomp/docs/progress/badge-progress.svg" alt="Progress Status" />
    <img src="Kiln%20Decomp/docs/progress/badge-named.svg" alt="Named Symbols" />
    <img src="Kiln%20Decomp/docs/progress/badge-structs.svg" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it via Golem NOW!</b></a></p>
</div>

---

**`cvlod64`** splits the clean vanilla decompilation and the native PC port / mods into two unmistakable top-level folders for **Castlevania: Legacy of Darkness** (N64):

| Folder | Purpose |
|---|---|
| **[`Kiln Decomp/`](Kiln%20Decomp/)** | Clean-room vanilla semantic C99 decompilation (`src/`, `include/`, `config/`, `docs/`, `bridge/`) &mdash; kept strictly separate from PC port changes and mods so researchers can inspect or appraise the vanilla decomp directly. |
| **[`Golem PC Port/`](Golem%20PC%20Port/)** | Native PC port source, HAL, patches, CMake build configuration, and siloed `mods/` built with **Kiln** for **Golem**. |

Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, and hardware documentation live under **`Kiln Decomp/`**, while the native PC port source and mods live under **`Golem PC Port/`**.

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`Kiln Decomp/docs/GUIDE.md`)](Kiln%20Decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- **C99 Source Units:** `300` clean files (`162,135` lines, `0` lint findings)
- **Functions & Symbols:** `5,301` semantic C99 functions / `5,601` named symbols
- **Recovered Types:** `2,622` structs / `16,708` named fields / `2,614` named globals

## Subsystem Map (`Kiln Decomp/src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`Kiln Decomp/src/game/actor/`](Kiln%20Decomp/src/game/actor/) | 10 | Actor allocation, movement weights, hit effects, and entity spawning |
| [`Kiln Decomp/src/game/audio/`](Kiln%20Decomp/src/game/audio/) | 5 | Sound banks, audio mixer channels, voice streams, and music playback |
| [`Kiln Decomp/src/game/boot/`](Kiln%20Decomp/src/game/boot/) | 16 | Main loop, display setup, DMA, and scene submission |
| [`Kiln Decomp/src/game/camera/`](Kiln%20Decomp/src/game/camera/) | 5 | Camera projection, target tracking, and viewport math |
| [`Kiln Decomp/src/game/characters/`](Kiln%20Decomp/src/game/characters/) | 22 | Characters subsystem routines and state |
| [`Kiln Decomp/src/game/combat/`](Kiln%20Decomp/src/game/combat/) | 5 | Action timelines, hit detection, and combat prompt flow |
| [`Kiln Decomp/src/game/core/`](Kiln%20Decomp/src/game/core/) | 18 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`Kiln Decomp/src/game/enemy/`](Kiln%20Decomp/src/game/enemy/) | 9 | Enemy subsystem routines and state |
| [`Kiln Decomp/src/game/gfx/`](Kiln%20Decomp/src/game/gfx/) | 32 | Gfx subsystem routines and state |
| [`Kiln Decomp/src/game/input/`](Kiln%20Decomp/src/game/input/) | 4 | Controller polling, pad remapping, and input state |
| [`Kiln Decomp/src/game/player/`](Kiln%20Decomp/src/game/player/) | 9 | Player state machine, actions, and movement physics |
| [`Kiln Decomp/src/game/stages/`](Kiln%20Decomp/src/game/stages/) | 101 | Stages subsystem routines and state |
| [`Kiln Decomp/src/game/ui/`](Kiln%20Decomp/src/game/ui/) | 21 | HUD elements, text rendering, and screen transitions |
| [`Kiln Decomp/src/game/world/`](Kiln%20Decomp/src/game/world/) | 43 | World state, sound bank/save tasks, and channel management |

## Golem PC Port Contents (`Golem PC Port/`)

Native Windows x64 PC port source (port/, game/, patches/, CMakeLists.txt).

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
