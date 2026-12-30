#include "UnrealGraphicsTweaks.h"
#include "Modules/ModuleManager.h"
#include "UnrealGraphicsTweaksCVars.h"

IMPLEMENT_MODULE(FUnrealGraphicsTweaksModule, UnrealGraphicsTweaks)

void FUnrealGraphicsTweaksModule::StartupModule()
{
	UnrealGraphicsTweaks::RegisterConsoleCommands();
}

void FUnrealGraphicsTweaksModule::ShutdownModule()
{
	UnrealGraphicsTweaks::UnregisterConsoleCommands();
}