#pragma once

#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogUnrealGraphicsTweaks, Log, All);

namespace UnrealGraphicsTweaks
{
	/** Registers the plugin console commands (UGT.*). */
	void RegisterConsoleCommands();

	/** Unregisters the plugin console commands. */
	void UnregisterConsoleCommands();
}