# Third-Party Notices

This repository builds on third-party code and published research. The notices
below cover every component that is not original work of this repository.

---

## 1. AgX tonemapper integration

**Where:** `EnginePatches/5.8/0001-shader-diffuse-and-agx.patch`
(`Engine/Shaders/Private/PostProcessTonemap.usf` block `UGT_Agx*` / `UGT_ApplyAgX`).

The AgX tonemapping HLSL used here is derived from a community reference
implementation of AgX for Unreal Engine 5:

- **Original gist:** https://gist.github.com/nxrighthere/eb208dae8b66dbe452af223f276e46cc (nxrighthere)
- **Fork (same code):** https://gist.github.com/kulkalkul/76ecfb14f1258eb3d3bce83a39c13802 (kulkalkul)

The reference implementation is MIT-licensed:

```text
MIT License

Copyright (c) 2024 Missing Deadlines (Benjamin Wrensch)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

The color matrices and curve values used by the reference implementation were
sourced from **Troy Sobotka's** initial AgX implementation / OCIO config:
https://github.com/sobotka/AgX

### Changes made by this repository

- Renamed all symbols with a `UGT_` prefix to avoid collisions.
- Replaced the single `AGX_LOOK` define with a 7-entry `AGX_PRESET` system:
  `Default`, `Golden` and `Punchy` keep the reference values; `Teal&Orange`,
  `Vintage`, `HighContrast` and `User` (custom ASC CDL from plugin settings)
  are new.
- Added epsilon clamps (`max(val, 1e-6)` before `log2`, `max(val, 0.0)` before
  `pow`) for numerical stability against slightly negative channel values.
- Made the whole path switchable at compile time (`UGT_AgXEnabled`), routed
  through a `UGT_TonemapColorLookup` helper at the two grading-LUT call sites
  so the engine default (Filmic/ACES + PPV grading LUT) is restored when off.
- The plugin (`UnrealGraphicsTweaks`) writes the config defines automatically.

---

## 2. Diffuse BRDF models

**Where:** `EnginePatches/5.8/0001-shader-diffuse-and-agx.patch`
(`Engine/Shaders/Private/BRDF.ush`, `Engine/Shaders/Private/ShadingModels.ush`).

The BRDF implementations are based on published research and existing engine
code — no licensed third-party shader code is copied:

- **Oren-Nayar (classic, mode 3):** M. Oren, S. Nayar, "Generalization of the
  Lambertian Model and Implications for Machine Vision" (1994). Re-implemented
  in a scalar-friendly form for UE BRDF signatures; reference form checked
  against https://github.com/alandtse/open-shaders (`BRDF.hlsli`).
- **Chan 2018 (original, mode 7):** D. Chan, "Material Advances in Call of
  Duty: WWII", SIGGRAPH 2018 course notes. Reference HLSL:
  https://github.com/alandtse/open-shaders (`package/Shaders/Common/BRDF.hlsli`,
  `Diffuse_Chan`). Note: the coefficients are identical to the ones already
  present in Epic's own `Diffuse_GGX_Rough` engine implementation.
- **Modes 0/1/2/4/5/6** (EngineDefault, Lambert, Burley, Oren-Nayar
  Gotanda-2012, Gotanda 2014, EON 2025) call functions that **already exist in
  the Unreal Engine 5.8 shaders** (`BRDF.ush`).
- **Chan 2018 practical (mode 8)** is Epic's own `Diffuse_GGX_Rough`
  `ROUGH_DIFFUSE_BRDF_VERSION` else-branch, moved verbatim (unchanged math)
  into `Diffuse_Chan2018_Practical()` so the mode dispatcher can call it.

---

## 3. Epic Games engine code

The engine patch **modifies Epic Games' proprietary shader files**
(`BRDF.ush`, `ShadingModels.ush`, `PostProcessTonemap.usf`) inside a local
Unreal Engine 5.8 installation. Unreal Engine and its shader library are
(Epic Games) proprietary code, not covered by any license granted by this
repository.

Distributing the `.patch` file (which contains modified excerpts of Epic's
shader code) in a public repository sits in a legal gray area with respect to
the Epic EULA for launcher-installed engines. This is documented as a known
risk in [`Docs/KNOWN_ISSUES.md`](Docs/KNOWN_ISSUES.md). This project is not
affiliated with or endorsed by Epic Games.