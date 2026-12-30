#include "UnrealGraphicsTweaks.h"
#include "Modules/ModuleManager.h"
#include "UnrealGraphicsTweaksCVars.h"

IMPLEMENT_MODULE(FUnrealGraphicsTweaksModule, UnrealGraphicsTweaks)

void FUnrealGraphicsTweaksModule::StartupModule()
{
	// Sync the CVars from the persisted settings before anything reads them.
	UnrealGraphicsTweaks::SyncCVarsFromSettings();
	UnrealGraphicsTweaks::RegisterConsoleCommands();
}

void FUnrealGraphicsTweaksModule::ShutdownModule()
{
	UnrealGraphicsTweaks::UnregisterConsoleCommands();
}