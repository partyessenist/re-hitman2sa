// Both tree cleanup loops call typed deallocate. The tree header
// itself goes directly to the byte allocator.
#pragma inline_depth(7)
#define REH2_TREE_TYPED_RELEASE
#define REH2_TREE_INLINE_INCREMENT
// Expand handle destruction and keep the string cleanup in the entry destructor.
#define REH2_STRING_ITERATOR_RANGE
// Comparison split of runtime_typelib.cpp. Both type checks inline the
// string comparison. The map in the main unit needs it out of line.
#define REH2_STRING_INLINE_COMPARE
#include "engine/system/module_operators.h"
#include "runtime_typelib.h"
#include "serialize.h"
#include "sdl_extendtypes.h"
#include "engine/system/module_debug.h"

RunTimeTypeLibrary_t::~RunTimeTypeLibrary_t()
{
    SDL::clearOwnedMap(types);
}

unsigned int RunTimeTypeLibrary_t::serialSize()
{
    // Both builds start at 8. The digest prefix is reserved separately by toSerial.
    unsigned int size = 8;
    for (TypeMap::iterator i = types.begin(); i != types.end(); i++)
        size += i->second->serialSize();
    return size;
}

unsigned int RunTimeTypeLibrary_t::RunTimeTypeEntry_t::serialSize()
{
    unsigned int size = name.size() + 21;
    size += signaturesSerialSize();
    if (handle)
        size += handle->serialSize();
    return size;
}

void RunTimeTypeLibrary_t::RunTimeTypeEntry_t::toSerial(SerialInfo_t& serial)
{
    serial.saveistring(name);
    serial.saveint32(usage);
    serial.saveint32(context);
    serial.saveuint32(valueBytes);
    serial.saveuint32(typeMask);
    serial.saveint32(handle != 0);
    if (handle)
        handle->toSerial(serial);
}

unsigned int RunTimeTypeLibrary_t::RunTimeTypeEntry_t::signaturesSerialSize()
{
    unsigned int size = 4;
    if (factory)
        size += factory->typeInfoSerialSize(name.c_str());
    return size;
}

void RunTimeTypeLibrary_t::RunTimeTypeEntry_t::signaturesToSerial(SerialInfo_t& serial)
{
    if (factory)
    {
        serial.saveuint32(1);
        factory->typeInfoToSerial(name.c_str(), serial);
    }
    else
        serial.saveuint32(0);
}

inline void RunTimeTypeLibrary_t::RunTimeTypeEntry_t::signaturesFromSerial(
    const istring& type, OpaqueFactory_t* source, SerialInfo_t& serial)
{
    unsigned int present;
    serial.loaduint32(present);
    if (present)
        source->typeInfoFromSerial(type.c_str(), serial);
}

inline void RunTimeTypeLibrary_t::RunTimeTypeEntry_t::fromSerial(SerialInfo_t& serial)
{
    int word;
    serial.loadistring(name);
    serial.loadint32(word);
    usage = static_cast<TypeUsage_t>(word);
    serial.loadint32(word);
    context = static_cast<TypeContext_t>(word);
    serial.loaduint32(valueBytes);
    serial.loaduint32(typeMask);
    serial.loadint32(word);
    if (word)
    {
        handle = new HandleInfo_t("", "", 0, 0);
        handle->fromSerial(serial);
    }
    else
        handle = 0;
}

void RunTimeTypeLibrary_t::RunTimeTypeEntry_t::initStackData(StackData_t& data, OpaqueFactory_t* source)
{
    switch (usage)
    {
    case UsageHandle:
        data.setInt(0);
        break;
    case UsageValue:
        if (name == "int")
            data.setInt(0);
        else if (name == "Float")
        {
            data.type = StackData_t::Real;
            data.number = 0.0f;
        }
        else
            ModuleDebugBreak();
        break;
    case UsageOpaque:
        if (factory)
        {
            if (source)
                data.copyOpaqueFlat(source->produceOpaqueObject(name.c_str(), 0));
            else
            {
                ModuleDebugBreak();
                data.copyOpaqueFlat(factory->produceOpaqueObject(name.c_str(), 0));
            }
        }
        else
            ModuleDebugBreak();
        break;
    default:
        ModuleDebugBreak();
        break;
    }
}

inline int RunTimeTypeLibrary_t::RunTimeTypeEntry_t::memUsage(bool includeSelf)
{
    // SLUS subtracts two even when excluding the object itself.
    return (includeSelf ? static_cast<int>(sizeof(*this)) : 0) - 2;
}

int RunTimeTypeLibrary_t::indexOf(RunTimeTypeEntry_t* type, unsigned int mask)
{
    int index = 0;
    for (TypeMap::iterator i = types.begin(); i != types.end(); i++)
    {
        RunTimeTypeEntry_t* entry = i->second;
        if (!mask || (entry->typeMask & mask))
        {
            if (entry == type)
                return index;
            ++index;
        }
    }
    return -1;
}

unsigned int RunTimeTypeLibrary_t::HandleInfo_t::serialSize()
{
    // Addition order follows VC6. Write order is fixed by toSerial below.
    return field1.size() + field3.size() + importName.size() + field2.size() + 4;
}

void RunTimeTypeLibrary_t::HandleInfo_t::toSerial(SerialInfo_t& serial)
{
    serial.saveistring(field1);
    serial.saveistring(field2);
    serial.saveistring(field3);
    serial.saveistring(importName);
}

inline void RunTimeTypeLibrary_t::HandleInfo_t::fromSerial(SerialInfo_t& serial)
{
    serial.loadistring(field1);
    serial.loadistring(field2);
    serial.loadistring(field3);
    serial.loadistring(importName);
}
