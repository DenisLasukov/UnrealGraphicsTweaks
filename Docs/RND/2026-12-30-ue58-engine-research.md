# UE 5.8.3 internals research for the UnrealGraphicsTweaks plugin

Date: 2026-12-30
Task: a plugin with diffuse lighting mode switching (Lambert / Oren-Nayar / Chan 2018)
and tonemapper (AgX etc.) switching.

## Environment

- Engine: `C:\Program Files\Epic Games\UE_5.8`, version `5.8.3-58210709+++UE5+Release-5.8`.
- Installed via the Epic Games Launcher; the install ships full C++ sources,
  `Engine/Intermediate`, `UnrealEditor-Win64-DebugGame.exe` binaries and the build toolchain
  (`Engine/Build/BatchFiles/Build.bat`, `Engine/Source/UnrealEditor.target.cs`).
  → Engine modifications are possible and engine modules can be rebuilt with UBT;
    a "pure" plugin without touching the engine does not cover the task (see conclusions).
- `E:\UE_5.8` — an empty stub folder (not an engine installation).

## Diffuse BRDF

### What the engine already has

`Engine/Shaders/Private/BRDF.ush`:

| Function | Line | Note |
|---|---|---|
| `Diffuse_Lambert` | 157 | `albedo / PI` |
| `Diffuse_Burley` | 163 | Disney (Burley 2012); used by Subsurface Profile |
| `Diffuse_OrenNayar` | 172 | Gotanda 2012 variant |
| `Diffuse_Gotanda` | 185 | Gotanda 2014 |
| `Diffuse_EON` | 213 | Portsmouth et al. 2025 |
| `Diffuse_GGX_Rough` | 238 | `ROUGH_DIFFUSE_BRDF_VERSION` switch: 3=EON, 2=Chan 2024, **else=Chan 2018** (lines 265–291) |

Note: the Chan 2018 implementation in the engine is Epic-modified: retro-reflectivity fade
for area lights (`RetroReflectivityWeight`), lobe clamped to 1.0.
Original: SIGGRAPH 2018 course slides + reference HLSL in `alandtse/open-shaders`.

### Call sites (where to plug the switch)

- `ShadingModels.ush:212` — `DefaultLitBxDF`: the main path of the **Default Lit** shading model.
  Lines 254–261: `#if MATERIAL_ROUGHDIFFUSE` → `Diffuse_GGX_Rough`, `#else` → `Diffuse_Lambert`.
  Also called from several other models (lines 718, 942, 1053, 1144).
- `ShadingModels.ush:592` — `SubsurfaceProfileBxDF`, lines 628–633: `GGX_Rough` / `Burley`.
- `Substrate/SubstrateEvaluation.ush:560-565` — Substrate path (`GGX_Rough` / `Lambert`).
- `ShadingModels.ush:297` — `SimpleShading` (Lumen).
- `DeferredLightingCommon.ush:381`, `ForwardLightingCommon.ush:409` — Lambert (indirect/environment).

### Existing switching mechanism (pattern to follow)

- Project setting: `RendererSettings.h:1350` — "Enable Rough Diffuse Material",
  CVar `r.Material.RoughDiffuse`, bit `bMaterialRoughDiffuse`.
- Plumbed into the shader as a define: `ShaderCompiler.cpp:4171` —
  `SET_SHADER_DEFINE(Input.Environment, MATERIAL_ROUGHDIFFUSE, ...)`.
- Chain: **setting/CVar → shader define → BRDF selection**. Compile-time, no runtime switching.

## Tonemapper

### What the engine already has (5.8)

- `ETonemappingMethod` — `Engine/Classes/Engine/Scene.h:74`: only `Filmic` and `StandardACES`.
- `FPostProcessSettings::TonemappingMethod` — choice in Post Process Volume (Film section) + project default.
- CVar `r.LUT.TonemappingMethod` — `PostProcessCombineLUTs.cpp:72`; `-1` = take from settings
  (`GetTonemappingMethod`, line 319; override >= 0 is substituted without range validation).
- Shader permutation: `FTonemappingMethod : SHADER_PERMUTATION_ENUM_CLASS("TONEMAPPING_METHOD", ETonemappingMethod)` — line 479.
- Curves: `PostProcessCombineLUTs.usf:296-338` — `#if TONEMAPPING_METHOD == TONEMAPPING_METHOD_ACES / _Filmic`,
  `#error Unknown TONEMAPPING_METHOD` for others.
- `PostProcessTonemap.usf` — only LUT lookup (`ColorLookupTable`); the curve itself is generated
  in the CombineLUTs pass.

### AgX

- **Not in the engine** (confirmed by code and by the existence of all community plugins —
  Easy Tonemapper, AgX HDR, Hideout Studio etc. — that exist precisely to add it).
- Path to add: extend `ETonemappingMethod` (Scene.h) + curve in `PostProcessCombineLUTs.usf`
  (or `TonemapCommon.ush`) + C++ LUT generation part.
- Nuance: integrate into the existing CombineLUTs pipeline so color grading (LUT) keeps working.
  Community solutions do it differently: some replace tonemapping entirely, some integrate
  into LUT generation.

## Chan 2018: original vs Epic implementation (comparison 2026-12-30)

Original reference (open-shaders, `package/Shaders/Common/BRDF.hlsli`, `Diffuse_Chan`):

```hlsl
// [ Chan 2018, "Material Advances in Call of Duty: WWII" ]
float3 Diffuse_Chan(float roughness, float NdotV, float NdotL, float VdotH, float NdotH)
{
	float a = roughness * roughness;
	float a2 = a * a;
	float g = saturate((1.0 / 18.0) * log2(2 * rcp(a2) - 1));

	float F0 = VdotH + pow(1 - VdotH, 5);
	float FdV = 1 - 0.75 * pow(1 - NdotV, 5);
	float FdL = 1 - 0.75 * pow(1 - NdotL, 5);

	float Fd = lerp(F0, FdV * FdL, saturate(2.2 * g - 0.5));

	float Fb = ((34.5 * g - 59) * g + 24.5) * VdotH * exp2(-max(73.2 * g - 21.2, 8.9) * sqrt(NdotH));

	return (1 / Math::PI) * (Fd + Fb);
}
```

The base formula in the Epic version (`BRDF.ush::Diffuse_GGX_Rough`, else branch) is **identical** —
same coefficients (34.5/-59/24.5, 73.2/-21.2/8.9, 2.2/-0.5, 0.75, 1/18). Epic added:

1. `Fb *= RetroReflectivityWeight` — retro-reflection fade for area lights (artifact protection).
2. `Lobe = min(1.0, Lobe)` — lobe clamp: bright edges with normal maps, correct furnace test.
3. Fast-math variants (`rcpFast`, `sqrtFast`, `Pow4`/`Pow5`).
4. Multiplication by `DiffuseColor` inside the function (open-shaders brings albedo separately).

Decision (discussion 2026-12-30): ship both implementations as separate modes.

Bonus: Oren-Nayar also has two variants:
- Classic ON (Oren-Nayar 1994): in open-shaders (`a = roughness²·0.25`, gamma and C via sin/cos of angles).
- Gotanda 2012 variant: already in UE (`BRDF.ush::Diffuse_OrenNayar`, simplified C1/C2).

## Links

- Chan 2018: "Material Advances in Call of Duty: WWII" (D. Chan), SIGGRAPH 2018 —
  https://advances.realtimerendering.com/s2018/MaterialAdvancesInWWII.pdf
- Reference HLSL (open COD shaders): https://github.com/alandtse/open-shaders
  (`package/Shaders/Common/BRDF.hlsli`, function `Diffuse_Chan`)
- AgX integration into UE5 (gists, for reference):
  https://gist.github.com/kulkalkul/76ecfb14f1258eb3d3bce83a39c13802
  https://gist.github.com/nxrighthere/eb208dae8b66dbe452af223f276e46cc
- Oren-Nayar: M. Oren, S. Nayar, "Generalization of the Lambertian Model and Implications for
  Machine Vision" (1994). The engine already has the Gotanda 2012 variant.
- Not verified (lead from search): an "Engine Shaders Override" tool — tonemapper/diffuse/specular
  BRDF editing without a source build; worth checking whether it exists and how reliable it is.

## Conclusions for the architecture

1. All three needed BRDFs (Lambert, Oren-Nayar, Chan 2018) are **already** in the engine →
   the task is not "write from scratch" but build a switch (plus a decision: Epic's Chan
   implementation or the original — we ship both).
2. The tonemapper selection mechanism in 5.8 already exists (enum + PPV setting + CVar +
   permutation) → AgX is added by extending this mechanism, not by replacing the pipeline.
3. **A pure plugin does not cover the task**: a plugin cannot override engine shaders nor
   extend engine enums/permutations. Needed: engine modifications (the Launcher install ships
   sources and the build toolchain) + a plugin as the shell for settings/UI.
4. Ready pattern for diffuse: `r.Material.RoughDiffuse` → define → BRDF (generalize to N modes).
   Ready pattern for tonemapper: `ETonemappingMethod` + `r.LUT.TonemappingMethod` (extend the enum).