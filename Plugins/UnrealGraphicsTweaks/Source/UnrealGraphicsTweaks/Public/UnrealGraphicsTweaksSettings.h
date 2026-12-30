#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UnrealGraphicsTweaksTypes.h"
#include "UnrealGraphicsTweaksSettings.generated.h"

/**
 * Single standard place for all plugin settings:
 * Project Settings -> Plugins -> Unreal Graphics Tweaks.
 *
 * Changes are written into the engine shader files by the plugin (auto-config);
 * a shader recompile ("RecompileShaders Changed") plus an editor restart is required
 * for them to take effect. Enum/int properties with meta=(ConsoleVariable="...") are
 * also mirrored to the plugin CVars (r.GraphicsTweaks.*).
 */
UCLASS(config = Engine, defaultconfig, meta = (DisplayName = "Unreal Graphics Tweaks"))
class UUnrealGraphicsTweaksSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UUnrealGraphicsTweaksSettings(const FObjectInitializer& ObjectInitializer);

	/** Diffuse BRDF mode. Written to UGT_DIFFUSE_MODE (ShadingModels.ush). Mirrors r.GraphicsTweaks.DiffuseMode. */
	UPROPERTY(EditAnywhere, config, Category = "Diffuse Lighting",
		meta = (ConsoleVariable = "r.GraphicsTweaks.DiffuseMode",
				ToolTip = "Diffuse BRDF model for Default Lit direct lighting. The plugin writes it into the engine shaders; requires a shader recompile + editor restart."))
	EGraphicsTweaksDiffuseMode DiffuseMode = EGraphicsTweaksDiffuseMode::EngineDefault;

	/** Enables the AgX tonemapper. Written to UGT_AgXEnabled (PostProcessTonemap.usf). Mirrors r.GraphicsTweaks.AgXEnabled. */
	UPROPERTY(EditAnywhere, config, Category = "AgX Tonemapper",
		meta = (ConsoleVariable = "r.GraphicsTweaks.AgXEnabled",
				ToolTip = "Enable the AgX view transform. It replaces the grading-LUT lookup (PPV color grading is bypassed while active) and expects Working Color Space = sRGB / Rec709. Requires a shader recompile + editor restart."))
	bool AgXEnabled = false;

	/** AgX look preset. Written to AGX_PRESET (PostProcessTonemap.usf). Mirrors r.GraphicsTweaks.AgXPreset. */
	UPROPERTY(EditAnywhere, config, Category = "AgX Tonemapper",
		meta = (ConsoleVariable = "r.GraphicsTweaks.AgXPreset",
				ToolTip = "AgX look preset. 'User' uses the custom ASC CDL fields below. Requires a shader recompile + editor restart."))
	EGraphicsTweaksAgXPreset AgXPreset = EGraphicsTweaksAgXPreset::Default;

	/** User preset: ASC CDL slope (used only when AgX Preset = User). */
	UPROPERTY(EditAnywhere, config, Category = "AgX Tonemapper",
		meta = (ToolTip = "ASC CDL slope for the User preset (only used when AgX Preset = User)."))
	FVector AgXUserSlope = FVector(1.0, 1.0, 1.0);

	/** User preset: ASC CDL offset (used only when AgX Preset = User). */
	UPROPERTY(EditAnywhere, config, Category = "AgX Tonemapper",
		meta = (ToolTip = "ASC CDL offset for the User preset (only used when AgX Preset = User)."))
	FVector AgXUserOffset = FVector::ZeroVector;

	/** User preset: ASC CDL power (used only when AgX Preset = User). */
	UPROPERTY(EditAnywhere, config, Category = "AgX Tonemapper",
		meta = (ToolTip = "ASC CDL power for the User preset (only used when AgX Preset = User)."))
	FVector AgXUserPower = FVector(1.0, 1.0, 1.0);

	/** User preset: ASC CDL saturation (used only when AgX Preset = User). */
	UPROPERTY(EditAnywhere, config, Category = "AgX Tonemapper",
		meta = (ToolTip = "ASC CDL saturation for the User preset (only used when AgX Preset = User)."))
	float AgXUserSat = 1.0;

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