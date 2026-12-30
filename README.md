<div align="center">

# Unreal Graphics Tweaks

**Switchable diffuse BRDFs & AgX tonemapping for Unreal Engine 5.8 — no engine rebuild required.**

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8.x-2E2E2E?logo=unrealengine&logoColor=white)](#requirements)
[![Windows](https://img.shields.io/badge/Windows-only-0078D6?logo=windows&logoColor=white)](#requirements)
[![Status](https://img.shields.io/badge/status-experimental-orange)](#known-issues--limitations)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)

Works with the regular **launcher/installed** UE 5.8: no source build, no custom
engine binaries. Change a dropdown in Project Settings → the plugin writes the
selection into engine *shader files* → recompile + restart → new look.

</div>

> [!CAUTION]
> **Experimental software — nothing is guaranteed to work.**
> This project patches your Unreal Engine installation in place (engine shader
> files) and can break shader compilation, the editor, or any project that
> uses the patched engine. Large parts are untested — see
> [Known issues & limitations](#known-issues--limitations) for the full,
> honest register. Use at your own risk: keep backups of everything you care
> about. The engine patch also contains modified excerpts of Epic Games'
> proprietary shader code, which is a legal gray area for public
> redistribution — see [NOTICES.md](NOTICES.md).

---

## Table of contents

- [What you get](#what-you-get)
- [How it works](#how-it-works)
- [Quick start](#quick-start)
- [Requirements](#requirements)
- [Installation](#installation)
- [Usage](#usage)
- [Important notes](#important-notes)
- [Known issues & limitations](#known-issues--limitations)
- [FAQ](#faq)
- [Reverting the engine](#reverting-the-engine)
- [Credits](#credits)
- [License](#license)
- [Repository layout](#repository-layout)

---

## What you get

### 1. Diffuse BRDF modes (9)

The diffuse model used by **Default Lit** materials for **direct lighting**
(per-light response — see the Lumen/GI note in [Important notes](#important-notes)):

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
`User` (your own ASC CDL slope / offset / power / saturation fields)

AgX is **not** part of Unreal Engine — it is integrated here from an
MIT-licensed community implementation. Full attribution: [NOTICES.md](NOTICES.md).

### 3. Three synchronized ways to change settings

- **Project Settings → Plugins → Unreal Graphics Tweaks** (the usual way)
- **Console commands:** `UGT.SetDiffuseMode`, `UGT.SetAgXEnabled`, `UGT.SetAgXPreset`
- **Raw CVars:** `r.GraphicsTweaks.DiffuseMode` etc.

All three paths stay in sync and none of them breaks the others (the settings
object is the source of truth; the CVars are a mirror + console entry point).
Every change shows an editor toast (bottom-right) with a **Recompile Shaders**
button.

---

## How it works

A launcher engine cannot recompile C++, and a plugin cannot override engine
shaders. So the project is split in two halves:

1. **Shader-only engine patch** (`EnginePatches/5.8/`) — adds clearly-marked
   config blocks (`#define UGT_DIFFUSE_MODE ...`, `#define UGT_AgXEnabled ...`,
   …) plus dispatcher code to three engine shader files (`BRDF.ush`,
   `ShadingModels.ush`, `PostProcessTonemap.usf`). Mode `0` / AgX off keeps the
   untouched engine behaviour.
2. **Editor plugin** (`Plugins/UnrealGraphicsTweaks/`) — the settings UI,
   console commands, CVars — and an **auto-writer** that rewrites the config
   defines in the engine shader files whenever you change a setting.

```
Project Settings  /  UGT.* commands  /  r.GraphicsTweaks.* CVars
        │   (settings object = single source of truth)
        ▼
UnrealGraphicsTweaks plugin ──writes #defines──▶ Engine\Shaders\Private\*.ush|usf
        │                                             │
        │                                      RecompileShaders Changed
        ▼                                             ▼
   toast + [Recompile Shaders] button            editor restart → new look
```

**Zero runtime cost in shipping:** the mode is a *compile-time* define baked
into the shader. In a packaged game the plugin does nothing at all.

---

## Quick start

```powershell
# 1. Apply the engine patch (elevated PowerShell if the engine is in Program Files)
.\Scripts\Apply-EnginePatch.ps1
.\Scripts\Verify-EnginePatch.ps1        # must end with: State: consistent

# 2. Make the test project find the plugin (once, after cloning)
New-Item -ItemType Junction -Path "TestProject\Plugins" -Target "<repo>\Plugins"

# 3. Build & launch the test project
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" TestProjectEditor Win64 Development -Project="<repo>\TestProject\TestProject.uproject" -WaitMutex
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "<repo>\TestProject\TestProject.uproject"
```

In the editor: **Project Settings → Plugins → Unreal Graphics Tweaks** → pick a
mode → click **Recompile Shaders** on the toast → **restart the editor**.
The bundled test project contains a `DiffuseTest` level with an `M_Diffuse`
material for quick side-by-side comparisons.

---

## Requirements

| | |
|---|---|
| OS | Windows |
| Engine | Unreal Engine 5.8 via the Epic Games Launcher (manifest pins `5.8.4` / CL `58902052`; other 5.8.x may work, but the SHA-256 checks are version-exact) |
| Permissions | Write access to the engine folder (run scripts elevated if the engine lives in `C:\Program Files`) |
| Tools | git (scripts use `git apply`), PowerShell 5.1+ |
| Toolchain | Visual Studio (only for building the plugin / test project) |

---

## Installation

### Step 1 — Apply the engine patch

From the repository root, in **an elevated PowerShell** (if the engine is in
Program Files):

```powershell
.\Scripts\Verify-EnginePatch.ps1      # inspect current state first
.\Scripts\Apply-EnginePatch.ps1       # pristine files are backed up to EnginePatches\5.8\.backup
.\Scripts\Verify-EnginePatch.ps1      # should end with: State: consistent
```

Use `-EnginePath "D:\UE\UE_5.8"` if your engine is not in the default location.

### Step 2 — Get the plugin into a project

**Option A — bundled test project (recommended first run):** create the
junction once after cloning (it is gitignored):

```powershell
New-Item -ItemType Junction -Path "TestProject\Plugins" -Target "<repo>\Plugins"
```

**Option B — your own C++ project:** copy `Plugins\UnrealGraphicsTweaks` into
`<YourProject>\Plugins\` and open the project. The editor compiles the plugin
module on launch (requires the VS toolchain).

### Step 3 — Change a setting

1. **Project Settings → Plugins → Unreal Graphics Tweaks**.
2. Pick a Diffuse Mode / enable AgX / pick a preset — the choice is written
   into the engine shaders immediately and a toast appears bottom-right.
3. Click **Recompile Shaders** on the toast (or run `RecompileShaders Changed`
   in the console), then **restart the editor** — defines are compiled in, so
   a restart is always required for the change to show.

---

## Usage

### Console reference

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

### What happens on a change

```
you change a setting ──▶ plugin writes #defines into engine shader files
                      ──▶ toast: "settings updated (Diffuse: …, AgX: …)" + [Recompile Shaders]
                      ──▶ click the button (or restart the editor) — new look
```

If the plugin cannot write the engine files (permissions), you get a failure
toast + a manual recipe in the Output Log — the defines can always be set by
hand in `Engine\Shaders\Private\`.

---

## Important notes

- **AgX trade-offs** (inherent to the shader-only approach):
  - While AgX is enabled, **PPV color grading is bypassed** (the tonemap lookup
    is replaced). Turn AgX off to restore grading.
  - AgX expects **Working Color Space = sRGB / Rec709**
    (Project Settings → Renderer). The plugin warns in the log otherwise but
    does not enforce it.
  - PPV exposure compensation still works; the AgX log2 range was adjusted for
    UE's zero-exposure-compensation pipeline.
- **Diffuse modes affect direct lighting only.** Lumen GI / SSGI / sky light /
  reflections model diffuse surfaces as Lambertian × BaseColor and never touch
  the BRDF dispatcher — verified against the 5.8 source. Details with
  file/line references:
  [Docs/RND/2026-12-30-lumen-gi-and-diffuse-brdf.md](Docs/RND/2026-12-30-lumen-gi-and-diffuse-brdf.md).
  Vanilla UE behaves the same way (its `r.Material.RoughDiffuse` is
  direct-only too), but expect direct/indirect response to look inconsistent
  at grazing angles with e.g. Oren-Nayar selected.
- **The patch modifies your engine installation globally** — every project on
  that install shares the patched shaders and whatever defines were written
  last.
- **A plugin build change needs an editor restart** (the DLL is loaded at
  startup).

---

## Known issues & limitations

The honest, complete register (with a breakage/remedy table) lives in
[`Docs/KNOWN_ISSUES.md`](Docs/KNOWN_ISSUES.md). Summary of everything that can
bite you:

### Rendering scope

- **Direct lighting only.** The BRDF dispatcher is hooked into `DefaultLitBxDF`
  (per-light deferred/forward lighting). All GI — Lumen, SSGI, sky light,
  radiosity, reflections — stays Lambertian × BaseColor by engine design.
  Mixing a fancy direct BRDF with Lambertian GI produces a visible
  direct/indirect mismatch at grazing angles and high roughness.
- **Only Default Lit is hooked.** Unlit, SingleLayerWater, Cloth, Hair,
  Strands, particles etc. keep their own diffuse models. (Subsurface /
  TwoSidedFoliage / PreintegratedSkin build on Default Lit and are affected
  through their base layer.)
- **Mode 7 (`Chan2018`, original)** has no retro-reflection fade and no lobe
  clamp — it can be brighter at edges than the engine's own variant (mode 8).
- **Testing coverage:** Windows + UE 5.8.4 launcher + editor (SM5/DX11 path)
  only. Vulkan / DX12 / SM6 / mobile / packaged-game runtime are untested.
  There are no automated tests.

### Engine patch mechanics

- **Version-pinned.** The manifest pins 5.8.4 / CL 58902052 with SHA-256
  hashes. Any engine hotfix that touches the three shader files breaks
  `Verify`/`Apply` until a new patch set is exported.
- **Engine-wide effect.** The patch is per engine *installation*, not per
  project; multiple projects share it (last writer of a define wins for
  everyone).
- **Write access required.** On some systems non-elevated writes are silently
  shadowed by the UAC VirtualStore (the plugin would report success while the
  engine still reads the originals). Run elevated, or keep the engine outside
  Program Files.
- **Restore is destructive.** `Restore-EnginePatch.ps1` discards *every* edit
  made to those files while patched, including manual defines tweaks.
- **Read-only attribute.** Epic marks engine sources read-only; Apply clears
  the attribute and never restores it. A patched engine is a working dev
  engine, not a pristine install.
- **Recompile + restart required.** The first recompile after applying the
  patch can be long (`ShadingModels.ush` is included nearly everywhere).
- **Invalid manual edits can fail shader compilation engine-wide.**
  Recovery: Restore → Apply.

### Plugin behavior

- **Auto-write on every settings change.** No dry-run/preview mode exists —
  changing a setting immediately rewrites engine shader files.
- **CVar priority quirks.** UE's console manager ignores weaker-priority
  writes; the plugin works around this (settings object = source of truth +
  change callbacks), but CVars set from `ini` / `-ExecCmds` at boot can race
  with the startup sync.
- **AgX specifics:** bypasses PPV grading while enabled; expects Rec709
  working color space (warn-only); very dark scenes can show banding /
  pixelated edges in the AgX toe (community-known for this curve family;
  clamping helps, not fully solved here).
- **Editor-only UX.** Toasts and the Recompile button are `WITH_EDITOR`;
  packaged builds bake the defines at cook time and the plugin never writes
  files at runtime (zero shipping cost, by design).
- **CDO assumption.** Console commands/callbacks write to the settings CDO —
  standard Project Settings usage edits the same object, but exotic setups
  with a non-CDO settings instance could diverge.

### Legal

- **Epic EULA gray area — read this.** The `.patch` file contains modified
  excerpts of Epic Games' **proprietary** engine shader code. Public
  redistribution may conflict with the Epic EULA for launcher-installed
  engines. Community precedents exist, but precedent is not a license. This
  project is **not affiliated with or endorsed by Epic Games**. If this is a
  concern for you: do not redistribute the patch — generate it locally from
  your own install with `Scripts\Export-Patch.ps1`.
- **AgX** derives from an MIT-licensed community implementation
  (© 2024 Missing Deadlines / Benjamin Wrensch), values sourced from Troy
  Sobotka's AgX — see [NOTICES.md](NOTICES.md).
- The repository's **original code is MIT** ([LICENSE](LICENSE)); the MIT
  grant covers original contributions only — Epic's shader code remains
  Epic's, the AgX part remains MIT per its own notice.

---

## FAQ

**I changed a setting but nothing happened.**
Defines are compile-time: you need `RecompileShaders Changed` (or the toast
button) **and an editor restart**. Check the Output Log (`LogUnrealGraphicsTweaks`)
for `Wrote ...` lines or a write-permission warning.

**Does it work in packaged / shipping builds?**
The selected mode is baked into the shaders at cook time, so yes — but the
engine must be patched on the machine that cooks. At runtime the plugin does
nothing (zero cost).

**I updated the engine. Now what?**
`Verify-EnginePatch.ps1` will report hash mismatches. `Restore-EnginePatch.ps1`
returns the engine to pristine; a new patch set for the updated version is
needed before re-applying.

**Why did my Post Process Volume grading stop working?**
That's the known AgX trade-off: while AgX is enabled it replaces the
grading-LUT lookup. Disable AgX to bring grading back.

**Will the BRDF switch improve my Lumen GI?**
No — GI is Lambertian × BaseColor everywhere in the engine and never evaluates
the diffuse BRDF. The switch changes direct lighting only. Details:
[Lumen GI research note](Docs/RND/2026-12-30-lumen-gi-and-diffuse-brdf.md).

**Is this an official Epic tool?**
No. It's a community experiment that modifies a local engine installation.
Use on projects you care about at your own risk (and keep backups).

---

## Reverting the engine

```powershell
.\Scripts\Restore-EnginePatch.ps1
```

Restores the pristine shader files from `.backup`. **Warning:** this discards
*any* edits made to those files while patched (including experimental defines).

---

## Credits

- **AgX tonemapping for UE5** — MIT-licensed community implementation by
  Benjamin Wrensch (Missing Deadlines), published as nxrighthere's gist;
  color values derived from **Troy Sobotka's** AgX
  (<https://github.com/sobotka/AgX>). Full notice: [NOTICES.md](NOTICES.md).
- **Diffuse BRDFs** — published papers (Oren-Nayar 1994; Chan 2018, SIGGRAPH
  *Material Advances in Call of Duty: WWII*) + functions already present in
  Unreal Engine's own shaders. Details: [NOTICES.md](NOTICES.md).

## License

MIT — see [LICENSE](LICENSE) (© 2026 Denis Lasukov). Third-party components
retain their own terms as described in [NOTICES.md](NOTICES.md).

---

## Repository layout

```
UnrealGraphicsTweaks/
├── Docs/                          # RFCs, ADRs, research notes, skills, KNOWN_ISSUES
├── EnginePatches/
│   ├── 5.8/                       # the shipped shader-only patch + manifest (SHA-256)
│   └── 5.8-full-cpp-future/       # archived C++ variant (needs a source engine build)
├── Plugins/
│   └── UnrealGraphicsTweaks/      # settings UI, CVars, commands, shader auto-writer
├── Scripts/                       # Apply / Verify / Restore / Export engine patch
├── TestProject/                   # bundled test project (DiffuseTest level inside)
├── LICENSE                        # MIT (original code of this repository)
├── NOTICES.md                     # third-party licenses & attribution
└── README.md                      # you are here
```

Further reading: [Docs/README.md](Docs/README.md) ·
[Docs/ADR/0001-engine-patch-strategy.md](Docs/ADR/0001-engine-patch-strategy.md)
(why a shader-only patch) ·
[Docs/RFC/0001-plugin-design.md](Docs/RFC/0001-plugin-design.md) ·
[Docs/KNOWN_ISSUES.md](Docs/KNOWN_ISSUES.md) (full risk register).