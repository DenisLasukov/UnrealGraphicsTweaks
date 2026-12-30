#include "UnrealGraphicsTweaksSettings.h"

#include "UObject/UnrealType.h"
#include "UnrealGraphicsTweaksCVars.h"

UUnrealGraphicsTweaksSettings::UUnrealGraphicsTweaksSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

#if WITH_EDITOR
void UUnrealGraphicsTweaksSettings::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	// Mirror the changed enum/int value into its CVar (UDeveloperSettings supports these). The
	// CVar is only a mirror / raw-console entry point now; if a prior Console-priority set blocks
	// this export it is harmless because ApplyToShaders below reads the settings object, not the CVar.
	ExportValuesToConsoleVariables(PropertyChangedEvent.Property);

	// Write the current selection into the engine shader files (auto-config), reading THIS settings
	// object (the source of truth). Covers enum changes and the User ASC CDL fields alike.
	UnrealGraphicsTweaks::ApplyToShaders(this);
}
#endif