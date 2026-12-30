# Full-version engine patch (C++) — preserved for later

This folder holds the phase-1 **FULL** patch (`0001-phase1-full-brdf-and-cpp.patch`). It contains:

- **Shader changes**: diffuse BRDF dispatcher (`BRDF.ush`, `ShadingModels.ush`) and an
  enum-based AgX tonemapper (`TonemapCommon.ush`, `PostProcessCombineLUTs.usf`).
- **C++ engine changes**: `ETonemappingMethod::AgX` enum (`Scene.h`), a runtime diffuse-mode
  View uniform (`SceneView.h` + `SceneRendering.cpp`), and the `UGT_RUNTIME_DIFFUSE` shader
  define (`ShaderCompiler.cpp`).

## Why it is set aside

The C++ parts require an **engine rebuild**, which is impossible on a launcher/installed engine
(UBT treats engine modules as precompiled — it runs UHT with `-installed` and never recompiles
engine modules from source). The current main version is **shader-only** (`EnginePatches/5.8/`)
and works on a launcher engine.

The C++ changes power the **Full** experience: runtime switching of diffuse modes from the
plugin UI, and AgX as a proper tonemapper enum option (color grading preserved, PPV dropdown).

## When to use it

When you fork / source-build Unreal (a source-build engine), apply this patch and rebuild the
engine. It is preserved from git history (commit `2fe0a77`).

## Overlap note

The diffuse shader parts (`BRDF.ush`, `ShadingModels.ush`) are shared with the shader-only Lite
patch; the AgX integration differs (enum-based here vs. gist-based `PostProcessTonemap.usf` in
Lite). Apply this Full patch to a **pristine** engine (or reconcile the shared shader parts),
not on top of an engine that already has the Lite patch.