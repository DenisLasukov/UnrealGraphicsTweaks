#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UnrealGraphicsTweaksTypes.h"
#include "UnrealGraphicsTweaksSettings.generated.h"

/**
 * Single standard place for all plugin settings:
 * Project Settings -> Plugins -> Unreal Graphics Tweaks.
 *
 * Properties with meta=(ConsoleVariable="...") are mirrored to CVars:
 * the export to the CVar happens in PostEditChangeProperty via
 * UDeveloperSettings::ExportValuesToConsoleVariables (it supports enum properties).
 */
UCLASS(config = Engine, defaultconfig, meta = (DisplayName = "Unreal Graphics Tweaks"))
class UUnrealGraphicsTweaksSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UUnrealGraphicsTweaksSettings(const FObjectInitializer& ObjectInitializer);

	/** Diffuse BRDF mode. Mirrors r.GraphicsTweaks.DiffuseMode. */
	UPROPERTY(EditAnywhere, config, Category = "Diffuse Lighting",
		meta = (ConsoleVariable = "r.GraphicsTweaks.DiffuseMode",
				ToolTip = "Diffuse BRDF model for Default Lit direct lighting. Phase 1: mirror only, visual effect requires engine patches."))
	EGraphicsTweaksDiffuseMode DiffuseMode = EGraphicsTweaksDiffuseMode::EngineDefault;

	/** Tonemapper method. Mirrors r.GraphicsTweaks.TonemapperMethod. */
	UPROPERTY(EditAnywhere, config, Category = "Tonemapper",
		meta = (ConsoleVariable = "r.GraphicsTweaks.TonemapperMethod",
				ToolTip = "Tonemapper method. Filmic/StandardACES bridge to the engine r.LUT.TonemappingMethod; AgX requires engine patches."))
	EGraphicsTweaksTonemapperMethod TonemapperMethod = EGraphicsTweaksTonemapperMethod::Filmic;

	//~ Begin UDeveloperSettings
	virtual FName GetCategoryName() const override { return FName("Plugins"); }
	virtual FName GetSectionName() const override { return FName("UnrealGraphicsTweaks"); }
	//~ End UDeveloperSettings

#if WITH_EDITOR
	//~ Begin UObject
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
	//~ End UObject
#endif
};