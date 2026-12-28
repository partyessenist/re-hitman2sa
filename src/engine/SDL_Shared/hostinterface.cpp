#include "engine/system/module_operators.h"
#include "hostinterface.h"

ScriptHostInterface_t* ScriptHostInterface_t::hostIf;

ScriptHostInterface_t::ScriptHostInterface_t()
{
    hostIf = this;
}

ScriptHostInterface_t::~ScriptHostInterface_t()
{
    hostIf = 0;
}

ScriptHostInterface_t* __fastcall ScriptHostInterface_t::getHostInterface()
{
    return hostIf;
}
