// Comparison split of runtime_typelib.cpp. At depth three VC6 inlines
// the handle and entry construction but calls both string operators.
#define REH2_TYPE_REGISTRATION
#define REH2_STRING_EXTERNAL_DESTRUCTOR
#define REH2_STRING_INLINE_APPEND
#define REH2_STRING_DEFINE_RFIND
#pragma inline_depth(3)
#include "engine/system/module_operators.h"
#include <new.h>
#include "runtime_typelib.h"
#include "engine/system/module_debug.h"

void RunTimeTypeLibrary_t::addNewType(istring name, const char* imported, const char* a,
                                      const char* b, TypeUsage_t usage, unsigned int bytes,
                                      unsigned int mask, OpaqueFactory_t* factory)
{
    if (usage != UsageOpaqueNif)
    {
        TypeMap::iterator i = types.find(name);
        if (i == types.end())
        {
            HandleInfo_t* handle = 0;
            if (imported || a || b)
                handle = new HandleInfo_t(0, imported, a, b);
            types[name] = new RunTimeTypeEntry_t(name, handle, usage, bytes, mask, factory, ContextValue);
            digestValid = false;
        }
        else
            ModuleDebugBreak();
    }
    else
        ModuleDebugBreak();
}

void RunTimeTypeLibrary_t::addNifType(istring name, const char* imported, unsigned int bytes,
                                      unsigned int mask, OpaqueFactory_t* factory, TypeContext_t context)
{
    TypeMap::iterator i = types.find(name);
    if (i == types.end())
    {
        HandleInfo_t* handle = 0;
        if (imported)
            handle = new HandleInfo_t(0, imported, 0, 0);
        types[name] = new RunTimeTypeEntry_t(name, handle, UsageOpaqueNif, bytes, mask, factory, context);
        digestValid = false;
    }
    else
        ModuleDebugBreak();
}

void RunTimeTypeLibrary_t::addNewHandle(istring name, const char* type, const char* imported,
                                        const char* a, const char* b)
{
    TypeMap::iterator i = types.find(name);
    if (i == types.end())
    {
        HandleInfo_t* handle = new HandleInfo_t(type, imported, a, b);
        types[name] = new RunTimeTypeEntry_t(name, handle);
        digestValid = false;
    }
    else
        ModuleDebugBreak();
}

// rfind calls the const search specialization from the String unit.
// find inlines the mutable specialization in this comparison unit.
extern template const char* __fastcall zstd::search(
    const char*, const char*, const char*, const char*, zstd::_Eq_traits<ichar_traits>);

// The signature parser also calls the depth-three string assignment.
template class zstd::basic_string<char, ichar_traits, zstd::member_glacier_allocator>;
// The signature parser also calls the empty string base constructor.
template class zstd::_String_base<char, zstd::member_glacier_allocator>;
