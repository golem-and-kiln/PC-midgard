<div align="center">
  <h1>Midgard (PC)</h1>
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

**`midgard98`** splits the clean vanilla decompilation and the native PC port / mods into two unmistakable top-level folders for **Midgard** (PC):

| Folder | Purpose |
|---|---|
| **[`Kiln Decomp/`](Kiln%20Decomp/)** | Clean-room vanilla semantic C99 decompilation (`src/`, `include/`, `config/`, `docs/`, `bridge/`) &mdash; kept strictly separate from PC port changes and mods so researchers can inspect or appraise the vanilla decomp directly. |
| **[`Golem PC Port/`](Golem%20PC%20Port/)** | Native PC port source, HAL, patches, CMake build configuration, and siloed `mods/` built with **Kiln** for **Golem**. |

Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, and hardware documentation live under **`Kiln Decomp/`**, while the native PC port source and mods live under **`Golem PC Port/`**.

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`Kiln Decomp/docs/GUIDE.md`)](Kiln%20Decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- **C99 Source Units:** `36` clean files (`25,269` lines, `0` lint findings)
- **Functions & Symbols:** `508` semantic C99 functions / `692` named symbols
- **Recovered Types:** `213` structs / `3,122` named fields / `191` named globals

## Subsystem Map (`Kiln Decomp/src/game/`)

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

## Golem PC Port Contents (`Golem PC Port/`)

Clean-room C# **Midgard Setup + SheeshFr QoL Patcher** (src/, uild.ps1, dgvoodoo/dgVoodoo.conf) for **Midgard** (1998, Win32).

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
