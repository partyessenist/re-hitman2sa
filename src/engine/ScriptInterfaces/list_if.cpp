#define REH2_SOURCE_FILE "Z:\\code\\engine\\ScriptInterfaces\\list_if.cpp"

#include "engine/ScriptInterfaces/geometry_factory.h"
#include "list_if.h"
#include "engine/geomsbase/zlist.h"
#include "engine/zstdlib/reftab.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"

DEFINE_CALL_TABLE(ZListIf, 50)

ZListIf::ZListIf(ZLIST* object)
    : list(object)
{
    incMapCount();
}

ZListIf::~ZListIf() {}

DEFINE_INSTANCE_COUNT(ZListIf)

DEFINE_GEOMETRY_SERIALIZATION(ZListIf, OpaqueType_t, ZLIST, list)

void ZListIf::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    buffer.addUniqueName(getTypeName());
}

DEFINE_GEOMETRY_FACTORY(ZListIf, ZLIST)

DEFINE_INSTANCE_METHODS(ZListIf)

void ZListIf::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(GetRndLocation, "GetRndLocation", "SceneRef result", "");
    REGISTER_SCRIPT_CALL(GetRndLocationEx, "GetRndLocationEx", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetCount, "GetCount", "Int a", "");
    REGISTER_SCRIPT_CALL(GetRefNr, "GetRefNr", "SceneRef result", "Int iNr");
    REGISTER_SCRIPT_CALL(SendCommandList, "SendCommandList", "", "String szMessage");
    REGISTER_SCRIPT_CALL(SendCommandList_i, "SendCommandList_i", "", "String message, Int value");
}

DEFINE_SCRIPT_DISPATCH(ZListIf)

inline void ZListIf::SendToList(unsigned short command, void* data)
{
    if (!list->m_refs)
        return;
    RefRun run;
    list->m_refs->RunInitNxtRef(&run);
    unsigned int ref = list->m_refs->RunNxtRef(&run);
    while (run._RunPtr)
    {
        list->SendCommand(ref, command, data);
        ref = list->m_refs->RunNxtRef(&run);
    }
}

void ZListIf::GetRndLocation(OpaqueCallParameters_t& args)
{
    int count = list->m_refs->Count();
    if (!count)
    {
        (*args.output)[0] = 0;
        return;
    }
    int index = g_pSysInterface->Rand(REH2_SOURCE_FILE, 127) % count;
    (*args.output)[0] = (int)list->m_refs->GetRefNr(index);
}

void ZListIf::GetRndLocationEx(OpaqueCallParameters_t& args)
{
    int count = list->m_refs->Count();
    if (!count)
    {
        (*args.output)[0] = 0;
        return;
    }
    int index = g_pSysInterface->Rand(REH2_SOURCE_FILE, 141) % count;
    if (list->m_refs->GetRefNr(index) == (*args.input)[0].value)
        index = (index + 1) % count;
    (*args.output)[0] = (int)list->m_refs->GetRefNr(index);
}

void ZListIf::GetCount(OpaqueCallParameters_t& args)
{
    int count = list ? list->m_refs->Count() : 0;
    (*args.output)[0] = count;
}

void ZListIf::GetRefNr(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)list->m_refs->GetRefNr((*args.input)[0].value);
}

void ZListIf::SendCommandList(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    unsigned short command = REH2_REGISTER_MESSAGE(name, 160);
    SendToList(command, 0);
}

void ZListIf::SendCommandList_i(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    unsigned short command = REH2_REGISTER_MESSAGE(name, 169);
    int value = (*args.input)[1];
    SendToList(command, (void*)value);
}
