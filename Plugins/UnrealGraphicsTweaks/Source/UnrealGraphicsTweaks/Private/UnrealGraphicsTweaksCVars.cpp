#include "UnrealGraphicsTweaksCVars.h"

#include "HAL/IConsoleManager.h"
#include "UObject/Class.h"
#include "UObject/EnumProperty.h"
#include "UnrealGraphicsTweaksTypes.h"

DEFINE_LOG_CATEGORY(LogUnrealGraphicsTweaks);

namespace
{
	TAutoConsoleVariable<int32> CVarGraphicsTweaksDiffuseMode(
		TEXT("r.GraphicsTweaks.DiffuseMode"),
		0,
		TEXT("Diffuse BRDF mode (UnrealGraphicsTweaks).\n")
		TEXT(" 0=EngineDefault 1=Lambert 2=Burley 3=OrenNayar 4=OrenNayarGotanda2012 5=Gotanda2014 6=EON2025 7=Chan2018 8=Chan2018Practical\n")
		TEXT("Phase 1: settings/CVar mirror only; visual effect requires engine patches (see RFC 0001)."),
		ECVF_Default);

	TAutoConsoleVariable<int32> CVarGraphicsTweaksTonemapperMethod(
		TEXT("r.GraphicsTweaks.TonemapperMethod"),
		0,
		TEXT("Tonemapper method (UnrealGraphicsTweaks): 0=Filmic 1=StandardACES 2=AgX.\n")
		TEXT("Filmic/StandardACES bridge to the engine r.LUT.TonemappingMethod; AgX requires engine patches."),
		ECVF_Default);

	FString DiffuseModeName(int32 Value)
	{
		return StaticEnum<EGraphicsTweaksDiffuseMode>()->GetNameStringByValue(Value);
	}

	FString TonemapperMethodName(int32 Value)
	{
		return StaticEnum<EGraphicsTweaksTonemapperMethod>()->GetNameStringByValue(Value);
	}

	void UGTDump()
	{
		const int32 DiffuseMode = CVarGraphicsTweaksDiffuseMode.GetValueOnAnyThread();
		const int32 Tonemapper = CVarGraphicsTweaksTonemapperMethod.GetValueOnAnyThread();

		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("=== UnrealGraphicsTweaks state ==="));
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("r.GraphicsTweaks.DiffuseMode      = %d (%s)"),
			DiffuseMode, *DiffuseModeName(DiffuseMode));
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("r.GraphicsTweaks.TonemapperMethod = %d (%s)"),
			Tonemapper, *TonemapperMethodName(Tonemapper));

		const IConsoleVariable* LutCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LUT.TonemappingMethod"));
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("Engine r.LUT.TonemappingMethod    = %s (bridge comes with phase 1)"),
			LutCVar ? *LutCVar->GetString() : TEXT("<not found>"));
	}

	void UGTSetDiffuseMode(const TArray<FString>& Args)
	{
		if (Args.Num() != 1)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("Usage: UGT.SetDiffuseMode <0-8> (see r.GraphicsTweaks.DiffuseMode help)"));
			return;
		}

		const int32 Value = FCString::Atoi(*Args[0]);
		const int32 MaxValue = static_cast<int32>(EGraphicsTweaksDiffuseMode::Chan2018Practical);
		if (Value < 0 || Value > MaxValue)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("UGT.SetDiffuseMode: value out of range 0..%d"), MaxValue);
			return;
		}

		CVarGraphicsTweaksDiffuseMode.AsVariable()->Set(Value, ECVF_SetByConsole);
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("r.GraphicsTweaks.DiffuseMode = %d (%s)"), Value, *DiffuseModeName(Value));
	}

	void UGTSetTonemapperMethod(const TArray<FString>& Args)
	{
		if (Args.Num() != 1)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("Usage: UGT.SetTonemapperMethod <0-2> (see r.GraphicsTweaks.TonemapperMethod help)"));
			return;
		}

		const int32 Value = FCString::Atoi(*Args[0]);
		const int32 MaxValue = static_cast<int32>(EGraphicsTweaksTonemapperMethod::AgX);
		if (Value < 0 || Value > MaxValue)
		{
			UE_LOG(LogUnrealGraphicsTweaks, Warning, TEXT("UGT.SetTonemapperMethod: value out of range 0..%d"), MaxValue);
			return;
		}

		CVarGraphicsTweaksTonemapperMethod.AsVariable()->Set(Value, ECVF_SetByConsole);
		UE_LOG(LogUnrealGraphicsTweaks, Display, TEXT("r.GraphicsTweaks.TonemapperMethod = %d (%s)"), Value, *TonemapperMethodName(Value));
	}
}

namespace UnrealGraphicsTweaks
{
	void RegisterConsoleCommands()
	{
		IConsoleManager& ConsoleManager = IConsoleManager::Get();

		ConsoleManager.RegisterConsoleCommand(
			TEXT("UGT.Dump"),
			TEXT("Prints the current UnrealGraphicsTweaks state (CVars + engine bridge status)."),
			FConsoleCommandDelegate::CreateStatic(&UGTDump),
			ECVF_Default);

		ConsoleManager.RegisterConsoleCommand(
			TEXT("UGT.SetDiffuseMode"),
			TEXT("Usage: UGT.SetDiffuseMode <0-8>. Sets r.GraphicsTweaks.DiffuseMode. Visual effect requires engine patches."),
			FConsoleCommandWithArgsDelegate::CreateStatic(&UGTSetDiffuseMode),
			ECVF_Default);

		ConsoleManager.RegisterConsoleCommand(
			TEXT("UGT.SetTonemapperMethod"),
			TEXT("Usage: UGT.SetTonemapperMethod <0-2>. Sets r.GraphicsTweaks.TonemapperMethod. AgX requires engine patches."),
			FConsoleCommandWithArgsDelegate::CreateStatic(&UGTSetTonemapperMethod),
			ECVF_Default);
	}

	void UnregisterConsoleCommands()
	{
		IConsoleManager& ConsoleManager = IConsoleManager::Get();
		ConsoleManager.UnregisterConsoleObject(TEXT("UGT.Dump"));
		ConsoleManager.UnregisterConsoleObject(TEXT("UGT.SetDiffuseMode"));
		ConsoleManager.UnregisterConsoleObject(TEXT("UGT.SetTonemapperMethod"));
	}
}