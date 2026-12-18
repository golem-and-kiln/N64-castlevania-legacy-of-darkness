<div align="center">
  <h1>Castlevania: Legacy of Darkness (N64)</h1>
  <h3>Kiln Decomp &amp; Golem PC Port</h3>
  <p>
    <img src=".github/badges/badge-decomp.svg" alt="Decomp Status" />
    <img src=".github/badges/badge-pc-port.svg" alt="PC Port Status" />
    <br />
    <img src=".github/badges/badge-playable.svg" alt="Playable" />
    <img src=".github/badges/badge-finished.svg" alt="Finished" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><img src="https://raw.githubusercontent.com/Golem-and-Kiln/golem/main/src/Assets/golem-logo.png" alt="Golem Logo" width="80" /></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it via Golem NOW!</b></a></p>
</div>

> [!IMPORTANT]
> **Not a Vanilla Recomp:** This is a **heavily modded PC port** built to the personal standards of [SheeshFr](https://github.com/sheeshfr), the author of all these projects. **Do not come looking for a vanilla experience.** If this game doesn't have a vanilla recomp yet and you want one, I am not going to make a vanilla PC port for you — use **[Kiln](https://github.com/Golem-and-Kiln/kiln)** to make it yourself.

---

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`kiln_decomp/docs/GUIDE.md`)](kiln_decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- 300 files totaling 162,135 lines of code
- 5,301 functions with 5,601 symbols named
- 2,622 structs, 16,708 fields, 2,614 globals

| Folder | Files | Purpose |
|---|---:|---|
| [`kiln_decomp/src/game/actor/`](kiln_decomp/src/game/actor/) | 10 | Actor allocation, movement weights, hit effects, and entity spawning |
| [`kiln_decomp/src/game/audio/`](kiln_decomp/src/game/audio/) | 5 | Sound banks, audio mixer channels, voice streams, and music playback |
| [`kiln_decomp/src/game/boot/`](kiln_decomp/src/game/boot/) | 16 | Main loop, display setup, DMA, and scene submission |
| [`kiln_decomp/src/game/camera/`](kiln_decomp/src/game/camera/) | 5 | Camera projection, target tracking, and viewport math |
| [`kiln_decomp/src/game/characters/`](kiln_decomp/src/game/characters/) | 22 | Characters subsystem routines and state |
| [`kiln_decomp/src/game/combat/`](kiln_decomp/src/game/combat/) | 5 | Action timelines, hit detection, and combat prompt flow |
| [`kiln_decomp/src/game/core/`](kiln_decomp/src/game/core/) | 18 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`kiln_decomp/src/game/enemy/`](kiln_decomp/src/game/enemy/) | 9 | Enemy subsystem routines and state |
| [`kiln_decomp/src/game/gfx/`](kiln_decomp/src/game/gfx/) | 32 | Gfx subsystem routines and state |
| [`kiln_decomp/src/game/input/`](kiln_decomp/src/game/input/) | 4 | Controller polling, pad remapping, and input state |
| [`kiln_decomp/src/game/player/`](kiln_decomp/src/game/player/) | 9 | Player state machine, actions, and movement physics |
| [`kiln_decomp/src/game/stages/`](kiln_decomp/src/game/stages/) | 101 | Stages subsystem routines and state |
| [`kiln_decomp/src/game/ui/`](kiln_decomp/src/game/ui/) | 21 | HUD elements, text rendering, and screen transitions |
| [`kiln_decomp/src/game/world/`](kiln_decomp/src/game/world/) | 43 | World state, sound bank/save tasks, and channel management |

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
