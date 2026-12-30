#pragma once

#include "CoreMinimal.h"

class UUnrealGraphicsTweaksSettings;

DECLARE_LOG_CATEGORY_EXTERN(LogUnrealGraphicsTweaks, Log, All);

namespace UnrealGraphicsTweaks
{
	/** Registers the plugin console commands (UGT.*) and the r.GraphicsTweaks.* change callbacks. */
	void RegisterConsoleCommands();

	/** Unregisters the plugin console commands and the r.GraphicsTweaks.* change callbacks. */
	void UnregisterConsoleCommands();

	/**
	 * Writes the current DiffuseMode / AgX selection into the engine shader files:
	 *   - UGT_DIFFUSE_MODE            in Shaders/Private/ShadingModels.ush
	 *   - UGT_AgXEnabled / AGX_PRESET / UGT_AgxUser*  in Shaders/Private/PostProcessTonemap.usf
	 * The values are read from InSettings (the settings CDO is used when null) rather than
	 * from the CVars, so the console-variable SetBy priority can never block a write.
	 * Logs the outcome. On a write failure (e.g. no write access to the engine
	 * folder) it warns and prints a manual recipe. Any change requires a shader
	 * recompile ("RecompileShaders Changed") and an editor restart to take effect.
	 */
	void ApplyToShaders(const UUnrealGraphicsTweaksSettings* InSettings = nullptr);

	/**
	 * Syncs the plugin CVars from the persisted settings. Called at module startup so
	 * the CVars reflect the last saved configuration before any UGT.Apply runs.
	 */
	void SyncCVarsFromSettings();
}