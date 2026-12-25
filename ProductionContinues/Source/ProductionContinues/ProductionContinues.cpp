#include "Modules/ModuleManager.h"

#if WITH_EDITOR
void RegisterFactoryBuilder();
void UnregisterFactoryBuilder();
#endif

class FProductionContinuesModule final : public FDefaultGameModuleImpl
{
#if WITH_EDITOR
    void StartupModule() override { if (GIsEditor && !IsRunningCommandlet()) RegisterFactoryBuilder(); }
    void ShutdownModule() override { UnregisterFactoryBuilder(); }
#endif
};
IMPLEMENT_PRIMARY_GAME_MODULE(FProductionContinuesModule, ProductionContinues, "ProductionContinues");
