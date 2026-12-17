# Midgard (English v1.0) â€” Explorer's Guide

A plain-English map of the **Midgard (English v1.0)** semantic C99 codebase for researchers, modders, and contributors.

## Quick Stats

- **Source Units:** `36` C99 files (`25,269` lines, `0` readability lint findings)
- **Functions & Symbols:** `508` lifted functions / `692` named symbols
- **Recovered Types:** `213` structs, `3,122` named fields, `191` named globals

## Where to Find Things (`src/game/`)

| Subsystem | Files | What It Controls | Example Entry Points |
|---|---:|---|---|
| [`actors/`](../src/game/actors/) | 5 | Actors subsystem routines and state | `Actor_LoadVillageState`, `ActorAi_WriteAutomapQuadVerts`, `ActorAi_CalcAutomapAlpha` |
| [`app/`](../src/game/app/) | 2 | App subsystem routines and state | `Setup_WaitDialogProc`, `Setup_MainSheetProc`, `Setup_PopulateDisplayModes` |
| [`audio/`](../src/game/audio/) | 2 | Sound banks, SPU2 channels, voice streams, and music playback | `Audio_CdAudioWndProc`, `Audio_SendMciCommand`, `Audio_QueryCdTrackLengths` |
| [`combat/`](../src/game/combat/) | 3 | Action timelines, hit detection, and combat prompt flow | `Combat_InitEncounterState`, `Combat_GetPlayerMaxHp`, `Combat_ClearSlimeTransform` |
| [`core/`](../src/game/core/) | 3 | Core engine tasks, draw slots, overlays, and mesh submission | `GameUi_DrawShadedPanelRect`, `GameMenu_Push`, `GameMenu_UpdateAndDrawAll` |
| [`dungeon/`](../src/game/dungeon/) | 5 | Dungeon subsystem routines and state | `Dungeon_LoadFloorModels`, `DungeonLoad_FindRoomAtCell`, `Dungeon_FormatFloorDataPaths` |
| [`gameplay/`](../src/game/gameplay/) | 3 | Gameplay subsystem routines and state | `Equip_RenderInventoryMenu`, `Equip_HandleMainMenuEvent`, `Equip_BuildItemTraitText` |
| [`input/`](../src/game/input/) | 1 | Controller polling, pad remapping, and input state | `Input_LookupHresultText`, `Input_FormatLogLine`, `Input_PollKeyboard` |
| [`player/`](../src/game/player/) | 2 | Player state machine, actions, and movement physics | `Player_LoadAnmAssetCached`, `Player_ReleaseAnmAssetCached`, `Player_LoadSfxCached` |
| [`render/`](../src/game/render/) | 4 | Scene rendering, particle emitters, lighting, and draw queues | `D3drm_BppToDdbdFlag`, `D3drm_SetSceneBackgroundImageFile`, `D3drm_WalkFrameHierarchy` |
| [`town/`](../src/game/town/) | 1 | Town subsystem routines and state | `Town_LoadSceneAndNpcs`, `Town_LoadTextureCallback`, `Town_InitVillageScene` |
| [`ui/`](../src/game/ui/) | 3 | HUD elements, text rendering, and screen transitions | `Ui_DrawShadowedGdiText`, `Hud_ReleaseBackdropSurface`, `Hud_ReloadBackdropSurfaceNamed` |
| [`vfs/`](../src/game/vfs/) | 1 | Vfs subsystem routines and state | `Vfs_LoadPackedAsset`, `Vfs_ExtractPackedAsset`, `Vfs_WriteRawFile` |
| [`video/`](../src/game/video/) | 1 | Video subsystem routines and state | `Video_OpenAviStream`, `Video_DrawAviFrame`, `Video_CloseAviStream` |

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

