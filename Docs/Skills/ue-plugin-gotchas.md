# UE plugin development gotchas (2026-12-30)

## Purpose

When creating a UE plugin in this repo and building it from the test project.

## Minimum

Plugin layout (Runtime module):

- `Plugins/<Name>/<Name>.uplugin` — descriptor (Modules, Category, EngineVersion).
- `Source/<Name>/<Name>.build.cs` — module rules (dependencies: Core, CoreUObject, Engine, DeveloperSettings...).
- `Public/` + `Private/` — headers/sources; UCLASS/UENUM headers include `<Header>.generated.h`.
- Enable in the project `.uproject`: `{"Name": "<Name>", "Enabled": true}`.
- Build: `Engine\Build\BatchFiles\Build.bat <Project>Editor Win64 Development -Project=<path>.uproject -WaitMutex`.

Settings in one place (Project Settings -> Plugins -> <DisplayName>):

- `UDeveloperSettings` subclass with `UCLASS(config = Engine, defaultconfig, meta = (DisplayName = "..."))`.
- `GetCategoryName()` -> `FName("Plugins")`; `GetSectionName()` -> section name.
- Property: `UPROPERTY(EditAnywhere, config, meta = (ConsoleVariable = "r.xxx"))` — mirrored to a CVar.
- The base `PostEditChangeProperty` only broadcasts a delegate — call
  `ExportValuesToConsoleVariables(PropertyChangedEvent.Property)` yourself (it supports enum
  properties: enum -> int32 CVar).

## Gotchas

1. UE discovers project plugins only in `<Project>/Plugins`. A plugin at the repo root is
   invisible to `TestProject` -> "Unable to find plugin". Fix: junction
   `TestProject\Plugins -> ..\Plugins` (gitignored).
2. `TAutoConsoleVariable<T>` has no `SetValue` — set via `CVar.AsVariable()->Set(Value, ECVF_SetByConsole)`.
3. Command unregistration is `IConsoleManager::UnregisterConsoleObject(Name)`,
   not `UnregisterConsoleCommand`.
4. `FPropertyChangedEvent` lives in `UObject/UnrealType.h` (there is no `UObject/NotificationInfo.h`).
5. `UEnum::GetNameStringByValue` / `StaticEnum<T>()` — include `UObject/Class.h`
   (+ `UObject/EnumProperty.h`); there is no `UObject/Enum.h`.
6. Settings -> CVar works via PostEditChangeProperty; CVar -> settings (console set) does not
   refresh the Project Settings UI until reload — accepted limitation for the hello phase.
7. After changing the `.uproject` or adding modules, rebuild via Build.bat (or the editor prompt)
   and restart the editor.

## Links

- `Plugins/UnrealGraphicsTweaks/` — the plugin itself.
- `Docs/rfc/0001-plugin-design.md`, `Docs/adr/0001-engine-patch-strategy.md`.
- Engine API: `Engine/Source/Runtime/DeveloperSettings/Private/Engine/DeveloperSettings.cpp`
  (ExportValuesToConsoleVariables), `Engine/Source/Runtime/Core/Public/HAL/IConsoleManager.h`.