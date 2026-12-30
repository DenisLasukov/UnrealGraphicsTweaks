#include "UnrealGraphicsTweaksSettings.h"

#include "UObject/UnrealType.h"

UUnrealGraphicsTweaksSettings::UUnrealGraphicsTweaksSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

#if WITH_EDITOR
void UUnrealGraphicsTweaksSettings::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	// Push the changed value into the mirrored CVar (UDeveloperSettings supports enum properties).
	ExportValuesToConsoleVariables(PropertyChangedEvent.Property);
}
#endif