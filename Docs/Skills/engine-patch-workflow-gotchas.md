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

## Links

- `EnginePatches/5.8/0001-phase1-brdf-and-tonemapper.patch` — first real patch (8 files).
- `Docs/adr/0001-engine-patch-strategy.md`, `Docs/rfc/0001-plugin-design.md`.