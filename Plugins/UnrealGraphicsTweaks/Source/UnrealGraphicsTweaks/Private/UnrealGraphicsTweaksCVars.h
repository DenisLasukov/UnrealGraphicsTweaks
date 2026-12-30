#pragma once

#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogUnrealGraphicsTweaks, Log, All);

namespace UnrealGraphicsTweaks
{
	/** Registers the plugin console commands (UGT.*). */
	void RegisterConsoleCommands();

	/** Unregisters the plugin console commands. */
	void UnregisterConsoleCommands();

	/**
	 * Writes the current DiffuseMode / AgX selection into the engine shader files:
	 *   - UGT_DIFFUSE_MODE            in Shaders/Private/ShadingModels.ush
	 *   - UGT_AgXEnabled / AGX_PRESET / UGT_AgxUser*  in Shaders/Private/PostProcessTonemap.usf
	 * Logs the outcome. On a write failure (e.g. no write access to the engine
	 * folder) it warns and prints a manual recipe. Any change requires a shader
	 * recompile ("RecompileShaders Changed") and an editor restart to take effect.
	 */
	void ApplyToShaders();

	/**
	 * Syncs the plugin CVars from the persisted settings. Called at module startup so
	 * the CVars reflect the last saved configuration before any UGT.Apply runs.
	 */
	void SyncCVarsFromSettings();
}