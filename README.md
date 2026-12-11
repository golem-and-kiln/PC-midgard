<div align="center">
  <h1>Midgard (1998, PC) — Golem Project</h1>
  <p>
    <img src="docs/progress/badge-progress.svg" alt="Progress Status" />
    <img src="docs/progress/badge-named.svg" alt="Named Symbols" />
    <img src="docs/progress/badge-structs.svg" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
</div>

---

**`midgard98-golem`** is the Golem repository for **Midgard** — Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, and the **Midgard Setup + SheeshFr QoL Patcher** for **Midgard** (1998, Win32).

> **Start Here:** New to this codebase? Read the plain-English **[Explorer's Guide (`docs/GUIDE.md`)](docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Current Progress

- **C99 Source Units:** `36` clean files (`25,269` lines, `0` lint findings)
- **Functions & Symbols:** `508` semantic C99 functions / `692` named symbols
- **Recovered Types:** `213` structs / `3,122` named fields / `191` named globals

## Subsystem Map (`src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`src/game/actors/`](src/game/actors/) | 5 | Actors subsystem routines and state |
| [`src/game/app/`](src/game/app/) | 2 | App subsystem routines and state |
| [`src/game/audio/`](src/game/audio/) | 2 | Sound banks, DirectSound / PC audio mixer channels, voice streams, and music playback |
| [`src/game/combat/`](src/game/combat/) | 3 | Action timelines, hit detection, and combat prompt flow |
| [`src/game/core/`](src/game/core/) | 3 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`src/game/dungeon/`](src/game/dungeon/) | 5 | Dungeon subsystem routines and state |
| [`src/game/gameplay/`](src/game/gameplay/) | 3 | Gameplay subsystem routines and state |
| [`src/game/input/`](src/game/input/) | 1 | Controller polling, pad remapping, and input state |
| [`src/game/player/`](src/game/player/) | 2 | Player state machine, actions, and movement physics |
| [`src/game/render/`](src/game/render/) | 4 | Scene rendering, particle emitters, lighting, and draw queues |
| [`src/game/town/`](src/game/town/) | 1 | Town subsystem routines and state |
| [`src/game/ui/`](src/game/ui/) | 3 | HUD elements, text rendering, and screen transitions |
| [`src/game/vfs/`](src/game/vfs/) | 1 | Vfs subsystem routines and state |
| [`src/game/video/`](src/game/video/) | 1 | Video subsystem routines and state |

## Repository Structure

- `src/game/` — Clean-room semantic C99 source units organized by subsystem
- `include/` — Game, engine, and subsystem header files
- `config/` — Symbol tables (`symbol_addrs.txt`), function catalogs, and override manifests
- `docs/` — Explorer's Guide (`GUIDE.md`), architecture notes, hardware atlases, and progress badges
- `bridge/` — Auto-generated ABI glue connecting C99 units to a local recompiler (no manual editing needed)
- `qol-patch/` — Standalone C# BYO-ISO **Midgard Setup + SheeshFr QoL Patcher** (`src/`, `build.ps1`, `dgVoodoo.conf`)

## Midgard Setup + SheeshFr QoL Patcher (`qol-patch/`)

[`qol-patch/`](qol-patch/) houses the standalone, BYO-ISO C# setup & quality-of-life patcher for **Midgard** (1998, Baroque):
- Extracts retail CD/ISO assets, `D3DRM.DLL`, and `BGM01–18.WAV` directly into a clean game folder.
- Downloads/applies the [Eight-Mansions/MidgardBaroque](https://github.com/Eight-Mansions/MidgardBaroque) English fan-translation via a built-in pure C# RFC 3284 VCDIFF decoder.
- Applies the 30-byte local-music path fix at `0x4574A` (no mounted ISO needed) and ships the `dgVoodoo.conf` preset.
- See [`qol-patch/README.md`](qol-patch/README.md) for CLI/GUI usage and local build instructions.

## PC Port & Golem Play

This initial publication contains the clean-room semantic C99 decompilation (`src/`, `include/`, `config/`, `docs/`, `bridge/`) paired with the standalone BYO-ISO **SheeshFr QoL Patcher** source in [`qol-patch/`](qol-patch/).

## Legal & Clean-Room Notice

This is an unofficial clean-room project and is not affiliated with or endorsed by the original publisher or rights holders.

This repository contains **no copyrighted game assets, retail binaries/ISOs, fan-translation binary blobs, dgVoodoo DLLs, or raw disassembly**.

The QoL Patcher (`qol-patch/`) streams/applies patches strictly against your own legally owned copy of *Midgard* (1998). To compile `MidgardPatcher.exe` locally on Windows, run `powershell -ExecutionPolicy Bypass -File qol-patch/build.ps1` and supply your own local `DDraw.dll` / `D3DImm.dll` from [dgVoodoo2](http://dege.freeweb.hu/dgVoodoo2/) if desired.
