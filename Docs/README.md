# UnrealGraphicsTweaks Documentation

A plugin for Unreal Engine 5.8:

1. Diffuse lighting mode settings — switching between Lambert, Oren-Nayar, Chan (2018) and other BRDFs.
2. Tonemapper switching — from the default one to AgX and other tone mappers.

## Structure

- [`rfc/`](rfc/) — RFCs (Request for Comments): major design and implementation proposals.
- [`adr/`](adr/) — ADRs (Architecture Decision Records): recorded architectural decisions.
- [`rnd/`](rnd/) — research notes: engine internals, references, comparisons.
- [`skills/`](skills/) — practical know-how accumulated during the project: patterns, gotchas, checklists.
- [`KNOWN_ISSUES.md`](KNOWN_ISSUES.md) — the honest register: limitations, sharp edges, "things that can break", legal risks.

## File naming

- RFC: `NNNN-short-name.md` (e.g. `0001-plugin-design.md`)
- ADR: `NNNN-short-name.md` (e.g. `0001-engine-patch-strategy.md`)

Numbers are sequential within each folder.

## Planned repository layout

```
UnrealGraphicsTweaks/
├── Docs/                          # this documentation
├── EnginePatches/
│   └── 5.8/                       # engine patches per supported version
├── Plugins/
│   └── UnrealGraphicsTweaks/
│       ├── UnrealGraphicsTweaks.uplugin
│       └── Source/UnrealGraphicsTweaks/     # Runtime module: settings, CVars, commands, shader auto-writer
├── Scripts/                       # apply / verify / restore engine patches
├── TestProject/                   # optional test .uproject
├── NOTICES.md                     # third-party licenses & attribution (AgX etc.)
└── README.md                      # user-facing install & usage guide
```

`TestProject` references the root plugin through a local junction `TestProject/Plugins -> ../Plugins`
(UE discovers a project's plugins only inside `<Project>/Plugins`). Create it after cloning:

```powershell
New-Item -ItemType Junction -Path "TestProject\Plugins" -Target "<repo>\Plugins"
```

The junction is gitignored.

## Engine patches

The plugin requires engine modifications (see `adr/0001-engine-patch-strategy.md`).
Patches live in `EnginePatches/<version>/` together with `manifest.json`
(engine version + pristine SHA-256 hashes of the target files).

Scripts (run from the repo root; `Apply` needs write access to the engine install):

```powershell
# Check state (pristine / patched / modified per file, per patch)
.\Scripts\Verify-EnginePatch.ps1

# Apply all patches to the engine install (pristine files are backed up first)
.\Scripts\Apply-EnginePatch.ps1

# Restore the engine to pristine state (discards experimental edits!)
.\Scripts\Restore-EnginePatch.ps1

# After editing engine files with patches applied, capture changes as a patch
.\Scripts\Export-Patch.ps1 -Name 0001-my-feature
```

`Apply`/`Restore` keep pristine backups in `EnginePatches/<version>/.backup/` (gitignored).
The 5.8 patch set is shader-only (no engine C++ changes): after applying, shaders recompile
on the next editor start (or via `RecompileShaders Changed` + editor restart).
Pass `-EnginePath <path>` to target a non-default engine install.

Note: Epic marks C++ sources read-only in the Launcher install; `Apply`/`Restore` clear that
attribute on patched files (it is not restored afterwards — a patched engine is a working dev
engine).

## Language

All documentation is written in English — the repository is public.