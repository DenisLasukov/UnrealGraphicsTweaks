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

	// Mirror the changed enum/int value into its CVar (UDeveloperSettings supports these).
	ExportValuesToConsoleVariables(PropertyChangedEvent.Property);

	// Write the current selection into the engine shader files (auto-config). This covers
	// enum changes (via the CVars) and the User ASC CDL fields (settings-only) alike.
	UnrealGraphicsTweaks::ApplyToShaders();
}
#endif