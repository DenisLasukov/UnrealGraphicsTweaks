# ADR 0001: Engine modifications via versioned patch files (no fork)

- Status: Accepted
- Date: 2026-12-30

## Context

The plugin must change engine behavior that is not extensible from a plugin:

- diffuse BRDF selection lives in engine shaders (`ShadingModels.ush`, `BRDF.ush`);
- the tonemapper method list lives in an engine enum (`ETonemappingMethod`, `Scene.h`),
  an engine shader (`PostProcessCombineLUTs.usf`) and a shader permutation registered in
  engine C++ (`PostProcessCombineLUTs.cpp`).

Plugins cannot override engine shader files nor extend engine enums.

The team does not want to maintain an Unreal Engine fork and plans to support only the latest
engine versions (5.8 first). The development machine has a standard Epic Games Launcher
install (5.8.3) that ships full sources and the build toolchain (`Build.bat`, targets,
`Intermediate`), so engine modules can be rebuilt with UBT after patching.

## Decision

Store all engine modifications in this repository as **patch files**
(`EnginePatches/<version>/*.patch`, git-diff format against pristine engine sources) plus a
`manifest.json` recording the engine version and pristine file hashes. Apply them to the
**Launcher engine install** with scripts:

- `Scripts/Apply-EnginePatch.ps1` — verify engine version + pristine hashes → backup → apply.
- `Scripts/Restore-EnginePatch.ps1` — restore pristine files.
- `Scripts/Verify-EnginePatch.ps1` — report not-applied / applied / partial state.
- `Scripts/Export-Patch.ps1` — regenerate diffs after in-install edits stabilize.

The engine install is the "working body": patches are applied for development/testing and can
be restored at any time. The repository never stores a fork; the diffs are the source of truth.

## Consequences

Positive:

- No fork to maintain or rebase; changes are reviewable diffs, versioned per engine release.
- Reproducible setup: any machine can reach the same patched state with one script.
- Rollback is one command; pristine hashes guard against applying to a modified or
  different-version install.

Negative / risks:

- The Launcher install is modified while patches are applied (mitigated by backup + Restore).
- Patches must be regenerated when moving to a new engine version (5.8.x → 5.9); per-version
  folders keep this manageable.
- C++ parts of patches require an engine module rebuild (UBT) after applying; shader parts
  only require shader recompilation.
- Applying to `C:\Program Files\...` needs write permission (admin).

## Alternatives considered

- **B. Full-file overlay** (store complete modified engine files and copy them into the
  engine): simpler than diffs, robust to context drift, but obscures what changed and is
  heavier to refresh across engine versions. Rejected in favor of diffs (reviewability);
  kept as a possible fallback.
- **A2. Patch a separate engine copy** (leave the Launcher install untouched): same mechanism,
  different target folder; costs tens of GB of disk and project relinking. Chosen against for
  now; scripts parameterize the target, so switching to A2 stays possible.
- **C. Git repository inside engine sources** (commits instead of loose diffs): natural for
  engine development, but requires turning the install into a checkout and maintaining it.
  Rejected as the primary workflow; Export-Patch can still produce diffs from such a repo.
- **Pure plugin (no engine patches)**: impossible for the required features (see Context).