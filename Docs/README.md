# UnrealGraphicsTweaks Documentation

A plugin for Unreal Engine 5.8:

1. Diffuse lighting mode settings — switching between Lambert, Oren-Nayar, Chan (2018) and other BRDFs.
2. Tonemapper switching — from the default one to AgX and other tone mappers.

## Structure

- [`rfc/`](rfc/) — RFCs (Request for Comments): major design and implementation proposals.
- [`adr/`](adr/) — ADRs (Architecture Decision Records): recorded architectural decisions.
- [`rnd/`](rnd/) — research notes: engine internals, references, comparisons.
- [`skills/`](skills/) — practical know-how accumulated during the project: patterns, gotchas, checklists.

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
│       └── Source/
│           ├── UnrealGraphicsTweaks/        # Runtime: CVars, settings, logic
│           └── UnrealGraphicsTweaksEditor/  # Editor: UI, toolbar
├── Scripts/                       # apply / verify / restore engine patches
└── TestProject/                   # optional test .uproject
```

`TestProject` references the root plugin through a local junction `TestProject/Plugins -> ../Plugins`
(UE discovers a project's plugins only inside `<Project>/Plugins`). Create it after cloning:

```powershell
New-Item -ItemType Junction -Path "TestProject\Plugins" -Target "<repo>\Plugins"
```

The junction is gitignored.

## Language

All documentation is written in English — the repository is public.