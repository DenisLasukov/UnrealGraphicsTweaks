# Исследование internals UE 5.8.3 для плагина UnrealGraphicsTweaks

Дата: 2026-12-30
Задача: плагин с переключением diffuse lighting mode (Lambert / Oren-Nayar / Chan 2018)
и тонмаппера (AgX и др.).

## Окружение

- Движок: `C:\Program Files\Epic Games\UE_5.8`, версия `5.8.3-58210709+++UE5+Release-5.8`.
- **Source build**: присутствуют полные `.cpp`-исходники, `Engine/Intermediate`,
  бинарники `UnrealEditor-Win64-DebugGame.exe`.
  → Модификации движка возможны; «чистый» плагин без касания движка задачу не покрывает
  (см. выводы).
- `E:\UE_5.8` — пустая папка-заготовка (не установка движка).

## Diffuse BRDF

### Что уже есть в движке

`Engine/Shaders/Private/BRDF.ush`:

| Функция | Строка | Примечание |
|---|---|---|
| `Diffuse_Lambert` | 157 | `albedo / PI` |
| `Diffuse_Burley` | 163 | Disney (Burley 2012); используется в Subsurface Profile |
| `Diffuse_OrenNayar` | 172 | вариант Gotanda 2012 |
| `Diffuse_Gotanda` | 185 | Gotanda 2014 |
| `Diffuse_EON` | 213 | Portsmouth et al. 2025 |
| `Diffuse_GGX_Rough` | 238 | переключатель `ROUGH_DIFFUSE_BRDF_VERSION`: 3=EON, 2=Chan 2024, **else=Chan 2018** (строки 265–291) |

Нюанс: реализация Chan 2018 в движке — модифицированная Epic: затухание retro-reflectivity
для area lights (`RetroReflectivityWeight`), кламп лоба до 1.0 (радиация при normal maps,
furnace test). Оригинал — слайды SIGGRAPH 2018 + reference HLSL в `alandtse/open-shaders`.

### Точки вызова (куда прокидывать переключатель)

- `ShadingModels.ush:212` — `DefaultLitBxDF`: основной путь шейдинг-модели **Default Lit**.
  Строки 254–261: `#if MATERIAL_ROUGHDIFFUSE` → `Diffuse_GGX_Rough`, `#else` → `Diffuse_Lambert`.
  Вызывается также из нескольких других моделей (строки 718, 942, 1053, 1144).
- `ShadingModels.ush:592` — `SubsurfaceProfileBxDF`, строки 628–633: `GGX_Rough` / `Burley`.
- `Substrate/SubstrateEvaluation.ush:560-565` — путь Substrate (`GGX_Rough` / `Lambert`).
- `ShadingModels.ush:297` — `SimpleShading` (Lumen).
- `DeferredLightingCommon.ush:381`, `ForwardLightingCommon.ush:409` — Lambert (косвенное/окружение).

### Существующий механизм переключения (паттерн для повторения)

- Настройка проекта: `RendererSettings.h:1350` — «Enable Rough Diffuse Material»,
  CVar `r.Material.RoughDiffuse`, бит `bMaterialRoughDiffuse`.
- Прокидка в шейдер как define: `ShaderCompiler.cpp:4171` —
  `SET_SHADER_DEFINE(Input.Environment, MATERIAL_ROUGHDIFFUSE, ...)`.
- Итого цепочка: **настройка/CVar → shader define → выбор BRDF**. Compile-time, без рантайм-переключения.

## Тонмаппер

### Что уже есть в движке (5.8)

- `ETonemappingMethod` — `Engine/Classes/Engine/Scene.h:74`: только `Filmic` и `StandardACES`.
- `FPostProcessSettings::TonemappingMethod` — выбор в Post Process Volume (секция Film) + project default.
- CVar `r.LUT.TonemappingMethod` — `PostProcessCombineLUTs.cpp:72`; `-1` = брать из настроек
  (`GetTonemappingMethod`, строка 319; override >= 0 подставляется без валидации диапазона).
- Шейдерная перестановка: `FTonemappingMethod : SHADER_PERMUTATION_ENUM_CLASS("TONEMAPPING_METHOD", ETonemappingMethod)` — строка 479.
- Кривые: `PostProcessCombineLUTs.usf:296-338` — `#if TONEMAPPING_METHOD == TONEMAPPING_METHOD_ACES / _Filmic`,
  `#error Unknown TONEMAPPING_METHOD` для прочих.
- `PostProcessTonemap.usf` — только lookup LUT (`ColorLookupTable`); сама кривая генерируется в passesCombineLUTs.

### AgX

- **В движке нет** (подтверждается и кодом, и тем, что все community-плагины — Easy Tonemapper,
  AgX HDR, Hideout Studio и т.п. — существуют именно чтобы его добавить).
- Путь добавления: расширить `ETonemappingMethod` (Scene.h) + кривую в `PostProcessCombineLUTs.usf`
  (или `TonemapCommon.ush`) + C++-часть генерации LUT.
- Нюанс: встраиваться в существующий конвейер CombineLUTs, чтобы color grading (LUT) продолжал работать.
  Community-решения делают по-разному: где-то заменяют тонмаппинг целиком, где-то интегрируют в генерацию LUT.

## Chan 2018: оригинал vs реализация Epic (сравнение 2026-12-30)

Оригинальный reference (open-shaders, `package/Shaders/Common/BRDF.hlsli`, `Diffuse_Chan`):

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

Базовая формула в Epic-версии (`BRDF.ush::Diffuse_GGX_Rough`, ветка else) **идентична** —
те же коэффициенты (34.5/-59/24.5, 73.2/-21.2/8.9, 2.2/-0.5, 0.75, 1/18). Epic добавил:

1. `Fb *= RetroReflectivityWeight` — затухание retro-reflection у area lights (защита от артефактов).
2. `Lobe = min(1.0, Lobe)` — кламп лоба: яркие края с normal maps, корректный furnace test.
3. Fast-math варианты (`rcpFast`, `sqrtFast`, `Pow4`/`Pow5`).
4. Умножение на `DiffuseColor` внутри функции (в open-shaders альбедо приносится отдельно).

Решение (обсуждение 2026-12-30): делать обе реализации как отдельные режимы.

Бонус: у Oren-Nayar тоже два варианта:
- Классический ON (Oren-Nayar 1994): в open-shaders (`a = roughness²·0.25`, gamma и C через sin/cos углов).
- Вариант Gotanda 2012: уже в UE (`BRDF.ush::Diffuse_OrenNayar`, упрощённые C1/C2).

## Ссылки

- Chan 2018: «Material Advances in Call of Duty: WWII» (D. Chan), SIGGRAPH 2018 —
  https://advances.realtimerendering.com/s2018/MaterialAdvancesInWWII.pdf
- Reference HLSL (открытые шейдеры COD): https://github.com/alandtse/open-shaders
  (`package/Shaders/Common/BRDF.hlsli`, функция `Diffuse_Chan`)
- AgX-интеграция в UE5 (gists, для референса):
  https://gist.github.com/kulkalkul/76ecfb14f1258eb3d3bce83a39c13802
  https://gist.github.com/nxrighthere/eb208dae8b66dbe452af223f276e46cc
- Oren-Nayar: M. Oren, S. Nayar, «Generalization of the Lambertian Model and Implications for
  Machine Vision» (1994). В движке уже есть вариант Gotanda 2012.
- Не проверено (лид из поиска): инструмент «Engine Shaders Override» — правка тонмаппера/diffuse/specular
  BRDF без source build; стоит посмотреть, что это и надёжно ли.

## Выводы для архитектуры

1. Все три нужных BRDF (Lambert, Oren-Nayar, Chan 2018) **уже есть** в движке → задача не «написать с нуля»,
   а построить переключатель (плюс решение: реализация Chan от Epic или оригинал).
2. Механизм выбора тонмаппера в 5.8 уже есть (enum + настройка PPV + CVar + permutation) →
   AgX добавляется расширением этого механизма, а не заменой пайплайна.
3. **Чистый плагин задачу не покрывает**: из плагина нельзя переопределить engine-шейдеры и расширить
   engine-enum/permutation. Нужна связка: модификации движка (source build есть) + плагин как оболочка
   настроек/UI/команд.
4. Готовый паттерн для diffuse: `r.Material.RoughDiffuse` → define → BRDF (обобщить до N режимов).
   Готовый паттерн для tonemapper: `ETonemappingMethod` + `r.LUT.TonemappingMethod` (расширить enum).