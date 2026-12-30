# Known Issues, Limitations & Sharp Edges

Honest register of everything that can bite you, everything we are unsure
about, and everything that could break — including the legal gray areas.
Written for the open-source release; last updated 2026-12-30 against
UE 5.8.4 (CL 58902052).

---

## A. Rendering scope & correctness

1. **Diffuse modes affect DIRECT lighting only.** The dispatcher
   (`UGT_EvaluateDiffuse`) is hooked into `DefaultLitBxDF`, the per-light
   deferred/forward BxDF. Lumen GI, SSGI, sky light, radiosity and reflections
   model diffuse surfaces as **Lambertian × BaseColor** and never evaluate the
   BRDF. Verified against the 5.8 source — see
   `Docs/RND/2026-12-30-lumen-gi-and-diffuse-brdf.md`. Consequence: with a
   non-Lambert mode selected, direct and indirect response are modeled
   inconsistently (grazing angles / high roughness). This is inherent to the
   engine design — vanilla UE's `r.Material.RoughDiffuse` is direct-only too.
   Making GI respect a custom BRDF would require patching the Lumen pipeline
   itself (surface-cache `CombineFinalLighting`, probe gather, composite),
   which is out of scope for a shader-only patch.
2. **Only Default Lit is hooked.** Unlit, SingleLayerWater, Cloth, Hair,
   Strands, Particle sprites, etc. keep their own diffuse models. The derived
   BxDFs (Subsurface, TwoSidedFoliage, PreintegratedSkin) build on
   `DefaultLitBxDF` and are therefore affected through their base layer.
3. **Modes 7/8 (Chan 2018)** share coefficients with the engine's own
   `Diffuse_GGX_Rough` implementation; mode 8 is that engine code moved
   verbatim. Mode 7 is the pre-adaptation formulation (no retro-reflection
   fade, no lobe clamp) — it can produce brighter edges/energy at high
   roughness than the engine variant.
4. **No automated tests.** Exercised only on: Windows, UE 5.8.4 launcher
   install, editor (SM5 / DX11 default path). Vulkan / DX12 / SM6 / mobile /
   packaged-game runtime paths are untested (the defines are RHI-independent,
   but that has not been verified).

## B. Engine patch mechanics

5. **Version pinning.** `manifest.json` pins 5.8.4 / CL 58902052 with
   SHA-256 hashes of pristine *and* patched files. Any engine hotfix or minor
   update that touches the three shader files breaks `Verify`/`Apply` until a
   new patch set is exported. The version check itself only enforces
   major.minor (5.8.x) — the hashes are the real gate.
6. **Engine-wide effect.** The patch modifies the engine installation, not a
   project: every project using that install shares the patched shaders and
   whatever defines were written last.
7. **Write access & VirtualStore.** Apply/plugin writes target
   `C:\Program Files\...` and need elevation. On some systems, non-elevated
   writes are silently redirected to the UAC VirtualStore — the plugin would
   report success while the engine still reads the original files. Run
   elevated, or keep the engine outside Program Files. (We verified the
   direct-write path works on 5.8.4/Win11 for an admin user, but cannot rule
   out VirtualStore shadowing on other setups.)
8. **Restore is destructive.** `Restore-EnginePatch.ps1` restores pristine
   files from `.backup` and discards *every* edit made while patched —
   including manual defines tweaks you may have wanted to keep.
9. **Read-only attribute.** Epic marks engine sources read-only; Apply clears
   the attribute on patched files and never restores it. A patched engine is a
   working dev engine, not a pristine install.
10. **Recompile + restart required.** Define changes only take effect after
    `RecompileShaders Changed` **and an editor restart**. The first recompile
    after applying the patch can be long (ShadingModels.ush is included
    nearly everywhere; DDC state matters).
11. **Manual shader edits can brick compilation.** Hand-editing the config
    blocks with invalid values can fail shader compilation engine-wide.
    Recovery: `Restore-EnginePatch.ps1` → `Apply-EnginePatch.ps1`.

## C. Plugin behavior

12. **Auto-write on every settings change.** There is no dry-run/preview mode:
    changing a setting immediately rewrites engine shader files. If two
    projects share one engine, the last change wins for everyone.
13. **CVar SetBy quirks.** UE's console manager ignores `Set()` calls with a
    weaker `SetBy` priority than the current one. The plugin works around this
    by treating the settings object as the source of truth and mirroring a
    change callback from the raw CVars back into settings. Remaining edge:
    CVars set from `ini` (`[ConsoleVariables]` / `[/Script/Engine.Engine]
    +StartupCommands`) or `-ExecCmds` at boot race with the startup
    `SyncCVarsFromSettings`; settings win at startup, console values win
    afterwards.
14. **AgX trade-offs.** While enabled, AgX **bypasses PPV color grading** (it
    replaces the grading-LUT lookup — inherent to the shader-only approach;
    the "correct" fix would regenerate the LUT with the AgX curve baked in,
    which needs C++ changes). It expects **Working Color Space = sRGB/Rec709**;
    the plugin only warns in the log, it does not detect or enforce the
    project's actual setting. Very dark scenes can show banding/pixelated
    edges in the AgX toe (community-reported for this curve family; clamping
    helps but is not fully solved here).
15. **Editor-only UX.** Toasts + the Recompile button are `WITH_EDITOR`.
    In packaged builds the defines are baked at cook/shader-compile time; the
    plugin performs no file writes at runtime (zero shipping cost, as
    designed).
16. **CDO assumption.** Console commands and CVar callbacks write to the
    settings CDO (`GetMutableDefault`). Standard Project Settings usage edits
    the same CDO, but a hypothetical non-CDO settings instance would diverge
    from what the console paths update.

## D. Legal

17. **Epic EULA gray area (the big one).** The `.patch` file contains
    modified excerpts of Epic Games' **proprietary** engine shader code, and
    the manifest pins hashes of Epic's files. Publishing this in a public
    repository may conflict with the Epic EULA for launcher-installed
    engines. Community precedents exist (several AgX/BRDF tools are public),
    but precedent is not a license. **This project is not affiliated with or
    endorsed by Epic Games.** If this is a concern for you: do not redistribute
    the patch; generate it locally with `Export-Patch.ps1` from your own
    install instead.
18. **AgX attribution.** The AgX integration derives from an MIT-licensed
    community implementation (Copyright (c) 2024 Missing Deadlines / Benjamin
    Wrensch; nxrighthere's gist), with values sourced from Troy Sobotka's AgX
    (https://github.com/sobotka/AgX). The MIT notice is reproduced in
    `NOTICES.md` and a pointer comment ships inside the patched shader block.
19. **License.** The repository's original code is MIT (`LICENSE`,
    © 2026 Denis Lasukov). The MIT grant covers this repository's original
    contributions only: the AgX integration remains MIT per its own notice
    (© Missing Deadlines / Benjamin Wrensch), and Epic Games' engine shader
    code remains Epic's proprietary code (see item 17).

## E. "Things that could break" quick list

| Scenario | Symptom | Remedy |
|----------|---------|--------|
| Engine hotfix/update | `Verify`/`Apply` hash mismatch | Restore; re-export patch for the new version |
| No admin rights | Apply/plugin write fails | Elevated shell, or engine outside Program Files |
| VirtualStore shadowing | Plugin says "wrote", engine unchanged | Run elevated; check `%LocalAppData%\VirtualStore` |
| Invalid manual define edit | Engine-wide shader compile errors | `Restore` → `Apply` |
| Stale DDC / shared DDC | Old look after restart | `RecompileShaders Global` (heavy hammer) |
| Multiple engines/installs | Patched the wrong install | Pass `-EnginePath`; check `Verify` output |
| AgX + non-Rec709 working color space | Wrong colors | Set Working Color Space = sRGB/Rec709 |
| AgX + PPV grading expected to work | Grading has no effect | Known trade-off; disable AgX to restore grading |