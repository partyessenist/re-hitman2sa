// VC6 leaves the release and in-place copy helpers out of line here.
#define REH2_STRING_OUT_OF_LINE
#include "engine/system/module_operators.h"
#include "glacierhost.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/system/module_debug.h"

#pragma inline_depth(4)

#include "scriptdll.h"
#include "engine/SDL_Engine/inevent.h"
#include "engine/system/sysfile.h"
#include "engine/zstdlib/zstring.h"
#include <stdio.h>
#include <stdarg.h>

CHostInterface::CHostInterface()
    : allocations(10), view(allocations), normalStdio(false)
{
}

CHostInterface::~CHostInterface()
{
    istring line;
    char buffer[200];
    while (allocations.getNumStacked())
    {
        AllocInfo* info = allocations.pop();
        line = "          ";
        int count = 16;
        if (info->size < count)
            count = info->size;
        for (int i = 0; i < count; ++i)
        {
            sprintf(buffer, "%02x ", static_cast<int>(info->data[i]) & 0xffU);
            line += buffer;
        }
        line += ": \"";
        for (int j = 0; j < 16 && j < info->size; ++j)
        {
            sprintf(buffer, "%c", info->data[j]);
            line += buffer;
        }
        line += "\"";
        delete info;
    }
}

float CHostInterface::getCurrentTime()
{
    return g_pSysInterface->m_frameTime.secs * (1.0f / 1024);
}

void CHostInterface::notifyRecycleProcess(Process_t* process)
{
    static_cast<ZScriptDll*>(g_pScriptDll)->NotifyRecycleProcess(process);
}

char* CHostInterface::loadFile(const char* name, int& size)
{
    MYSTR path = g_pSysInterface->ConvertFileName(name);
    if (g_pSysFile->Exists(path, false))
    {
        size = g_pSysFile->GetSize(path, false);
        char* content = new char[size + 1];
        if (g_pSysFile->Load(path, content, size, 0, false) != size)
        {
            delete[] content;
            return 0;
        }
        content[size] = 0;
        return content;
    }
    // The failed existence test still converts the path.
    (void)(char*)path;
    return 0;
}

void __cdecl CHostInterface::printf(const char* format, ...)
{
    char buffer[4096];
    va_list args;
    va_start(args, format);
    if (normalStdio)
    {
        ::vsprintf(buffer, format, args);
        ::printf(buffer);
        _flushall();
    }
    else
        getHostInterface()->vsprintf(buffer, format, args);
    va_end(args);
}

int __cdecl CHostInterface::sprintf(char* buffer, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    if (normalStdio)
        return ::vsprintf(buffer, format, args);
    return getHostInterface()->vsprintf(buffer, format, args);
}

int __cdecl CHostInterface::vsprintf(char* buffer, const char* format, char* args)
{
    if (normalStdio)
        return ::vsprintf(buffer, format, args);
    return g_pSysInterface->BeforeFormat()->Vsprintf(buffer, format, args);
}

int CHostInterface::stricmpwild(const char* value, const char* pattern)
{
    char wildcard[1024];
    int length = strlen(pattern);
    if (length > 1000)
        return -1;
    strncpy(wildcard + 1, pattern, length);
    wildcard[0] = '*';
    wildcard[length + 1] = '*';
    wildcard[length + 2] = 0;
    return striwcmp(value, wildcard);
}

void* CHostInterface::allocCheck(unsigned int size, const char*)
{
    return new char[size];
}

void CHostInterface::freeCheck(void* pointer)
{
    if (pointer)
        delete[] static_cast<char*>(pointer);
}

void* CHostInterface::alloc(unsigned int size)
{
    return new char[size];
}

void CHostInterface::free(void* pointer)
{
    if (pointer)
        delete[] static_cast<char*>(pointer);
}

OpaqueType_t* CHostInterface::produceOpaque(OpaqueFactory_t*, const char* name, int value)
{
    RunTimeTypeLibrary_t::RunTimeTypeEntry_t* type = RunTimeTypeLibrary_t::getInstance()->lookupType(name);
    if (type)
        return type->factory->produceOpaqueObject(name, value);
    return 0;
}

void CHostInterface::consumeOpaque(OpaqueType_t*)
{
    ModuleDebugBreak();
}

OpaqueUserType_t* CHostInterface::produceOpaqueUserTypeFromSerial(
    SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    return OpaqueUserType_t::produceFromSerial(serial, buffer);
}

ScriptEvent_t* CHostInterface::produceScriptEventFromSerial(
    SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    return ScriptEvent_t::produceFromSerial(serial, buffer);
}

ScriptEvent_t* CHostInterface::produceScriptEvent(ScriptEventFactory_t* factory, const char* name, int value)
{
    ScriptEvent_t* event = new ScriptEvent_t(value, factory);
    event->setEventName(name);
    return event;
}

void CHostInterface::consumeScriptEvent(ScriptEvent_t* event)
{
    delete event;
}

class CSdlDataExchangeTypeMapData
{
public:
    enum Type { Integer, Float, String, Opaque };
    Type type;
    union
    {
        int integer;
        float number;
        istring* text;
        void* opaque;
    };
    istring* opaqueType;
    istring name;
};

class CSdlDataExchangeTypeMap
{
public:
    CSdlDataExchangeTypeMap(CSdlDataExchangeTypeMap& other);
    CSdlDataExchangeTypeMap(const char* name, int value);
    CSdlDataExchangeTypeMap(const char* name, float value);
    CSdlDataExchangeTypeMap(const char* name, const char* value);
    CSdlDataExchangeTypeMap(const char* name, void* value, const char* type);
    ~CSdlDataExchangeTypeMap();

    CSdlDataExchangeTypeMapData* data;
};

// SLUS 0x35ea30 and earlier Windows 0x650430. The string pointer is
// copied as-is. The fourth tag has no payload branch on SLUS.
inline CSdlDataExchangeTypeMap::CSdlDataExchangeTypeMap(CSdlDataExchangeTypeMap& other)
{
    data = new CSdlDataExchangeTypeMapData;
    data->name = other.data->name;
    data->type = other.data->type;
    switch (data->type)
    {
    case CSdlDataExchangeTypeMapData::Integer:
        data->integer = other.data->integer;
        break;
    case CSdlDataExchangeTypeMapData::Float:
        data->number = other.data->number;
        break;
    case CSdlDataExchangeTypeMapData::String:
        data->text = other.data->text;
        break;
    }
}

CSdlDataExchangeTypeMap::CSdlDataExchangeTypeMap(const char* name, int value)
{
    data = new CSdlDataExchangeTypeMapData;
    data->name = name;
    data->type = CSdlDataExchangeTypeMapData::Integer;
    data->integer = value;
}

CSdlDataExchangeTypeMap::CSdlDataExchangeTypeMap(const char* name, float value)
{
    data = new CSdlDataExchangeTypeMapData;
    data->name = name;
    data->type = CSdlDataExchangeTypeMapData::Float;
    data->number = value;
}

CSdlDataExchangeTypeMap::CSdlDataExchangeTypeMap(const char* name, const char* value)
{
    data = new CSdlDataExchangeTypeMapData;
    data->name = name;
    data->type = CSdlDataExchangeTypeMapData::String;
    data->text = new istring(value);
}

CSdlDataExchangeTypeMap::CSdlDataExchangeTypeMap(const char* name, void* value, const char* type)
{
    data = new CSdlDataExchangeTypeMapData;
    data->name = name;
    data->type = CSdlDataExchangeTypeMapData::Opaque;
    data->opaqueType = new istring(type);
    data->opaque = value;
}

CSdlDataExchangeTypeMap::~CSdlDataExchangeTypeMap()
{
    switch (data->type)
    {
    case CSdlDataExchangeTypeMapData::String:
        delete data->text;
        break;
    case CSdlDataExchangeTypeMapData::Opaque:
        delete data->opaqueType;
        break;
    }
    delete data;
}

ZGEOM* CSdlDataExchange::getExportSymbolRef(const char* name)
{
    for (unsigned int i = 0; i < symbols.getNumStacked(); ++i)
        if (symbols[i]->data->type == CSdlDataExchangeTypeMapData::Integer &&
            !stricmp(symbols[i]->data->name.c_str(), name))
            return g_pSysInterface->m_engine->GeomRefToPtr(symbols[i]->data->integer);
    return 0;
}

int CSdlDataExchange::getExportSymbolInt(const char* name)
{
    for (unsigned int i = 0; i < symbols.getNumStacked(); ++i)
        if (symbols[i]->data->type == CSdlDataExchangeTypeMapData::Integer &&
            !stricmp(symbols[i]->data->name.c_str(), name))
            return symbols[i]->data->integer;
    return 0;
}

float CSdlDataExchange::getExportSymbolFloat(const char* name)
{
    for (unsigned int i = 0; i < symbols.getNumStacked(); ++i)
        if (symbols[i]->data->type == CSdlDataExchangeTypeMapData::Float &&
            !stricmp(symbols[i]->data->name.c_str(), name))
            return symbols[i]->data->number;
    return 0;
}

char* CSdlDataExchange::getExportSymbolCharPtr(const char* name)
{
    for (unsigned int i = 0; i < symbols.getNumStacked(); ++i)
        if (symbols[i]->data->type == CSdlDataExchangeTypeMapData::String &&
            !stricmp(symbols[i]->data->name.c_str(), name))
            return const_cast<char*>(symbols[i]->data->text->c_str());
    return 0;
}

void* CSdlDataExchange::getExportSymbolNifHandle(const istring&, const istring&)
{
    ModuleDebugBreak();
    return 0;
}

void* CSdlDataExchange::getExportSymbolOpaqueNif(const char* name, const istring& type, OpaqueFactory_t* factory)
{
    int ref = -1;
    for (unsigned int i = 0; i < symbols.getNumStacked(); ++i)
    {
        if (symbols[i]->data->type == CSdlDataExchangeTypeMapData::Opaque)
        {
            if (!stricmp(symbols[i]->data->name.c_str(), name))
                return factory->produceOpaqueObject(symbols[i]->data->opaqueType->c_str(),
                                                    reinterpret_cast<int>(symbols[i]->data->opaque));
            if (!stricmp(symbols[i]->data->name.c_str(), "<ThisGeomRef>"))
                ref = i;
        }
    }

    if (ref != -1)
    {
        // The extra bounds check also survives in the PS2 code.
        (void)symbols[ref];
        RunTimeTypeLibrary_t::RunTimeTypeEntry_t* info = RunTimeTypeLibrary_t::getInstance()->lookupType(type.c_str());
        if (info && info->usage == UsageOpaqueNif)
            return factory->produceOpaqueObject(type.c_str(), reinterpret_cast<int>(
                g_pSysInterface->m_engine->GeomRefToPtr(symbols[ref]->data->integer)));
        return factory->produceOpaqueObject(type.c_str(), 0);
    }
    // A returning handler leaves the result unspecified in both builds.
    ModuleDebugBreak();
}

void CSdlDataExchange::setExportSymbol(const char* name, int value)
{
    symbols.push(new CSdlDataExchangeTypeMap(name, value));
}

void CSdlDataExchange::setExportSymbol(const char* name, float value)
{
    symbols.push(new CSdlDataExchangeTypeMap(name, value));
}

void CSdlDataExchange::setExportSymbol(const char* name, const char* value)
{
    symbols.push(new CSdlDataExchangeTypeMap(name, value));
}

void CSdlDataExchange::setExportSymbol(const char* name, void* value, const char* type)
{
    symbols.push(new CSdlDataExchangeTypeMap(name, value, type));
}

CSdlDataExchange::~CSdlDataExchange()
{
    while (symbols.getNumStacked())
        delete symbols.pop();
}

void CHostInterface::forceNormalStdio(bool enabled)
{
    normalStdio = enabled;
}

const char* CHostInterface::getNameForHostObject(unsigned int ref)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom)
    {
        if (!stricmp(objectName(geom), "Ground"))
        {
            geom = geom->Parent();
            return objectName(geom);
        }
        return objectName(geom);
    }
    return "<Unable to resolve object name>";
}
