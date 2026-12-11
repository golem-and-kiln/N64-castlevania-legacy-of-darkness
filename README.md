<div align="center">
  <h1>Castlevania: Legacy of Darkness (N64) — Golem Project</h1>
  <p>
    <img src="docs/progress/badge-progress.svg" alt="Progress Status" />
    <img src="docs/progress/badge-named.svg" alt="Named Symbols" />
    <img src="docs/progress/badge-structs.svg" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
</div>

---

**`cvlod64-golem`** is the Golem repository for **Castlevania - Legacy of Darkness** — Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, hardware docs, and native Windows PC port for **Castlevania: Legacy of Darkness** (NTSC-U).

> **Start Here:** New to this codebase? Read the plain-English **[Explorer's Guide (`docs/GUIDE.md`)](docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Current Progress

- **C99 Source Units:** `300` clean files (`162,135` lines, `0` lint findings)
- **Functions & Symbols:** `5,301` semantic C99 functions / `5,601` named symbols
- **Recovered Types:** `2,622` structs / `16,799` named fields / `2,614` named globals

## Subsystem Map (`src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`src/game/actor/`](src/game/actor/) | 10 | Actor allocation, movement weights, hit effects, and entity spawning |
| [`src/game/audio/`](src/game/audio/) | 5 | Sound banks, N64 AL/audio DMA channels, voice streams, and music playback |
| [`src/game/boot/`](src/game/boot/) | 16 | Main loop, RDP/RSP/VI DMA setup, display buffers, and scene submission |
| [`src/game/camera/`](src/game/camera/) | 5 | Camera projection, target tracking, and viewport math |
| [`src/game/characters/`](src/game/characters/) | 22 | Characters subsystem routines and state |
| [`src/game/combat/`](src/game/combat/) | 5 | Action timelines, hit detection, and combat prompt flow |
| [`src/game/core/`](src/game/core/) | 18 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`src/game/enemy/`](src/game/enemy/) | 9 | Enemy subsystem routines and state |
| [`src/game/gfx/`](src/game/gfx/) | 32 | Gfx subsystem routines and state |
| [`src/game/input/`](src/game/input/) | 4 | Controller polling, pad remapping, and input state |
| [`src/game/player/`](src/game/player/) | 9 | Player state machine, actions, and movement physics |
| [`src/game/stages/`](src/game/stages/) | 101 | Stages subsystem routines and state |
| [`src/game/ui/`](src/game/ui/) | 21 | HUD elements, text rendering, and screen transitions |
| [`src/game/world/`](src/game/world/) | 43 | World state, sound bank/save tasks, pad polling, and channel management |

## Repository Structure

- `src/game/` — Clean-room semantic C99 source units organized by subsystem
- `include/` — Game, engine, and subsystem header files
- `config/` — Symbol tables (`symbol_addrs.txt`), function catalogs, and override manifests
- `docs/` — Explorer's Guide (`GUIDE.md`), architecture notes, hardware atlases, and progress badges
- `bridge/` — Auto-generated ABI glue connecting C99 units to a local recompiler (no manual editing needed)
- `pc-port/` — Native Windows C/C++ PC port source (`N64Recomp` + `RT64` + `SDL2` + `Golem Overlay`)

## PC Port & Golem Play

Native Windows x64 PC port in [`pc-port/`](pc-port/) built on `N64Recomp` + `RSPRecomp` + `N64ModernRuntime` + `RT64` overrides + `SDL2` + Golem Overlay (`F1` settings, twin-stick camera module, Controller/Rumble Combo Pak, quicksave/load, menu mouse UX). Compiled builds and mods for **Golem Play** will be published via this repository's GitHub Releases (paired with your own legally dumped NTSC-U `.z64`/`.v64` ROM).

## Legal & Clean-Room Notice

This is an unofficial clean-room project and is not affiliated with or endorsed by the original publisher or rights holders.

This repository contains **no copyrighted game assets, retail binaries, raw disassembly, static recompilation output, or console SDK files**.

To verify or build locally, supply your own legally dumped copy of **Castlevania - Legacy of Darkness (U) [!]** (`castlevania_legacy_of_darkness.z64`):

- **Size:** `16,777,216` bytes
- **SHA-1:** `879ead98f197fd05edda867655da5b1ce25aa5b8`
- **SHA-256:** `89e15df6042defddc48c61f7408f99d06fffdb845e2422cf8b5ba8e73d4d70fb`
