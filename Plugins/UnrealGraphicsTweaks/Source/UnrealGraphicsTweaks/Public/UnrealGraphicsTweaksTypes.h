#pragma once

#include "CoreMinimal.h"
#include "UnrealGraphicsTweaksTypes.generated.h"

/**
 * Diffuse BRDF modes selectable via r.GraphicsTweaks.DiffuseMode
 * and Project Settings -> Plugins -> Unreal Graphics Tweaks.
 *
 * Phase 1 ("hello"): values exist as a settings/CVar mirror only;
 * the actual shader wiring arrives with the engine patch (see RFC 0001).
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
 * Tonemapper methods. Filmic and StandardACES mirror the engine's ETonemappingMethod
 * (bridged through r.LUT.TonemappingMethod); AgX requires the engine patch (phase 1).
 */
UENUM()
enum class EGraphicsTweaksTonemapperMethod : uint8
{
	Filmic		 UMETA(DisplayName = "Filmic"),
	StandardACES UMETA(DisplayName = "Standard ACES"),
	AgX			 UMETA(DisplayName = "AgX (requires engine patch)"),
};