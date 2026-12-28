#ifndef REH2_SCRIPT_DATA_H
#define REH2_SCRIPT_DATA_H

#include "glacierhost.h"
#include "engine/SDL_Engine/inevent.h"
#include "engine/SDL_Engine/opaquetype_string.h"
#include "engine/SDL_Engine/scriptengine.h"
#include "engine/zstdlib/zstring.h"

class CConsoleCommand;
class ZDllBase;

struct ScriptData_t
{
    struct Factories
    {
        OpaqueStringFactory_t stringFactory;
        OpaqueUserTypeFactory_t userTypeFactory;
    };

    ScriptData_t()
        : host(new CHostInterface), engine(new ScriptEngine_t(*host, 20)), events(engine)
    {
        sceneDepth = 0;
        scriptPlot = 0;
        plotCount = 0;
        engineNif = 0;
        gameNif = 0;
        factories = new Factories;
    }

    ~ScriptData_t()
    {
        delete factories;
        delete engine;
        delete host;
    }

    CHostInterface* host;
    ScriptEngine_t* engine;
    ScriptEventManager_t events;
    MYSTR name;
    CConsoleCommand* scriptPlot;
    unsigned int plotCount;
    unsigned int sceneDepth;
    ZDllBase* engineNif;
    ZDllBase* gameNif;
    Factories* factories;
};

#endif
