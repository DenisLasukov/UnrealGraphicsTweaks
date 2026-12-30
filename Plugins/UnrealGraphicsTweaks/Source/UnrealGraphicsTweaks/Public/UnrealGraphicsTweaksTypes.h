#pragma once

#include "CoreMinimal.h"
#include "UnrealGraphicsTweaksTypes.generated.h"

/**
 * Diffuse BRDF modes for the Default Lit shading model.
 *
 * The plugin writes the selected value to UGT_DIFFUSE_MODE in the engine's
 * ShadingModels.ush (auto-config); it takes effect after a shader recompile and
 * an editor restart. Values match the shader dispatcher (0-8).
 */
UENUM()
enum class EGraphicsTweaksDiffuseMode : uint8
{
	EngineDefault		 UMETA(DisplayName = "Engine Default"),
	Lambert				 UMETA(DisplayName = "Lambert"),
	Burley				 UMETA(DisplayName = "Burley (Disney 2012)"),
	OrenNayar			 UMETA(DisplayName = "Oren-Nayar (1994)"),
	OrenNayarGotanda2012 UMETA(DisplayName = "Oren-Nayar (Gotanda 2012)"),
	Gotanda2014		 UMETA(DisplayName = "Gotanda (2014)"),
	EON2025			 UMETA(DisplayName = "EON (2025)"),
	Chan2018			 UMETA(DisplayName = "Chan (2018, original)"),
	Chan2018Practical	 UMETA(DisplayName = "Chan (2018, practical)"),
};

/**
 * AgX look presets. Written to AGX_PRESET in the engine's PostProcessTonemap.usf
 * (auto-config); values match the shader's #if AGX_PRESET branches (0-6).
 *
 * Note: while AgX is enabled it replaces the grading-LUT lookup, so PPV color
 * grading is bypassed. AgX expects Working Color Space = sRGB / Rec709.
 */
UENUM()
enum class EGraphicsTweaksAgXPreset : uint8
{
	Default		UMETA(DisplayName = "Default"),
	Golden		UMETA(DisplayName = "Golden"),
	Punchy		UMETA(DisplayName = "Punchy"),
	TealOrange	UMETA(DisplayName = "Teal & Orange"),
	Vintage		UMETA(DisplayName = "Vintage"),
	HighContrast	UMETA(DisplayName = "High Contrast / Noir"),
	User		UMETA(DisplayName = "User (custom ASC CDL)"),
};