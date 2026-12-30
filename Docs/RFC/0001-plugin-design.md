# RFC 0001: UnrealGraphicsTweaks plugin design

- Status: Accepted (decisions confirmed in discussion, 2026-12-30)
- Date: 2026-12-30

## Motivation

UE 5.8 hardcodes the diffuse BRDF for the Default Lit shading model and offers only two
built-in tonemapping methods (Filmic, Standard ACES). Artists and technical artists need to
compare and switch physically based diffuse models (Lambert, Oren-Nayar, Chan 2018, ...) and
modern tonemappers (AgX) without maintaining custom engine builds per experiment.

## Goals

- Switchable diffuse BRDF modes, starting with the Default Lit shading model (phase 1),
  then Subsurface Profile / Substrate (phase 2) and Lumen / indirect lighting (phase 3).
- Tonemapper selection: built-in Filmic + Standard ACES plus AgX (phase 1); more curves later.
- All plugin settings in one standard place (a Project Settings category) + mirroring CVars
  + console commands.
- Runtime switching in development builds; zero runtime cost in shipping builds.
- Engine modifications delivered as versioned patch files; no engine fork (see ADR 0001).

## Non-goals (for now)

- Engine versions other than the latest (5.8 first).
- Per-material BRDF override (project/global setting first).
- Replacing the post-process pipeline: AgX integrates into the existing CombineLUTs flow.

## Background

See `Docs/rnd/2026-12-30-ue58-engine-research.md`. Key facts:

- All needed BRDF functions already exist in `Engine/Shaders/Private/BRDF.ush`
  (Lambert, Burley, OrenNayar/Gotanda2012, Gotanda2014, EON, Chan2018 inside `Diffuse_GGX_Rough`).
- Default Lit direct lighting goes through `DefaultLitBxDF` in `ShadingModels.ush`
  (Lambert by default; `Diffuse_GGX_Rough` when `r.Material.RoughDiffuse` is enabled).
- Tonemapping: `ETonemappingMethod { Filmic, StandardACES }` (`Scene.h`), setting in
  `FPostProcessSettings`, CVar `r.LUT.TonemappingMethod`, shader permutation + curves in
  `PostProcessCombineLUTs.usf`. AgX is not built in.

## Design

### Engine patches

Engine modifications are stored in this repository as versioned patch files and applied to
the Launcher engine install by scripts. Strategy details: ADR 0001.

Patch contents for 5.8:

- Shaders: `BRDF.ush` / `ShadingModels.ush` — add the original Chan 2018 and classic
  Oren-Nayar (from the open-shaders reference); add a mode dispatcher used by `DefaultLitBxDF`.
  `PostProcessCombineLUTs.usf` / `TonemapCommon.ush` — AgX curve.
- C++: extend `ETonemappingMethod` with AgX; plumb the diffuse mode (uniform + CVar) into
  lighting shaders; LUT generation for the new method.

### Diffuse modes (enum, phase 1)

| Mode | Source |
|---|---|
| `EngineDefault` | current behavior (Lambert; `Diffuse_GGX_Rough` when `r.Material.RoughDiffuse`) — the default value, existing projects are unaffected |
| `Lambert` | `BRDF.ush` |
| `Burley` | `BRDF.ush` (Disney 2012) |
| `OrenNayar` | classic Oren-Nayar 1994 — added from open-shaders |
| `OrenNayarGotanda2012` | `BRDF.ush` (Gotanda 2012 variant) |
| `Gotanda2014` | `BRDF.ush` (Gotanda 2014) |
| `EON2025` | `BRDF.ush` (Portsmouth et al. 2025) |
| `Chan2018` | original SIGGRAPH 2018 — added |
| `Chan2018Practical` | Epic adaptation in `BRDF.ush` |

Naming note: Gotanda 2014 is not an Oren-Nayar variant (it is a separate model from
"Designing Reflectance Models for New Consoles"), so it gets its own name rather than
`OrenNayarGotanda2014`.

### Tonemappers

Phase 1: `Filmic`, `StandardACES` (built-in; switchable through the existing CVar/setting
without patches) + `AgX` (patch: enum value + curve).
Roadmap: Hable/Uncharted2, Khronos PBR Neutral, Reinhard, Lottes, Uchimura — each costs one
enum value + one curve function.

### Runtime switching and shipping cost

- Development/Test builds: the mode is passed as a uniform parameter; BRDF selection branches
  on it (a few ALU ops per light x pixel). Switch instantly via setting/CVar.
- Shipping builds: the mode is fixed at shader compile time (define/permutation); exactly one
  BRDF path remains in the shader — zero runtime cost. `#if UE_BUILD_SHIPPING` selects the
  behavior; one code base, two behaviors.

### Settings UX

- One standard place: a `UDeveloperSettings` subclass → an "Unreal Graphics Tweaks" category
  in Project Settings (diffuse mode, tonemapper default, phase 2/3 options later).
- Mirroring CVars `r.GraphicsTweaks.*` + console commands for scripting/debugging.
- The tonemapper also remains available per-volume in Post Process Volume (Film → Method) —
  an engine-native override; the project setting is the default.

### Installation flow

1. Apply engine patches (script; engine version + file hash verification; backup and restore).
   The C++ part requires an engine module rebuild (UBT).
2. Copy `Plugins/UnrealGraphicsTweaks` into the project (or the engine), generate project files.
3. Configure in Project Settings.

Patches must be applied before the first build: the plugin references the extended enum and
plumbed parameters that do not exist in the pristine engine.

## Phasing

- Phase 1: Default Lit direct lighting + tonemapper (Filmic / StandardACES / AgX).
- Phase 2: Subsurface Profile + Substrate paths.
- Phase 3: Lumen (`SimpleShading`) + indirect lighting.

## Alternatives considered

- Pure plugin without engine patches: impossible — plugins cannot override engine shader files
  nor extend engine enums/permutations. Community "drop-in" tools copy files into the engine —
  the same patching, but uncontrolled.
- Engine fork: rejected for now (see ADR 0001).

## Unresolved questions

- Exact uniform buffer for the diffuse mode parameter (View family vs dedicated) — decided
  during implementation.
- Whether `Gotanda2014` / `EON2025` should be visible in the UI by default or hidden behind an
  advanced list.