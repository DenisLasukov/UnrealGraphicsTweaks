#include "UnrealGraphicsTweaksCVars.h"

#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/EnumProperty.h"
#include "UObject/UnrealType.h"
#include "UnrealGraphicsTweaksTypes.h"
#include "UnrealGraphicsTweaksSettings.h"

#if WITH_EDITOR
#include "Engine/Engine.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#endif

DEFINE_LOG_CATEGORY(LogUnrealGraphicsTweaks);

namespace
{
	TAutoConsoleVariable<int32> CVarGraphicsTweaksDiffuseMode(
		TEXT("r.GraphicsTweaks.DiffuseMode"),
		0,
		TEXT("Diffuse BRDF mode (UnrealGraphicsTweaks).\n")
		TEXT(" 0=EngineDefault 1=Lambert 2=Burley 3=OrenNayar 4=OrenNayarGotanda2012 5=Gotanda2014 6=EON2025 7=Chan2018 8=Chan2018Practical\n")
		TEXT("State mirror. The plugin writes it to UGT_DIFFUSE_MODE in ShadingModels.ush (UGT.Apply / Project Settings). Requires the engine patch + shader recompile + editor restart."),
		ECVF_Default);

	TAutoConsoleVariable<int32> CVarGraphicsTweaksAgXEnabled(
		TEXT("r.GraphicsTweaks.AgXEnabled"),
		0,
		TEXT("AgX tonemapper enabled (UnrealGraphicsTweaks): 0=off (engine Filmic/ACES), 1=on.\n")
		TEXT("State mirror; written to UGT_AgXEnabled in PostProcessTonemap.usf. AgX expects Working Color Space = sRGB/Rec709 and bypasses PPV grading while active."),
		ECVF_Default);

	TAutoConsoleVariable<int32> CVarGraphicsTweaksAgXPreset(
		TEXT("r.GraphicsTweaks.AgXPreset"),
		0,
		TEXT("AgX look preset (UnrealGraphicsTweaks): 0=Default 1=Golden 2=Punchy 3=TealOrange 4=Vintage 5=HighContrast 6=User.\n")
		TEXT("State mirror; written to AGX_PRESET in PostProcessTonemap.usf. Preset 6 (User) uses the ASC CDL fields from Project Settings."),
		ECVF_Default);

	FString DiffuseModeName(int32 Value)
	{
		return StaticEnum<EGraphicsTweaksDiffuseMode>()->GetNameStringByValue(Value);
	}

	FString AgXPresetName(int32 Value)
	{
		return StaticEnum<EGraphicsTweaksAgXPreset>()->GetNameStringByValue(Value);
	}

	// Replaces the value part of a "#define <Name> <value>" line in-place, preserving
	// the rest of the file (including CRLF line endings). Returns false if not found.
	bool UGTReplaceDefineValue(FString& Content, const TCHAR* DefineName, const FString& NewValue)
	{
		const FString SearchPrefix = FString::Printf(TEXT("#define %s"), DefineName);
		const int32 Idx = Content.Find(SearchPrefix);
		if (Idx == INDEX_NONE)
		{
			return false;
		}

		int32 ValueStart = Idx + SearchPrefix.Len();
		while (ValueStart < Content.Len() && (Content[ValueStart] == TEXT(' ') || Content[ValueStart] == TEXT('\t')))
		{
			ValueStart++;
		}

		// Locate the end of the define line (CRLF or LF).
		const FString Rest = Content.RightChop(ValueStart);
		const int32 CrlfIdx = Rest.Find(TEXT("\r\n"));
		const int32 LnIdx = Rest.Find(TEXT("\n"));
		int32 LineEnd;
		if (CrlfIdx != INDEX_NONE && (LnIdx == INDEX_NONE || CrlfIdx <= LnIdx))
		{
			LineEnd = ValueStart + CrlfIdx;
		}
		else if (LnIdx != INDEX_NONE)
		{
			LineEnd = ValueStart + LnIdx;
		}
		else
		{
			LineEnd = Content.Len();
		}

		Content = Content.Left(ValueStart) + NewValue + Content.Mid(LineEnd);
		return true;
	}

#if WITH_EDITOR
	// Triggers the engine's "RecompileShaders Changed": recompiles shaders whose source
	// changed since the last compilation, i.e. applies the settings we just wrote.
	void UGTRecompileShaders()
	{
#if !UE_BUILD_SHIPPING
		if (GEngine)
		{
			GEngine->HandleRecompileShadersCommand(TEXT("Changed"), *GLog);
		}
#endif
	}

	// Shows an editor toast notification (bottom-right corner). With bShowRecompileButton,
	// adds a "Recompile Shaders" button that applies the written settings right away.
	void UGTShowNotification(const FString& MainText, const FString& SubText, bool bShowRecompileButton = false)
	{
		FNotificationInfo Info(FText::FromString(MainText));
		if (!SubText.IsEmpty())
		{
			Info.SubText = FText::FromString(SubText);
		}
		Info.ExpireDuration = bShowRecompileButton ? 20.0f : 10.0f;
		Info.bUseThrobber = false;
		Info.bUseSuccessFailIcons = false;
		if (bShowRecompileButton)
		{
			Info.ButtonDetails.Add(FNotificationButtonInfo(
				FText::FromString(TEXT("Recompile Shaders")),
				FText::FromString(TEXT("Recompiles the shaders we just changed and applies the new settings now.")),
				FSimpleDelegate::CreateStatic(&UGTRecompileShaders),
				SNotificationItem::CS_None));
		}
		FSlateNotificationManager::Get().AddNotification(Info);
	}
#endif

	void UGTDump()
	{
		// Read the settings object (source of truth) rather than the CVars: the CVar mirror can
		// lag behind when a higher-priority (Console) set blocks the Project Setting export.
		const UUnrealGraphicsTweaksSettings* Settings = GetDefault<UUnrealGraphicsTweaksSettings>();
		const int32 DiffuseMode = Settings ? static_cast<int32>(Settings->DiffuseMode) : 0;
		const int32 AgXEnabled = (Settings && Settings->AgXEnabled) ? 1 : 0;
		const int32 AgXPreset = Settings ? static_cast<int32>(Settings->AgXPreset) : 0;

		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("=== UnrealGraphicsTweaks state ==="));
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("r.GraphicsTweaks.DiffuseMode = %d (%s)"), DiffuseMode, *DiffuseModeName(DiffuseMode));
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("r.GraphicsTweaks.AgXEnabled  = %d"), AgXEnabled);
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("r.GraphicsTweaks.AgXPreset   = %d (%s)"), AgXPreset, *AgXPresetName(AgXPreset));
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("Run UGT.Apply to write these into the engine shaders, or use Project Settings -> Plugins -> Unreal Graphics Tweaks."));
	}

	void UGTApply()
	{
		UnrealGraphicsTweaks::ApplyToShaders();
	}

	void UGTSetDiffuseMode(const TArray<FString>& Args)
	{
		if (Args.Num() != 1)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("Usage: UGT.SetDiffuseMode <0-8>"));
			return;
		}
		const int32 Value = FCString::Atoi(*Args[0]);
		const int32 MaxValue = static_cast<int32>(EGraphicsTweaksDiffuseMode::Chan2018Practical);
		if (Value < 0 || Value > MaxValue)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("UGT.SetDiffuseMode: value out of range 0..%d"), MaxValue);
			return;
		}
		// Update the settings object (source of truth) FIRST, then mirror the CVar. Because the
		// settings already hold the new value when the CVar is set, the change callback's
		// value-comparison guard sees settings==CVar and stays a no-op (no double apply).
		UUnrealGraphicsTweaksSettings* Settings = GetMutableDefault<UUnrealGraphicsTweaksSettings>();
		if (Settings)
		{
			Settings->DiffuseMode = static_cast<EGraphicsTweaksDiffuseMode>(Value);
		}
		CVarGraphicsTweaksDiffuseMode.AsVariable()->Set(Value, ECVF_SetByConsole);
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("r.GraphicsTweaks.DiffuseMode = %d (%s)"), Value, *DiffuseModeName(Value));
		UnrealGraphicsTweaks::ApplyToShaders(Settings);
	}

	void UGTSetAgXEnabled(const TArray<FString>& Args)
	{
		if (Args.Num() != 1)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("Usage: UGT.SetAgXEnabled <0|1>"));
			return;
		}
		const int32 Value = FCString::Atoi(*Args[0]) != 0 ? 1 : 0;
		UUnrealGraphicsTweaksSettings* Settings = GetMutableDefault<UUnrealGraphicsTweaksSettings>();
		if (Settings)
		{
			Settings->AgXEnabled = Value != 0;
		}
		CVarGraphicsTweaksAgXEnabled.AsVariable()->Set(Value, ECVF_SetByConsole);
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("r.GraphicsTweaks.AgXEnabled = %d"), Value);
		UnrealGraphicsTweaks::ApplyToShaders(Settings);
	}

	void UGTSetAgXPreset(const TArray<FString>& Args)
	{
		if (Args.Num() != 1)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("Usage: UGT.SetAgXPreset <0-6>"));
			return;
		}
		const int32 Value = FCString::Atoi(*Args[0]);
		const int32 MaxValue = static_cast<int32>(EGraphicsTweaksAgXPreset::User);
		if (Value < 0 || Value > MaxValue)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("UGT.SetAgXPreset: value out of range 0..%d"), MaxValue);
			return;
		}
		UUnrealGraphicsTweaksSettings* Settings = GetMutableDefault<UUnrealGraphicsTweaksSettings>();
		if (Settings)
		{
			Settings->AgXPreset = static_cast<EGraphicsTweaksAgXPreset>(Value);
		}
		CVarGraphicsTweaksAgXPreset.AsVariable()->Set(Value, ECVF_SetByConsole);
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("r.GraphicsTweaks.AgXPreset = %d (%s)"), Value, *AgXPresetName(Value));
		UnrealGraphicsTweaks::ApplyToShaders(Settings);
	}

	// --- r.GraphicsTweaks.* change callbacks -------------------------------------------------
	// A raw console "r.GraphicsTweaks.<Prop> <value>" set (Console priority) is mirrored back
	// into the settings object (the source of truth) and applied to the shaders, so the raw CVar
	// becomes a first-class way to change the setting without breaking the Project Settings UI.
	// Guarded by a value comparison: the console manager invokes the callback even when the value
	// is unchanged, and the mirror-only sets from ExportValues / SyncCVarsFromSettings / the
	// UGT.* commands (which already applied) must stay no-ops. The callback never sets another
	// CVar (that could loop) and always runs on the game thread, so file I/O + the toast are safe.
	void UGTOnDiffuseModeChanged(IConsoleVariable* CVar)
	{
		const int32 NewValue = CVar->GetInt();
		UUnrealGraphicsTweaksSettings* Settings = GetMutableDefault<UUnrealGraphicsTweaksSettings>();
		if (!Settings || static_cast<int32>(Settings->DiffuseMode) == NewValue)
		{
			return;
		}
		Settings->DiffuseMode = static_cast<EGraphicsTweaksDiffuseMode>(NewValue);
		UnrealGraphicsTweaks::ApplyToShaders(Settings);
	}

	void UGTOnAgXEnabledChanged(IConsoleVariable* CVar)
	{
		const int32 NewValue = CVar->GetInt() != 0 ? 1 : 0;
		UUnrealGraphicsTweaksSettings* Settings = GetMutableDefault<UUnrealGraphicsTweaksSettings>();
		if (!Settings || (Settings->AgXEnabled ? 1 : 0) == NewValue)
		{
			return;
		}
		Settings->AgXEnabled = NewValue != 0;
		UnrealGraphicsTweaks::ApplyToShaders(Settings);
	}

	void UGTOnAgXPresetChanged(IConsoleVariable* CVar)
	{
		const int32 NewValue = CVar->GetInt();
		UUnrealGraphicsTweaksSettings* Settings = GetMutableDefault<UUnrealGraphicsTweaksSettings>();
		if (!Settings || static_cast<int32>(Settings->AgXPreset) == NewValue)
		{
			return;
		}
		Settings->AgXPreset = static_cast<EGraphicsTweaksAgXPreset>(NewValue);
		UnrealGraphicsTweaks::ApplyToShaders(Settings);
	}
}

namespace UnrealGraphicsTweaks
{
	void SyncCVarsFromSettings()
	{
		const UUnrealGraphicsTweaksSettings* Settings = GetDefault<UUnrealGraphicsTweaksSettings>();
		if (!Settings)
		{
			return;
		}
		// The CVars are now only a mirror / raw-console entry point: ApplyToShaders reads the
		// settings object, so the CVar SetBy priority no longer gates writes. Seed the mirror from
		// the persisted settings at startup (this runs before the change callbacks are registered,
		// so no callback fires here).
		CVarGraphicsTweaksDiffuseMode.AsVariable()->Set(static_cast<int32>(Settings->DiffuseMode), ECVF_SetByProjectSetting);
		CVarGraphicsTweaksAgXEnabled.AsVariable()->Set(Settings->AgXEnabled ? 1 : 0, ECVF_SetByProjectSetting);
		CVarGraphicsTweaksAgXPreset.AsVariable()->Set(static_cast<int32>(Settings->AgXPreset), ECVF_SetByProjectSetting);
	}

	void ApplyToShaders(const UUnrealGraphicsTweaksSettings* InSettings)
	{
		// The settings object is the source of truth, NOT the CVars. A raw console
		// "r.GraphicsTweaks.* <value>" set raises the CVar SetBy priority to Console, after which
		// the settings UI's Project Setting exports are silently ignored at the CVar level
		// (NewSetBy >= CurrentSetBy required). Reading the settings object here means a write
		// always reflects the latest selection no matter who changed what. InSettings may be
		// null (then the settings CDO is used).
		const UUnrealGraphicsTweaksSettings* Settings = InSettings ? InSettings : GetDefault<UUnrealGraphicsTweaksSettings>();

		const int32 DiffuseMode = Settings ? static_cast<int32>(Settings->DiffuseMode) : 0;
		const int32 AgXEnabled = (Settings && Settings->AgXEnabled) ? 1 : 0;
		const int32 AgXPreset = Settings ? static_cast<int32>(Settings->AgXPreset) : 0;

		const FString EngineDir = FPaths::EngineDir();
		const FString ShadingModelsPath = FPaths::Combine(EngineDir, TEXT("Shaders/Private/ShadingModels.ush"));
		const FString PostProcessTonemapPath = FPaths::Combine(EngineDir, TEXT("Shaders/Private/PostProcessTonemap.usf"));

		bool bWroteSomething = false;
		bool bWriteFailed = false;
		bool bShadingModelsFound = false;
		bool bTonemapFound = false;

		// --- ShadingModels.ush : UGT_DIFFUSE_MODE ---
		{
			FString Content;
			if (FFileHelper::LoadFileToString(Content, *ShadingModelsPath) && Content.Contains(TEXT("UGT_DIFFUSE_MODE")))
			{
				bShadingModelsFound = true;
				if (UGTReplaceDefineValue(Content, TEXT("UGT_DIFFUSE_MODE"), FString::FromInt(DiffuseMode)))
				{
					if (FFileHelper::SaveStringToFile(Content, *ShadingModelsPath))
					{
						bWroteSomething = true;
						UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("Wrote UGT_DIFFUSE_MODE=%d to ShadingModels.ush"), DiffuseMode);
					}
					else
					{
						bWriteFailed = true;
						UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("Could not write %s (no write access to the engine folder?). Set manually: #define UGT_DIFFUSE_MODE %d"), *ShadingModelsPath, DiffuseMode);
					}
				}
			}
		}

		// --- PostProcessTonemap.usf : AgX config ---
		{
			FString Content;
			if (FFileHelper::LoadFileToString(Content, *PostProcessTonemapPath) && Content.Contains(TEXT("UGT_AgXEnabled")))
			{
				bTonemapFound = true;
				UGTReplaceDefineValue(Content, TEXT("UGT_AgXEnabled"), FString::FromInt(AgXEnabled));
				UGTReplaceDefineValue(Content, TEXT("AGX_PRESET"), FString::FromInt(AgXPreset));
				if (Settings)
				{
					UGTReplaceDefineValue(Content, TEXT("UGT_AgxUserSlope"), *FString::Printf(TEXT("float3(%g, %g, %g)"), Settings->AgXUserSlope.X, Settings->AgXUserSlope.Y, Settings->AgXUserSlope.Z));
					UGTReplaceDefineValue(Content, TEXT("UGT_AgxUserOffset"), *FString::Printf(TEXT("float3(%g, %g, %g)"), Settings->AgXUserOffset.X, Settings->AgXUserOffset.Y, Settings->AgXUserOffset.Z));
					UGTReplaceDefineValue(Content, TEXT("UGT_AgxUserPower"), *FString::Printf(TEXT("float3(%g, %g, %g)"), Settings->AgXUserPower.X, Settings->AgXUserPower.Y, Settings->AgXUserPower.Z));
					UGTReplaceDefineValue(Content, TEXT("UGT_AgxUserSat"), *FString::Printf(TEXT("%g"), Settings->AgXUserSat));
				}
				if (FFileHelper::SaveStringToFile(Content, *PostProcessTonemapPath))
				{
					bWroteSomething = true;
					UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("Wrote AgX config to PostProcessTonemap.usf (AgXEnabled=%d, Preset=%d)"), AgXEnabled, AgXPreset);
				}
				else
				{
					bWriteFailed = true;
					UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("Could not write %s (no write access to the engine folder?). Set manually: UGT_AgXEnabled=%d, AGX_PRESET=%d"), *PostProcessTonemapPath, AgXEnabled, AgXPreset);
				}
			}
		}

		// --- Warnings / guidance ---
		if (!bShadingModelsFound || !bTonemapFound)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("Engine shaders lack the UnrealGraphicsTweaks config blocks. Apply the engine patch first: Scripts\\Apply-EnginePatch.ps1"));
		}
		if (AgXEnabled != 0)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("AgX is enabled: it expects Working Color Space = sRGB / Rec709 (check Project Settings if colors look wrong) and bypasses PPV color grading while active."));
		}
		if (bWroteSomething && !bWriteFailed)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("Shader config updated. Run \"RecompileShaders Changed\" in the console, then RESTART THE EDITOR for changes to take effect."));
		}

#if WITH_EDITOR
		// Editor toast (bottom-right) so the user immediately sees what changed and what to do next.
		if (bWriteFailed)
		{
			UGTShowNotification(
				TEXT("UnrealGraphicsTweaks: could not write shader settings"),
				TEXT("No write access to the engine shader files. See the Output Log for the manual recipe."));
		}
		else if (!bShadingModelsFound || !bTonemapFound)
		{
			UGTShowNotification(
				TEXT("UnrealGraphicsTweaks: engine patch is missing"),
				TEXT("The engine shaders lack the UnrealGraphicsTweaks config. Apply the engine patch first (Scripts\\Apply-EnginePatch.ps1)."));
		}
		else if (bWroteSomething)
		{
			const FString AgXDesc = (AgXEnabled != 0)
				? FString::Printf(TEXT("AgX: %s"), *AgXPresetName(AgXPreset))
				: FString(TEXT("AgX: off"));
			UGTShowNotification(
				FString::Printf(TEXT("UnrealGraphicsTweaks: settings updated (Diffuse: %s, %s)"), *DiffuseModeName(DiffuseMode), *AgXDesc),
				TEXT("Press 'Recompile Shaders' to apply now, or restart the editor to apply on startup."),
				/*bShowRecompileButton=*/ true);
		}
#endif
	}

	void RegisterConsoleCommands()
	{
		IConsoleManager& ConsoleManager = IConsoleManager::Get();

		ConsoleManager.RegisterConsoleCommand(
			TEXT("UGT.Dump"),
			TEXT("Prints the current UnrealGraphicsTweaks state (CVars)."),
			FConsoleCommandDelegate::CreateStatic(&UGTDump),
			ECVF_Default);

		ConsoleManager.RegisterConsoleCommand(
			TEXT("UGT.Apply"),
			TEXT("Writes the current UnrealGraphicsTweaks settings into the engine shaders (then recompile shaders + restart the editor)."),
			FConsoleCommandDelegate::CreateStatic(&UGTApply),
			ECVF_Default);

		ConsoleManager.RegisterConsoleCommand(
			TEXT("UGT.SetDiffuseMode"),
			TEXT("Usage: UGT.SetDiffuseMode <0-8>. Sets the diffuse BRDF mode and writes it into the engine shaders."),
			FConsoleCommandWithArgsDelegate::CreateStatic(&UGTSetDiffuseMode),
			ECVF_Default);

		ConsoleManager.RegisterConsoleCommand(
			TEXT("UGT.SetAgXEnabled"),
			TEXT("Usage: UGT.SetAgXEnabled <0|1>. Enables/disables AgX and writes it into the engine shaders."),
			FConsoleCommandWithArgsDelegate::CreateStatic(&UGTSetAgXEnabled),
			ECVF_Default);

		ConsoleManager.RegisterConsoleCommand(
			TEXT("UGT.SetAgXPreset"),
			TEXT("Usage: UGT.SetAgXPreset <0-6>. Sets the AgX look preset and writes it into the engine shaders."),
			FConsoleCommandWithArgsDelegate::CreateStatic(&UGTSetAgXPreset),
			ECVF_Default);

		// Mirror raw console "r.GraphicsTweaks.*" changes back into the settings object + shaders.
		CVarGraphicsTweaksDiffuseMode.AsVariable()->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&UGTOnDiffuseModeChanged));
		CVarGraphicsTweaksAgXEnabled.AsVariable()->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&UGTOnAgXEnabledChanged));
		CVarGraphicsTweaksAgXPreset.AsVariable()->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&UGTOnAgXPresetChanged));
	}

	void UnregisterConsoleCommands()
	{
		IConsoleManager& ConsoleManager = IConsoleManager::Get();
		ConsoleManager.UnregisterConsoleObject(TEXT("UGT.Dump"));
		ConsoleManager.UnregisterConsoleObject(TEXT("UGT.Apply"));
		ConsoleManager.UnregisterConsoleObject(TEXT("UGT.SetDiffuseMode"));
		ConsoleManager.UnregisterConsoleObject(TEXT("UGT.SetAgXEnabled"));
		ConsoleManager.UnregisterConsoleObject(TEXT("UGT.SetAgXPreset"));

		CVarGraphicsTweaksDiffuseMode.AsVariable()->ClearOnChangedCallback();
		CVarGraphicsTweaksAgXEnabled.AsVariable()->ClearOnChangedCallback();
		CVarGraphicsTweaksAgXPreset.AsVariable()->ClearOnChangedCallback();
	}
}