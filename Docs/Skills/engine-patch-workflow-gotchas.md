# Engine patch workflow gotchas (2026-12-30)

## Purpose

When editing engine sources / maintaining patches for the UE 5.8 Launcher install.

## Minimum

- Engine: `C:\Program Files\Epic Games\UE_5.8` (Launcher install; ships full sources + toolchain).
- Patch set: `EnginePatches/5.8/` (manifest.json + *.patch); scripts in `Scripts/`.
- After editing engine files with patches applied: `Export-Patch.ps1 -Name <name>`, then
  update `patchedSha256` in manifest.json before committing.

## Gotchas

1. **Epic marks C++ sources read-only** in the Launcher install (shader files are writable).
   `git apply` / `Copy-Item` / `WriteAllBytes` fail with access denied until the attribute is
   cleared. Apply/Restore scripts clear it on manifest files; attributes are NOT restored
   afterwards (a patched engine is a working dev engine).
2. **Editor tooling may refuse large engine files** (SceneRendering.cpp, ShaderCompiler.cpp...).
   Byte-preserving replacement works: read bytes -> latin1 (cp28591) string -> Replace ->
   write bytes back. Keeps the original encoding and EOL outside the patch.
3. **Engine files are CRLF.** Keep patches CRLF: `core.autocrlf=false` on git calls;
   `git diff`/`git apply` round-trip byte-exact (verified: identical export hashes).
4. **The View uniform buffer is macro-generated**: the `VIEW_UNIFORM_BUFFER_MEMBER` list in
   `SceneView.h` is the single source of truth for both the C++ struct and the HLSL
   declaration injected by the shader compiler. Adding a member there is enough; there is
   no hand-written HLSL list. Comments inside the macro list must use `/* */`, never `//`
   (line splicing would eat the following member).
5. **`.backup` must stay pristine.** Export diffs backup vs current. For split patches,
   regenerate each with a scratch git repo (backup stays untouched, so Restore keeps working).
6. **Engine rebuild after C++ edits**: `Engine\Build\BatchFiles\Build.bat UnrealEditor Win64
   Development -WaitMutex`. The editor must be closed (DLL locks). Shader-only edits need
   no rebuild (shaders recompile on the next editor start).
7. **UHT eats `//` comments before enum entries as doc comments** -> they become `ToolTip`
   metadata. A comment + explicit `UMETA(ToolTip = "...")` on the same entry = "Metadata key
   'ToolTip' first seen with value ... then ..." build error. Keep enum entries comment-free
   (put the explanation in the `ToolTip` text itself).
8. **CVar `SetBy` priority blocks weaker writers.** The console manager applies a `Set()` only
   if `NewSetBy >= CurrentSetBy`. A raw console set of a plugin CVar (Console priority) silently
   freezes later `ExportValuesToConsoleVariables` writes (ProjectSetting priority) - settings
   stop propagating and everything looks "broken after one console command". Robust pattern
   (used by this plugin): the settings object is the source of truth (`ApplyToShaders` reads it,
   never the CVars), CVars are a mirror, and `IConsoleVariable::SetOnChangedCallback` syncs raw
   console sets back into settings. Note the callback fires **even when the value is unchanged**
   and always on the game thread - guard it with a value comparison to avoid redundant writes.
9. **Plugin-written defines pollute `Export-Patch`.** The patch is a diff backup -> current, so
   regenerating after a test session bakes the *tested* values (`UGT_DIFFUSE_MODE 3`,
   `UGT_AgXEnabled 1`, `%g`-formatted CDL floats) into the shipped defaults. Before exporting:
   reset every auto-edited define in the engine files to its canonical default, re-export, then
   grep the patch for `#define` to confirm. Cross-check `patchedSha256`: a correctly reset file
   must hash back to the previously recorded value.
10. **Never hand-edit a patch file.** Changing any added line (even a comment) shifts hunk
    counts (`@@ -a,b +c,d @@`) and breaks `git apply`. Always regenerate with `Export-Patch.ps1`
    and update the manifest hashes; verify with a scratch `git apply --check` against the
    `.backup` tree plus `Verify-EnginePatch.ps1` (expects `State: consistent`).

## Links

- `EnginePatches/5.8/0001-shader-diffuse-and-agx.patch` — the shipped shader-only patch (3 files).
- `EnginePatches/5.8-full-cpp-future/` — archived C++ variant (needs a source engine build).
- `Docs/adr/0001-engine-patch-strategy.md`, `Docs/rfc/0001-plugin-design.md`.