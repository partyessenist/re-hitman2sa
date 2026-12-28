// VC6 inlines the tree cleanup through the allocator at this depth.
#pragma inline_depth(6)
#include "engine/system/module_operators.h"
#include <new>
#include "runtime_typelib.h"
#include "serialize.h"
#include "hostinterface.h"
#include "engine/system/module_debug.h"

// Standalone length comparisons used by the patch and dependency paths.
namespace zstd
{
    template const unsigned int& (__fastcall min)(const unsigned int&, const unsigned int&);
    template const int& (__fastcall min)(const int&, const int&);
}

RunTimeTypeLibrary_t* RunTimeTypeLibrary_t::m_pCurrentInstance;

RunTimeTypeLibrary_t::RunTimeTypeLibrary_t() : digestValid(false)
{
}

RunTimeTypeLibrary_t* RunTimeTypeLibrary_t::produce()
{
    if (!m_pCurrentInstance)
        m_pCurrentInstance = new RunTimeTypeLibrary_t;
    return m_pCurrentInstance;
}

void RunTimeTypeLibrary_t::consume()
{
    if (m_pCurrentInstance)
    {
        delete m_pCurrentInstance;
        m_pCurrentInstance = 0;
    }
}

RunTimeTypeLibrary_t* RunTimeTypeLibrary_t::getInstance()
{
    if (m_pCurrentInstance)
        return m_pCurrentInstance;
    ModuleDebugBreak();
}

RunTimeTypeLibrary_t::RunTimeTypeEntry_t* RunTimeTypeLibrary_t::lookupType(const char* name)
{
    TypeMap::iterator i = types.find(name);
    return i != types.end() ? i->second : 0;
}

const char* RunTimeTypeLibrary_t::RunTimeTypeEntry_t::importTypeName()
{
    return handle ? handle->importName.c_str() : 0;
}

void RunTimeTypeLibrary_t::toSerial(SerialInfo_t& serial)
{
    serial.addToOffset(sizeof(digest));
    serial.saveuint32(types.size());
    TypeMap::iterator i;
    for (i = types.begin(); i != types.end(); i++)
        i->second->toSerial(serial);
    for (i = types.begin(); i != types.end(); i++)
        i->second->signaturesToSerial(serial);

    MD5Engine_t engine;
    engine.reset();
    engine.update((unsigned char*)serial.getBulk() + sizeof(digest), serial.size() - sizeof(digest));
    engine.final(digest);

    int size = serial.size();
    serial.rewind(0);
    serial.savevoiddata((const char*)&digest, sizeof(digest));
    serial.rewind(size);
}

inline const char* RunTimeTypeLibrary_t::typeUsageString(TypeUsage_t usage)
{
    switch (usage)
    {
    case UsageObject:
        return "Object";
    case UsageContainer:
        return "Container";
    case UsageHandle:
        return "Handle";
    case UsageValue:
        return "Value";
    case UsageOpaque:
        return "Opaque";
    case UsageOpaqueNif:
        return "Opaque-Nif";
    default:
        return "<unknown>";
    }
}

inline void RunTimeTypeLibrary_t::dump()
{
    int index = 0;
    TypeMap::iterator i = types.begin();
    ScriptHostInterface_t::getHostInterface()->printf("Runtime Type Lib:\n");
    for (; i != types.end(); i++)
        ScriptHostInterface_t::getHostInterface()->printf("%2i  -  '%s'\n", index++, i->first.c_str());
    ScriptHostInterface_t::getHostInterface()->printf("\n");
}

// VC6 folds the searches with the image and event translator maps.
// The value constructor and insertion paths have distinct addresses.
typedef zstd::pair<const istring, RunTimeTypeLibrary_t::RunTimeTypeEntry_t*> TypeValue;
template class zstd::_Rb_tree<istring, TypeValue, zstd::_Select1st<TypeValue>, zstd::less<istring>,
                              zstd::member_glacier_allocator>;
template struct zstd::pair<const istring, RunTimeTypeLibrary_t::RunTimeTypeEntry_t*>;
