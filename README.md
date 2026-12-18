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

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`Kiln Decomp/docs/GUIDE.md`)](Kiln%20Decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- 300 files totaling 162,135 lines of code
- 5,301 functions with 5,601 symbols named
- 2,622 structs, 16,708 fields, 2,614 globals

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

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
