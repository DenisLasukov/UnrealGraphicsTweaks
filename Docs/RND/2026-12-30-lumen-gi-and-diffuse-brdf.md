# Lumen GI vs the Default Lit diffuse BRDF (UE 5.8.4)

**Date:** 2026-12-30 · **Status:** verified against 5.8.4 source · **Scope:**
does the UnrealGraphicsTweaks diffuse-mode switch affect Lumen/global
illumination, or only direct lighting?

**TL;DR:** The plugin's BRDF switch (`UGT_EvaluateDiffuse`, hooked into
`DefaultLitBxDF`) affects **direct lighting only**. Every Lumen GI path —
capture, tracing, integration, and final application — assumes a
**Lambertian surface with albedo = BaseColor**. The diffuse BRDF never appears
in the GI pipeline. This matches vanilla UE behaviour (`r.Material.RoughDiffuse`
is direct-only as well).

---

## 1. How indirect/diffuse GI is computed and applied (deferred renderer)

Pass order in `Engine/Source/Runtime/Renderer/Private/DeferredShadingRenderer.cpp`:

- **3249** `DispatchAsyncLumenIndirectLightingWork(...)` — Lumen scene update,
  tracing and gather kicked off early on async compute.
- **3430** first `RenderDiffuseIndirectAndAmbientOcclusion(...)` — AO and
  non-Lumen paths.
- **3468** `RenderLights(...)` — per-light deferred passes (**direct**
  lighting; this is where `DefaultLitBxDF` / the UGT hook runs).
- **3518–3526** second `RenderDiffuseIndirectAndAmbientOcclusion(...,
  bCompositeRegularLumenOnly=true, ...)` — "Do DiffuseIndirectComposite after
  Lights so that async Lumen work can overlap". Runs `FDiffuseIndirectCompositePS`
  (`DiffuseIndirectComposite.usf`), which **adds** Lumen GI to the scene color
  that already contains direct lighting.
- **3529** `RenderDeferredReflectionsAndSkyLighting(...)` — with Lumen GI,
  "Specular was already composited in FDiffuseIndirectCompositePS"
  (`IndirectLightRendering.cpp:2243-2246`).

### Composition shader: `DiffuseIndirectComposite.usf`

- **444** `MainPS`; **473** reads GBuffer material data
  (`FLumenMaterialData Material = ReadMaterialData(...)`).
- **516** loads the Lumen diffuse GI buffer (`DiffuseIndirect_Lumen_0..3`,
  bound in `IndirectLightRendering.cpp:1483-1486` from
  `DenoiserOutputs.Textures[0..3]`).
- **646** — the key application line:

  ```hlsl
  IndirectLighting.Diffuse = (DiffuseIndirectLighting * DiffuseColor + BackfaceDiffuseIndirectLighting)
      * Occlusion.DiffuseOcclusion * EnergyPreservationFactor + ShortRangeGI * DiffuseColor;
  ```

  with **565**: `float3 DiffuseColor = ... GBuffer.DiffuseColor;` — plain
  BaseColor multiply. No BRDF, and no light direction left to feed one into
  (GI arrives pre-integrated).
- **680–683** final blend: `OutColor = SceneColor * OutMultiplyColor + OutAddColor`
  (for the Lumen path `FinalAmbientOcclusion == 1.0`, **479-485** — "Lumen
  handles material AO internally").

### Where `DiffuseIndirect_Lumen_0` comes from: screen probe gather

`LumenScreenProbeGather.usf`:

- **1130** `ScreenProbeIntegrateCS`; **1158** `ReadMaterialData(ScreenCoord, ...)`;
  **1301-1440** integrates probe radiance over the hemisphere (SH projection /
  BxDF importance sampling / numerical integral — all Lambertian-consistent, §2).
- **1459** — output pre-divided by PI as if the surface were white Lambertian:

  ```hlsl
  float3 DiffuseIndirectOutput = DiffuseLighting * Diffuse_Lambert(float3(1, 1, 1));
  ```

- **1494-1495** — the decisive comment:

  ```hlsl
  // FDiffuseIndirectCompositePS applies DiffuseColor
  ```

### What the rays trace

- `LumenScreenProbeTracing.usf:603/607/777` — cone traces against the Lumen
  scene (mesh-card surface cache via SDFs, heightfields, global distance
  field): `LumenSoftwareRayTracing.ush:821-889`.
- Hit evaluation samples the surface cache's pre-lit radiance:
  `LumenSoftwareRayTracing.ush:617-626` → `SampleLumenMeshCards(...)` (**690**)
  → `SurfaceCache/LumenSurfaceCacheSampling.ush:235/442` → **314**
  `SampleSurfaceCacheAtlas(FinalLightingAtlas, ...)` — a **Lambertian-baked**
  atlas (§3).
- Miss/transparent rays get the sky: **846** `ApplySkylightToTraceResult(...)`;
  sky = cubemap × `View.SkyLightColor` (`ReflectionEnvironmentShared.ush:43-50`,
  `LumenTracingCommon.ush:32-62`, radiance cache `LumenRadianceCacheInterpolation.ush:415-427`).
- Sky color plumbing: `LumenSceneRendering.cpp:2511-2533`
  (`GlobalLightingState.SkyLightColor = SkyLightProxy->GetEffectiveLightColor()`).
- **Horizon catcher note:** the string "HorizonCatcher"/"catcher" does not
  exist anywhere in the 5.8 source tree (searched Source, Plugins, Shaders,
  Config — zero hits). In this version sky light enters GI only through the
  cubemap / `SkyLightColor` paths above.

### GBuffer → material data for GI

`LumenMaterial.ush:660-704` `InternalReadMaterialData_GBuffer`:

```hlsl
Out.DiffuseAlbedo = GBufferData.BaseColor;   // line 673
Out.Roughness = GBufferData.Roughness;       // line 674
```

Lumen's notion of "diffuse albedo" is literally the GBuffer BaseColor.
No BRDF is evaluated.

## 2. Does the GI path use the shading model's diffuse BRDF? **No.**

- `UGT_EvaluateDiffuse` (ShadingModels.ush:225-263) has exactly **one call
  site**: ShadingModels.ush:320, inside `DefaultLitBxDF`.
- `DefaultLitBxDF` (ShadingModels.ush:267) is called only from direct-lighting
  contexts: `IntegrateBxDF` dispatcher (1209-1240, `case SHADINGMODELID_DEFAULT_LIT`
  at 1216) used by `AccumulateDynamicLighting` (`DeferredLightingCommon.ush:392-404`)
  → per-light deferred pass (`DeferredLightPixelShaders.usf:445`), forward
  lighting (`ForwardLightingCommon.ush:243/357`), MegaLights, RT lighting;
  plus derived direct BxDFs `SubsurfaceBxDF` (790), `TwoSidedBxDF` (1014),
  `PreintegratedSkinBxDF` (1125).
- The engine patch touches only `BRDF.ush`, `ShadingModels.ush`,
  `PostProcessTonemap.usf` (manifest). No Lumen / DiffuseIndirectComposite /
  DeferredLightingCommon files are patched; no `UGT_` symbol exists in any
  `Shaders/Private/Lumen/*` file.

Every GI stage hardcodes Lambertian + BaseColor:

1. **Gather output** — `LumenScreenProbeGather.usf:1459`:
   `DiffuseLighting * Diffuse_Lambert(float3(1,1,1))` (`Diffuse_Lambert` =
   `DiffuseColor * (1/PI)`, `BRDF.ush:157-160`); real `DiffuseColor` applied
   later in the composite (comment at 1494).
2. **Composite** — `DiffuseIndirectComposite.usf:646`: plain
   `DiffuseIndirectLighting * DiffuseColor`.
3. **BxDF importance-sampling integration** (`LumenScreenProbeTileClassication.ush:39-56`
   `GetDiffuseIntegrationMethod`) — `LumenScreenProbeGather.usf:1321-1346`
   samples `SampleBxDFWrapper` → `SampleDefaultLitBxDF`
   (`ShadingModelsSampling.ush:68-130`), whose diffuse branch is
   cosine-weighted hemisphere sampling: `BxDFSample.PDF = TangentZ * rcp(PI);`
   (**83-84**), i.e. Monte-Carlo integration of `∫ L(ω)·cosθ dω` — the
   Lambertian assumption again. The UGT BRDF is never evaluated.
4. **Lumen scene (off-screen) shading** — albedo-based Lambert (§3).
5. **HWRT hit lighting** — `Lumen/LumenHardwareRayTracingCommon.ush:893`:
   `Radiance += LumenMaterial.DiffuseColor * Payload.GetIndirectIrradiance();`

### What the mode switch changes

- **Changed:** direct diffuse from all point/spot/directional/rect lights
  (deferred light passes), forward lighting, MegaLights — anything routed
  through `IntegrateBxDF`/`DefaultLitBxDF`, plus the derived BxDFs
  (Subsurface, TwoSidedFoliage, PreintegratedSkin).
- **Unchanged:** Lumen GI (screen probes, surface cache, radiosity, radiance
  cache), SSGI (`UpsampleLegacySSGI`, DiffuseIndirectComposite.usf:365/533 —
  same line-646 application), sky light, skylight leaking, ShortRangeGI,
  emissive, reflections.

**Consequence:** with a non-Lambert direct BRDF selected, direct and indirect
shading are modeled inconsistently — e.g. an Oren-Nayar surface gets its
retro-reflective/grazing boost from lights but its GI stays flat-Lambert
shaped. Inherent to the engine design (vanilla `MATERIAL_ROUGHDIFFUSE` /
`Diffuse_GGX_Rough`, `BRDF.ush:308-343`, defaults to EON in 5.8 — also
direct-only). Albedo is still used inside GI for secondary effects
(`AOMultiBounce`/`DistantIlluminationRescale`, `LumenScreenProbeGather.usf:1026,
1347, 1439, 1446`; specular energy preservation,
`DiffuseIndirectComposite.usf:635-642`) — but never as a BRDF evaluation.

(Aside: the Substrate path `SubstrateIndirectLighting`,
`DiffuseIndirectComposite.usf:279-360`, does evaluate real Substrate BSDFs
against env light — but even there the Lumen diffuse input is the same
Lambertian-baked radiance. Not relevant to Default Lit.)

## 3. What Lumen captures/stores — is the diffuse BRDF involved? **No.**

- **Card capture (surface cache):** `LumenCardPixelShader.usf` →
  `LumenCardBasePass.ush:12-149`, legacy branch **100-117**:
  `BaseColor`, `DiffuseColor = BaseColor - BaseColor*Metallic`,
  `SpecularColor = lerp(0.08*Specular, BaseColor, Metallic)`,
  `EnvBRDFApproxFullyRough(...)`. Output (**145-147**):
  `Target0 = sqrt(DiffuseColor)` (gamma-encoded albedo), card normal,
  emissive × pre-exposure. **Only material attribute outputs are sampled; no
  shading-model BRDF runs.** Atlases: `LumenSceneCardCapture.cpp:486-557`.
- **Card direct lighting:** `LumenSceneDirectLighting*.usf` →
  `GetIrradianceForLight` (`DeferredLightingCommon.ush:514-557`) — pure
  Lambertian irradiance (line 556). No BRDF.
- **Card indirect (radiosity):** `Radiosity/LumenRadiosity.usf` — hemisphere
  traces across the Lumen scene; miss rays get sky (**147**); accumulate into
  the card `IndirectLightingAtlas` (`LumenSceneLighting.usf:541-671`).
- **Combine:** `LumenSceneLighting.usf:477-507` → `CombineFinalLighting`
  (`SurfaceCache/LumenSurfaceCache.ush:50-61`) → `RWFinalLightingAtlas`:

  ```hlsl
  float3 DiffuseLambert = Albedo * (1 / PI);
  float3 FinalLighting = (DirectLighting + IndirectLighting) * DiffuseLambert + Emissive;
  ```

  **Explicitly Lambertian.** This atlas is what every Lumen trace samples as
  hit radiance (`LumenSurfaceCacheSampling.ush:314`,
  `LumenSoftwareRayTracing.ush:617-626`).
- **Radiance cache / screen probes:** direction-wise radiance probes over the
  same Lambertian scene representation; sky blended by visibility
  (`LumenRadianceCacheInterpolation.ush:415-427, 429-519`); probes filtered
  into 3-band SH / equi-area irradiance (`LumenScreenProbeGather.usf:796-850`).

**Summary:** Lumen stores *radiance* (probes/radiosity) and *Lambertian-baked
final color* (surface cache). The only material properties it consumes are
albedo (= BaseColor ± metallic/specular folding), emissive, normal, roughness
(specular lobes) and AO. The shading-model diffuse BRDF is never invoked
during capture or GI shading. (Historical note: `SimpleShading`,
ShadingModels.ush:369-385, is commented "Simple default lit model used by
Lumen" and hardcodes `Diffuse_Lambert` — but no current Lumen shader calls it.)

## 4. Where indirect diffuse meets direct lighting

There is **no single integration function** summing direct + indirect through
the BRDF. UE 5.8 accumulates both into `SceneColor` as separate temporal
passes:

1. Base pass writes GBuffer; opaque SceneColor starts unlit.
2. `RenderIndirectCapsuleShadows` / `RenderDFAOAsIndirectShadowing`
   (DeferredShadingRenderer.cpp:3441-3445) modulate scene color.
3. `RenderLights` (3468): each light's deferred pixel shader does
   `OutColor += Radiance` (`DeferredLightPixelShaders.usf:445-447`) then
   `*= GetExposure()` (455). **`Radiance` is the only place the diffuse BRDF
   participates** (`GetDynamicLighting` → `AccumulateDynamicLighting` →
   `IntegrateBxDF` → `DefaultLitBxDF` → UGT hook).
4. `FDiffuseIndirectCompositePS` (3519): `OutColor = SceneColor *
   OutMultiplyColor + OutAddColor` (`DiffuseIndirectComposite.usf:683`), where
   `OutAddColor` contains `IndirectLighting.Diffuse` from line 646.

At the combination point the only material term is the `DiffuseColor`
(BaseColor) multiply — **the diffuse BRDF does not appear**, and cannot: by
composition time GI has already been integrated over the hemisphere, so
per-light `NoL`/`VoH`/roughness-shaping information no longer exists.

## 5. Practical takeaway

- Current behavior is **by design and consistent with vanilla UE**: BRDF
  choice affects direct lighting only; Lumen GI (and SSGI, sky light,
  radiosity, reflections' diffuse component) is permanently
  Lambertian-with-BaseColor.
- Visible consequence: switching e.g. to Oren-Nayar changes how surfaces
  respond to *lights*, while GI brightness/color stays Lambert-shaped. Expect
  a direct/indirect shading mismatch at grazing angles and high roughness; it
  cannot be removed by shader tweaks in `DefaultLitBxDF` alone.
- To make GI respect a different diffuse model you would have to touch the
  Lumen pipeline itself — `CombineFinalLighting`
  (`LumenSurfaceCache.ush:50`), the gather integration
  (`LumenScreenProbeGather.usf:958-1030, 1301-1459`), and the composite
  albedo multiply (`DiffuseIndirectComposite.usf:646`) — none of which the
  current engine patch modifies. Note also that a view-independent,
  pre-integrated GI buffer fundamentally cannot express a view-dependent BRDF
  like Oren-Nayar without per-pixel re-integration, which is exactly what the
  engine avoids here.