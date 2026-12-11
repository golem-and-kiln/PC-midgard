# Midgard Setup + Sheesh Mod Patcher

Standalone, BYO-ISO step-by-step Windows setup wizard for **Midgard** (1998, Baroque), written in C# (.NET Framework 4.x) and licensed under **GNU GPL v3.0** (`LICENSE`).

## Zero-Asset Distribution

This repository and its compiled release contain **zero** copyrighted Baroque game files and **zero** bundled fan-translation patch files.

## Wizard Flow (Beginner-Friendly, Step-by-Step)

1. **Build Folder & Source** — User picks a **Build Folder** (defaults to the folder containing `MidgardPatcher.exe`) and points to any Midgard source (`.iso`, `.zip`, `.rar`, `.7z`, or unpacked folder). Built-in extractors unpack core assets, `DIRECTX\D3DRM.DLL`, and `MUSIC\BGM01–18.WAV` directly into the Build Folder automatically with live progress and advance to Step 2.
2. **Official v1.2 Update (Optional)** — Point to a local v1.2 patch (folder, `.zip`, `.rar`, or `.7z`) to apply v1.2 assets, or click **Skip** (since the English patch on Step 3 also upgrades JP v1.0 `Midgard.exe` directly).
3. **English Translation** — Centered **Download & Apply Now** button streams `Midgard_Eng_V1.1.zip` directly from [Eight-Mansions/MidgardBaroque](https://github.com/Eight-Mansions/MidgardBaroque), auto-selects `Midgard_JP1.0.exe.xdelta` or `Midgard_JP1.2.exe.xdelta`, verifies SHA-256 via our pure C# RFC 3284 VCDIFF decoder, and auto-advances (also supports local `.zip`/`.rar`/`.7z`/`.xdelta` or **Skip**).
4. **Compatibility Fixes & Mod** — Applies the 30-byte local-music path fix at `0x4574A` (no mounted ISO required), installs dgVoodoo2 (`DDraw.dll`, `D3DImm.dll`, `dgVoodoo.conf` configured for D3D11 + borderless fake fullscreen + GDI hooking + selectable 4:3 3D resolution such as `max_4_3`, `1280x960`, `1920x1440`, or `unforced`), clears conflicting XP compatibility shims by default, and calls the reserved `PatchPipeline.ApplyCustomMod()` hook. *(Note: `Opening.avi` uses the removed 1996 Indeo 4.1 `IV41` codec, so if the game opens on a black intro screen, press `Z`, `Enter`, or `Esc` to skip to the title menu.)*
5. **Complete** — Shows Build Folder summary, full log, **Open Build Folder**, and **Launch Game**.

## Credits

- **English Fan Translation:** [Eight-Mansions/MidgardBaroque](https://github.com/Eight-Mansions/MidgardBaroque) — Yuvi (`@YuviApp`), SnowyAria (`@SnowyAria`), and the Eight Mansions team.
- **DirectDraw/Direct3D Wrapper:** [dgVoodoo2](http://dege.freeweb.hu/dgVoodoo2/) by Dege (redistributed unmodified per Dege's game/mod redistribution rights).

## Building

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

Outputs `dist\MidgardPatcher.exe` + `dist\dgvoodoo\`.

## CLI Mode

```text
MidgardPatcher.exe --cli --iso <path> [--build <dir>] [--existing <dir>] [--v12-dir <path>] [--en-github | --en-file <path> | --skip-en] [--skip-local-music] [--skip-dgvoodoo] [--resolution <max_4_3|1280x960|1920x1440|unforced>] [--set-xp-compat]
```

(`--out <dir>` is also accepted as an alias for `--build <dir>`; omitting both defaults to the `.exe`'s folder.)
