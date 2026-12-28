#include "engine/SDL_Engine/Glacier/scriptdll.h"
#include "engine/ScriptInterfaces/scriptfactory.h"
#include "engine/system/_wintel/sysinterfacewintel.h"
#include "engine/enginedata/enginedatadll.h"
#include "engine/audio/soundengine/soundpc.h"
#include "hitman2/_HM2_interfaces/hm2scriptfactory.h"
#include "engine/startup/_wintel/modules.h"

static inline void RegisterModule(ZDllBase* module, const char* name)
{
    module->Set(g_moduleInstance, name);
    static_cast<ZSysInterfaceWin*>(g_pSysInterface)->Use(module);
}

void RegisterEngineModules()
{
    RegisterModule(new CEngineDataObject, "enginedata.dll");
    RegisterModule(new ZScriptDll, "SDL_Engine.dll");
    RegisterModule(new ZScriptInterfaceDll, "scriptinterfaces.dll");
    RegisterModule(new CWindowsSoundModule, "SoundEngine.dll");
}

// Windows extends the project-interface setup with seven DLC modules.
void RegisterGameModules()
{
    RegisterModule(new ZHm2ScriptInterfaceDll, "interfacesHM2.dll");
    RegisterModule(new ZDllBase, "dynamics.dlc");
    RegisterModule(new ZDllBase, "GeomsBase.dlc");
    RegisterModule(new ZDllBase, "GeomsExtend.dlc");
    RegisterModule(new ZDllBase, "EventsBase.dlc");
    RegisterModule(new ZDllBase, "ZWindows.dlc");
    RegisterModule(new ZDllBase, "guiHM2.dlc");
    RegisterModule(new ZDllBase, "backgroundHM2.dlc");
}

// The first ZEngineDataBase class export follows the module setup.
// Its generated copy constructor emits the shared CCom accessors.
#include "engine/zstdlib/ccom_read.inl"
#include "engine/enginedata/enginedatabase.h"
