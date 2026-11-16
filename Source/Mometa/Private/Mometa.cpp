#include "Mometa.h"
#include "MometaStyle.h"

#define LOCTEXT_NAMESPACE "FMometaModule"

void FMometaModule::StartupModule()
{
	FMometaStyle::Initialize();
}

void FMometaModule::ShutdownModule()
{
	FMometaStyle::Shutdown();
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_PRIMARY_GAME_MODULE(FMometaModule, Mometa, "Mometa");
