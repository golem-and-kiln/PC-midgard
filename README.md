<div align="center">
  <h1>Midgard (PC)</h1>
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

- 36 files totaling 25,269 lines of code
- 508 functions with 692 symbols named
- 213 structs, 3,122 fields, 191 globals

| Folder | Files | Purpose |
|---|---:|---|
| [`Kiln Decomp/src/game/actors/`](Kiln%20Decomp/src/game/actors/) | 5 | Actor allocation, movement weights, hit effects, and entity spawning |
| [`Kiln Decomp/src/game/app/`](Kiln%20Decomp/src/game/app/) | 2 | Application entry point, windowing, and platform loop |
| [`Kiln Decomp/src/game/audio/`](Kiln%20Decomp/src/game/audio/) | 2 | Sound banks, audio mixer channels, voice streams, and music playback |
| [`Kiln Decomp/src/game/combat/`](Kiln%20Decomp/src/game/combat/) | 3 | Action timelines, hit detection, and combat prompt flow |
| [`Kiln Decomp/src/game/core/`](Kiln%20Decomp/src/game/core/) | 3 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`Kiln Decomp/src/game/dungeon/`](Kiln%20Decomp/src/game/dungeon/) | 5 | Dungeon traversal, room state, and triggers |
| [`Kiln Decomp/src/game/gameplay/`](Kiln%20Decomp/src/game/gameplay/) | 3 | Core gameplay loop, rules, and progression state |
| [`Kiln Decomp/src/game/input/`](Kiln%20Decomp/src/game/input/) | 1 | Controller polling, pad remapping, and input state |
| [`Kiln Decomp/src/game/player/`](Kiln%20Decomp/src/game/player/) | 2 | Player state machine, actions, and movement physics |
| [`Kiln Decomp/src/game/render/`](Kiln%20Decomp/src/game/render/) | 4 | Scene rendering, particle emitters, lighting, and draw queues |
| [`Kiln Decomp/src/game/town/`](Kiln%20Decomp/src/game/town/) | 1 | Town subsystem routines and state |
| [`Kiln Decomp/src/game/ui/`](Kiln%20Decomp/src/game/ui/) | 3 | HUD elements, text rendering, and screen transitions |
| [`Kiln Decomp/src/game/vfs/`](Kiln%20Decomp/src/game/vfs/) | 1 | Vfs subsystem routines and state |
| [`Kiln Decomp/src/game/video/`](Kiln%20Decomp/src/game/video/) | 1 | Video subsystem routines and state |

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
