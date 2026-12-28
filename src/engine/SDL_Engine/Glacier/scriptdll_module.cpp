// Comparison split of scriptdll.cpp, SLUS FDR 1487.
// The module constructor pulls in the runtime type library before
// the interpreter and the string assignments in the PPO reader.
#include "engine/system/module_operators.h"
#include "scriptdll.h"
#include "scriptdata.h"

extern "C" __declspec(dllexport) void NotifyDestroy()
{
    ScriptDll()->CleanMrProper();
}

ZScriptDll::ZScriptDll()
{
    RunTimeTypeLibrary_t::m_pCurrentInstance = 0;
    data = new ScriptData_t;
}

ZScriptDll::~ZScriptDll()
{
    delete data;
    OpaqueString_t::clean();
    OpaqueUserType_t::clean();
}

void ZScriptDll::CleanMrProper()
{
    data->engine->cleanMrProper();
}
