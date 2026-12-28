#define REH2_SOURCE_FILE "Z:\\code\\engine\\ScriptInterfaces\\engine_if.cpp"

#include "engine/ScriptInterfaces/script_factory.h"
#include "engine/ScriptInterfaces/script_string_result.h"
#include "engine_if.h"
#include "engine/SDL_Engine/Glacier/scriptdll.h"
#include "engine/SDL_Shared/hostinterface.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/ccom.h"
#include "engine/SDL_Shared/runtime_typelib.h"
#include "engine/SDL_Engine/opaquetype_string.h"

DEFINE_CALL_TABLE(ZScriptEngineInterface_t, 50)

ZScriptEngineInterface_t::ZScriptEngineInterface_t(int) {}

ZScriptEngineInterface_t::~ZScriptEngineInterface_t() {}

ZScriptEngineInterface_t::ZScriptEngineInterface_t(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
    : OpaqueType_t(serial, buffer)
{
    fromSerial(serial, buffer);
}

DEFINE_SCRIPT_SERIALIZATION(ZScriptEngineInterface_t)

void ZScriptEngineInterface_t::collectOpaqueInfo(OpaqueObjectSerialBuffer_t&) {}

DEFINE_GLOBAL_FACTORY(ZScriptEngineInterface_t, pGlobalEngineIf)

OpaqueType_t* __fastcall ZScriptEngineInterface_t::produce(int arg)
{
    if (!pGlobalEngineIf)
    {
        pGlobalEngineIf = new ZScriptEngineInterface_t(arg);
        pGlobalEngineIf->buildCMM();
        return pGlobalEngineIf;
    }
    return pGlobalEngineIf->referenceCopy();
}

void ZScriptEngineInterface_t::consume(OpaqueType_t*)
{
    cleanCMM();
    delete pGlobalEngineIf;
    pGlobalEngineIf = 0;
}

void ZScriptEngineInterface_t::clean() { pGlobalEngineIf = 0; }

DEFINE_SINGLETON_METHODS(ZScriptEngineInterface_t)

void ZScriptEngineInterface_t::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(Print, "print", "", "String s");
    REGISTER_SCRIPT_CALL(GetTime, "getTime", "Float a", "");
    REGISTER_SCRIPT_CALL(Random, "random", "Float a", "");
    REGISTER_SCRIPT_CALL(Random11, "random11", "Float a", "");
    REGISTER_SCRIPT_CALL(GetGlobalInt, "GetGlobalInt", "Int a", "String szName");
    REGISTER_SCRIPT_CALL(GetGlobalFloat, "GetGlobalFloat", "Float result", "String name");  // Inferred script name.
    REGISTER_SCRIPT_CALL(GetGlobalString, "GetGlobalString", "String result", "String name");
    REGISTER_SCRIPT_CALL(SetGlobalInt, "SetGlobalInt", "", "String szName, Int a");
    REGISTER_SCRIPT_CALL(SetGlobalString, "SetGlobalString", "", "String szName, String a");
    REGISTER_SCRIPT_CALL(SetGlobalFloat, "SetGlobalFloat", "", "String szName, Float a");
    REGISTER_SCRIPT_CALL(GetRegisterZMsg, "REGISTERZMSG", "Int a", "String szName");
    // The four names share a single callback.
    REGISTER_SCRIPT_CALL(debug1, "debug1", "Int a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(debug1, "RefToInt", "Int a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(debug1, "SndSetRefToInt", "Int a", "SoundSetRef soundSet");
    REGISTER_SCRIPT_CALL(debug1, "debugInt", "Int a", "Int a");
    REGISTER_SCRIPT_CALL(debugDumpCallStack, "dumpCallStack", "", "Int iProcNum");
    REGISTER_SCRIPT_CALL(debugGetProcNum, "getProcNum", "Int iProcNum", "");
    REGISTER_SCRIPT_CALL(int3, "int3", "", "");  // Inferred script name.
    REGISTER_SCRIPT_CALL(setBgColor, "setBgColor", "Int result", "Int color");
}

DEFINE_SCRIPT_DISPATCH(ZScriptEngineInterface_t)

void ZScriptEngineInterface_t::Print(OpaqueCallParameters_t& args)
{
    if (!g_pSysInterface->m_scriptDebugPrint)
        return;

    char text[100];
    switch ((*args.input)[0].type)
    {
    case StackData_t::Integer:
        ScriptHostInterface_t::getHostInterface()->sprintf(text, "%i", (*args.input)[0].value);
        break;
    case StackData_t::Real:
        ScriptHostInterface_t::getHostInterface()->sprintf(text, "%f", (*args.input)[0].number);
        break;
    case StackData_t::Opaque:
        (*args.input)[0].getConstStringValue();
        break;
    default:
        ModuleDebugBreak();
    }
}

void ZScriptEngineInterface_t::debugGetProcNum(OpaqueCallParameters_t&)
{
    ModuleDebugBreak();
}

void ZScriptEngineInterface_t::debugDumpCallStack(OpaqueCallParameters_t& args)
{
    ScriptDll()->DumpCurrentScriptCallStack((*args.input)[0].value);
}

void ZScriptEngineInterface_t::Random(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = g_pSysInterface->FRand(REH2_SOURCE_FILE, 171);
}

void ZScriptEngineInterface_t::Random11(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = g_pSysInterface->FRand1(REH2_SOURCE_FILE, 175);
}

void ZScriptEngineInterface_t::GetTime(OpaqueCallParameters_t& args)
{
    float time = g_pSysInterface->m_frameTime.secs * (1.0f / 1024.0f);
    (*args.output)[0].setFloat(time);
}

void ZScriptEngineInterface_t::GetGlobalInt(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    int value = CComRead(g_pSysInterface->m_engine->GetGlobalCom(), name);
    (*args.output)[0].setInt(value);
}

void ZScriptEngineInterface_t::GetGlobalFloat(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    float value = CComRead(g_pSysInterface->m_engine->GetGlobalCom(), name);
    (*args.output)[0].setFloat(value);
}

void ZScriptEngineInterface_t::GetGlobalString(OpaqueCallParameters_t& args)
{
    OpaqueType_t* result = NewStringResult(args);
    const char* name = (*args.input)[0].getConstStringValue();
    result->setStringValue(CComRead(g_pSysInterface->m_engine->GetGlobalCom(), name));
    ReturnStringResult(args, result);
}

void ZScriptEngineInterface_t::SetGlobalInt(OpaqueCallParameters_t& args)
{
    g_pSysInterface->m_engine->GetGlobalCom()->SetVal(
        (*args.input)[0].getConstStringValue(), (*args.input)[1].value, CCOM_TYPE_INT32);
}

void ZScriptEngineInterface_t::SetGlobalFloat(OpaqueCallParameters_t& args)
{
    g_pSysInterface->m_engine->GetGlobalCom()->SetVal(
        (*args.input)[0].getConstStringValue(), (*args.input)[1].number, CCOM_TYPE_FLOAT);
}

void ZScriptEngineInterface_t::SetGlobalString(OpaqueCallParameters_t& args)
{
    OpaqueString_t* name = static_cast<OpaqueString_t*>((*args.input)[0].object);
    OpaqueString_t* value = static_cast<OpaqueString_t*>((*args.input)[1].object);
    g_pSysInterface->m_engine->GetGlobalCom()->SetVal(name->data(), value->data(), CCOM_TYPE_STRING);
}

void ZScriptEngineInterface_t::GetRegisterZMsg(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    int id = REH2_REGISTER_MESSAGE(name, 214);
    (*args.output)[0].setInt(id);
}

void ZScriptEngineInterface_t::int3(OpaqueCallParameters_t&)
{
    ModuleDebugBreak();
}

void ZScriptEngineInterface_t::setBgColor(OpaqueCallParameters_t& args)
{
    (*args.input)[0].setInt(0);
}

void ZScriptEngineInterface_t::debug1(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (*args.input)[0].value;
}
