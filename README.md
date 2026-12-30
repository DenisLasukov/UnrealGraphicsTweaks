# Unreal Graphics Tweaks

**Switchable diffuse BRDF models and an AgX tonemapper for Unreal Engine 5.8 —
without rebuilding the engine.**

Works with the regular **launcher/installed** UE 5.8 (no source build, no
custom engine binaries). An editor plugin lets you pick the lighting/tonemapping
mode in Project Settings; the plugin writes the selection into engine *shader
files*, and a small shader recompile + editor restart applies it.

> **Status:** experimental, single-engine-version (5.8.x, tested on 5.8.4),
> Windows only. Read [Known limitations & sharp edges](#known-limitations--sharp-edges)
> before using this on anything you care about.

---

## What you get

### 1. Diffuse BRDF modes (9)

The diffuse model used by **Default Lit** materials for **direct lighting**
(per-light response; see the Lumen/GI note below):

| Mode | Name | What it is |
|-----:|------|------------|
| 0 | `EngineDefault` | Untouched engine behaviour (Epic's default for 5.8) |
| 1 | `Lambert` | Classic Lambert (engine function) |
| 2 | `Burley` | Disney/Burley diffuse (engine function) |
| 3 | `OrenNayar` | Oren-Nayar 1994, classic formulation |
| 4 | `OrenNayarGotanda2012` | The engine's built-in Oren-Nayar variant |
| 5 | `Gotanda2014` | The engine's built-in Gotanda diffuse |
| 6 | `EON2025` | The engine's built-in Energy-Out/NDF diffuse |
| 7 | `Chan2018` | Chan 2018 (COD: WWII), original formulation |
| 8 | `Chan2018Practical` | Epic's adapted Chan 2018 (retro-reflection fade + lobe clamp) |

### 2. AgX tonemapper (7 presets)

AgX replaces the engine's tonemap/grading-LUT lookup when enabled:

`Default` · `Golden` · `Punchy` · `Teal&Orange` · `Vintage` · `HighContrast` ·
`User` (your own ASC CDL slope/offset/power/saturation fields)

AgX is **not** part of Unreal Engine — it is integrated here from a
MIT-licensed community implementation. See [NOTICES.md](NOTICES.md).

### 3. Three synchronized ways to change settings

- **Project Settings → Plugins → Unreal Graphics Tweaks** (the usual way)
- **Console commands:** `UGT.SetDiffuseMode`, `UGT.SetAgXEnabled`, `UGT.SetAgXPreset`
- **Raw CVars:** `r.GraphicsTweaks.DiffuseMode` etc.

All three paths stay in sync and none of them breaks the others (the settings
object is the source of truth; CVars are a mirror + console entry point).
Every change shows an editor toast (bottom-right) with a **Recompile Shaders**
button.

---

## How it works (the 30-second version)

A launcher engine cannot recompile C++, and a plugin cannot override engine
shaders. So the project is split in two halves:

1. **Shader-only engine patch** (`EnginePatches/5.8/`): adds clearly-marked
   config blocks (`#define UGT_DIFFUSE_MODE ...`, `#define UGT_AgXEnabled ...`,
   etc.) plus dispatcher code to three engine shader files
   (`BRDF.ush`, `ShadingModels.ush`, `PostProcessTonemap.usf`). Mode `0` /
   `AgX off` keeps the untouched engine behaviour.
2. **Editor plugin** (`Plugins/UnrealGraphicsTweaks/`): the settings UI,
   console commands, CVars — and an **auto-writer** that rewrites the config
   defines in the engine shader files whenever you change a setting.

```
Project Settings / UGT.* commands / r.GraphicsTweaks.* CVars
        │  (settings object = source of truth)
        ▼
UnrealGraphicsTweaks plugin ──writes #defines──▶ Engine\Shaders\Private\*.ush|usf
        │                                              │
        │                                      RecompileShaders Changed
        ▼                                              ▼
   toast + [Recompile Shaders] button            editor restart → new look
```

Zero runtime cost in shipping: the mode is a **compile-time** define baked into
the shader; the plugin does nothing at runtime in a packaged game.

---

## Requirements

- **Windows** + **Unreal Engine 5.8 via the Epic Games Launcher**
  (manifest pins `5.8.4` / CL `58902052`; other 5.8.x may work but the
  SHA-256 checks are version-exact — see [KNOWN_ISSUES](Docs/KNOWN_ISSUES.md)).
- **Write access to the engine folder** (run the scripts elevated if the engine
  lives in `C:\Program Files`).
- **git** (the scripts use `git apply`).
- Visual Studio toolchain (only for building the plugin / test project).

---

## Installation

### Step 1 — Apply the engine patch

From the repository root, in **an elevated PowerShell** (if the engine is in
Program Files):

```powershell
# Inspect what will happen / current state
.\Scripts\Verify-EnginePatch.ps1

# Apply (pristine files are backed up to EnginePatches\5.8\.backup first)
.\Scripts\Apply-EnginePatch.ps1

# Should end with: State: consistent
.\Scripts\Verify-EnginePatch.ps1
```

Use `-EnginePath "D:\UE\UE_5.8"` if your engine is not in the default location.

### Step 2 — Get the plugin into a project

**Option A — bundled test project (recommended first run):**

The test project finds the plugin through a junction (gitignored, create once
after cloning):

```powershell
New-Item -ItemType Junction -Path "TestProject\Plugins" -Target "<repo>\Plugins"
```

Then build & launch:

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" TestProjectEditor Win64 Development -Project="<repo>\TestProject\TestProject.uproject" -WaitMutex
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "<repo>\TestProject\TestProject.uproject"
```

**Option B — your own C++ project:** copy `Plugins\UnrealGraphicsTweaks` into
`<YourProject>\Plugins\` and open the project (the editor will compile the
plugin module; it needs the VS toolchain).

### Step 3 — Change a setting

1. **Project Settings → Plugins → Unreal Graphics Tweaks**.
2. Pick a Diffuse Mode / enable AgX / pick a preset → the settings are written
   into the engine shaders immediately; a toast appears bottom-right.
3. Click **Recompile Shaders** on the toast (or run `RecompileShaders Changed`
   in the console), then **restart the editor** — defines are compiled in, so a
   restart is always required for the change to show.

### Reverting the engine

```powershell
.\Scripts\Restore-EnginePatch.ps1
```

Restores the pristine shader files from `.backup`. **Warning:** this discards
*any* edits made to those files while patched (including experimental defines).

---

## Console reference

| Command | Effect |
|---------|--------|
| `UGT.Dump` | Print current state (settings values) |
| `UGT.Apply` | Force-write current settings into the engine shaders |
| `UGT.SetDiffuseMode <0-8>` | Set diffuse mode + write + toast |
| `UGT.SetAgXEnabled <0\|1>` | Toggle AgX + write + toast |
| `UGT.SetAgXPreset <0-6>` | Set AgX preset + write + toast |
| `r.GraphicsTweaks.DiffuseMode <0-8>` | Raw CVar — synced back into settings automatically |
| `r.GraphicsTweaks.AgXEnabled <0\|1>` | Raw CVar — same |
| `r.GraphicsTweaks.AgXPreset <0-6>` | Raw CVar — same |
| `RecompileShaders Changed` | Recompile shaders whose source changed |

---

## Important notes

- **AgX trade-offs (inherent to the shader-only approach):**
  - While AgX is enabled, **PPV color grading is bypassed** (the tonemap lookup
    is replaced). Set `UGT_AgXEnabled`/AgX back to off to restore grading.
  - AgX expects **Working Color Space = sRGB / Rec709**
    (Project Settings → Renderer). The plugin warns in the log otherwise, but
    does not enforce it.
  - Exposure: PPV exposure compensation still works; the AgX log2 range was
    adjusted for UE's zero-exposure-compensation pipeline.
- **Diffuse modes affect direct lighting only.** Lumen GI / SSGI / sky light /
  reflections model diffuse surfaces as Lambertian × BaseColor and never touch
  the BRDF dispatcher — verified against the 5.8 source. Details:
  [Docs/RND/2026-12-30-lumen-gi-and-diffuse-brdf.md](Docs/RND/2026-12-30-lumen-gi-and-diffuse-brdf.md).
  Vanilla UE behaves the same way (its `r.Material.RoughDiffuse` is
  direct-only too), but expect direct/indirect response to look inconsistent
  at grazing angles with e.g. Oren-Nayar selected.
- **The patch modifies your engine installation globally** — every project on
  that install shares the patched shaders.
- **A plugin build change needs an editor restart** (the DLL is loaded at
  startup).

---

## Known limitations & sharp edges

Short version — the full, honest register lives in
[`Docs/KNOWN_ISSUES.md`](Docs/KNOWN_ISSUES.md):

- Version-pinned to 5.8.4 shader files via SHA-256; **any engine hotfix breaks
  the patch** until it is re-exported.
- Requires write access to the engine folder; on some systems writes can be
  silently shadowed by UAC VirtualStore (run elevated).
- Every change needs a shader recompile + editor restart; the first recompile
  after applying the patch can be slow.
- The plugin writes engine files on every settings change — no dry-run mode.
- **Legal gray area:** the `.patch` contains modified excerpts of Epic's
  proprietary shader code; public redistribution may conflict with the Epic
  EULA. Not affiliated with Epic Games.
- No automated tests; only Windows + editor + SM5 paths exercised.

---

## Credits

- **AgX tonemapping for UE5** — MIT-licensed community implementation by
  Benjamin Wrensch (Missing Deadlines) / nxrighthere's gist, values derived
  from Troy Sobotka's AgX (https://github.com/sobotka/AgX).
  Full notice: [NOTICES.md](NOTICES.md).
- **Diffuse BRDFs** — published papers (Oren-Nayar 1994, Chan 2018 SIGGRAPH
  Advances) + functions already present in Unreal Engine's shaders.
  Details: [NOTICES.md](NOTICES.md).

## License

MIT — see [LICENSE](LICENSE) (© 2026 Denis Lasukov). The MIT grant covers this
repository's original contributions (plugin, scripts, docs); third-party
components retain their own terms as described in [NOTICES.md](NOTICES.md) —
the AgX integration is MIT (© Missing Deadlines / Benjamin Wrensch), and Epic
Games' engine shader code remains Epic's proprietary code.

## Repository layout

```
UnrealGraphicsTweaks/
├── Docs/                  # RFCs, ADRs, research notes, skills, known issues
├── EnginePatches/
│   └── 5.8/               # shader-only engine patch + manifest (SHA-256)
├── Plugins/
│   └── UnrealGraphicsTweaks/   # settings UI, CVars, commands, auto-writer
├── Scripts/               # Apply / Verify / Restore / Export engine patch
├── TestProject/           # bundled test project (junction to ../Plugins)
├── LICENSE                # MIT (original code of this repository)
├── NOTICES.md             # third-party licenses & attribution
└── README.md
```

Further reading: [Docs/README.md](Docs/README.md) (RFC / ADR / research /
skills), [Docs/ADR/0001-engine-patch-strategy.md](Docs/ADR/0001-engine-patch-strategy.md)
(why a shader-only patch), [Docs/RFC/0001-plugin-design.md](Docs/RFC/0001-plugin-design.md).