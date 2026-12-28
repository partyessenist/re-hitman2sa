// VC6 inlines the range allocation in addUniqueName but calls the shared
// block allocator for default strings in fromSerial.
#pragma inline_depth(5)
#define REH2_STRING_EXTERNAL_BLOCK
#include "engine/system/module_operators.h"
#include "opaque_type.h"
#include "runtime_typelib.h"
#include "engine/SDL_Engine/inevent.h"
#include "engine/SDL_Shared/opaque_methoddata.h"
#include "hostinterface.h"
#include "serialize.h"
#include "dynamicarray.h"
#include "engine/system/module_debug.h"

extern template char* __fastcall zstd::copyChars(const char*, const char*, char*);

enum { MaxCallMethodsInArray = 50 };
DEFINE_CALL_TABLE(OpaqueType_t, MaxCallMethodsInArray)

void OpaqueType_t::opaqueCall(OpaqueCallParameters_t& args)
{
    if (!stricmp(args.name, "referenceCount"))
    {
        unsigned int count = refCount;
        (*args.output)[0].setInt(count);
    }
    else
    {
        char error[100];
        ScriptHostInterface_t::getHostInterface()->sprintf(error, "No method '%s' defined", args.name);
        ModuleDebugBreak();
    }
}

DEFINE_OPAQUE_REGISTRATION(OpaqueType_t)

void OpaqueType_t::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    methods.addMethod("referenceCount", "Int a", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueType_t::opaqueCall);
}

const char* OpaqueType_t::getConstStringValue()
{
    ModuleDebugBreak();
    return 0;
}

void OpaqueType_t::dispose()
{
    if (--refCount == 0)
        consume(this);
}

void OpaqueType_t::collectOpaqueInfo(OpaqueObjectSerialBuffer_t&)
{
    ModuleDebugBreak();
}

void OpaqueType_t::toSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    serial.saveuint32(buffer.getNameIndex(getTypeName(), true));
    serial.saveuint32(refCount);
}

void OpaqueType_t::fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&)
{
    ModuleDebugBreak();
}

OpaqueType_t::OpaqueType_t(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t&)
{
    serial.loaduint32(refCount);
}

void OpaqueType_t::reportRoofError(const char* type)
{
    ScriptHostInterface_t::getHostInterface()->printf("%s hit the roof -- increase MaxCallMethodsInArray constant\n", type);
}

struct OpaqueObjectOSerialBufferData_t
{
    explicit OpaqueObjectOSerialBufferData_t(unsigned int count) : objects(count), names(1000) {}
    ~OpaqueObjectOSerialBufferData_t();

    DynamicStack_t<OpaqueType_t*> objects;
    DynamicStack_t<zstd::string*> names;
};

OpaqueObjectSerialBuffer_t::OpaqueObjectSerialBuffer_t(unsigned int count)
{
    data = new OpaqueObjectOSerialBufferData_t(count);
}

OpaqueObjectSerialBuffer_t::~OpaqueObjectSerialBuffer_t()
{
    delete data;
}

inline OpaqueObjectOSerialBufferData_t::~OpaqueObjectOSerialBufferData_t()
{
    while (names.getNumStacked())
        delete names.pop();
}

unsigned int OpaqueObjectSerialBuffer_t::addUniqueName(const char* name)
{
    for (unsigned int i = 0; i < data->names.getNumStacked(); ++i)
        if (*data->names[i] == name)
            return i;
    data->names.push(new zstd::string(name));
    return data->names.getNumStacked() - 1;
}

unsigned int OpaqueObjectSerialBuffer_t::getNameIndex(const char* name, bool required)
{
    for (unsigned int i = 0; i < data->names.getNumStacked(); ++i)
        if (*data->names[i] == name)
            return i;
    if (required)
        ModuleDebugBreak();
    return -1;
}

const char* OpaqueObjectSerialBuffer_t::getName(unsigned int index)
{
    return data->names[index]->c_str();
}

unsigned int OpaqueObjectSerialBuffer_t::getNameSize()
{
    return data->names.getNumStacked();
}

unsigned int OpaqueObjectSerialBuffer_t::addUniqueOpaqueObject(OpaqueType_t* object)
{
    return data->objects.pushUnique(object);
}

int OpaqueObjectSerialBuffer_t::getOpaqueObjectIndex(OpaqueType_t* object)
{
    int index = data->objects.indexOf(object);
    if (index < 0)
        ModuleDebugBreak();
    return index;
}

OpaqueType_t* OpaqueObjectSerialBuffer_t::getOpaqueObject(unsigned int index)
{
    return data->objects[index];
}

unsigned int OpaqueObjectSerialBuffer_t::getOpaqueTypeSize()
{
    return data->objects.getNumStacked();
}

inline unsigned int OpaqueObjectSerialBuffer_t::serialSize()
{
    ModuleDebugBreak();
    return 0;
}

void OpaqueObjectSerialBuffer_t::toSerial(SerialInfo_t& serial)
{
    serial.saveuint32(getNameSize());
    for (unsigned int i = 0; i < getNameSize(); ++i)
        serial.savestring(*data->names[i]);
    serial.saveuint32(getOpaqueTypeSize());
    for (unsigned int j = 0; j < getOpaqueTypeSize(); ++j)
        data->objects[j]->toSerial(serial, *this);
}

void OpaqueObjectSerialBuffer_t::fromSerial(SerialInfo_t& serial)
{
    unsigned int nameCount;
    serial.loaduint32(nameCount);
    data->names.reallocSize(nameCount);
    for (unsigned int i = 0; i < nameCount; ++i)
    {
        zstd::string* name = new zstd::string;
        serial.loadstring(*name);
        data->names.push(name);
    }

    unsigned int index;
    unsigned int objectCount;
    serial.loaduint32(objectCount);
    data->objects.reallocSize(objectCount);
    for (i = 0; i < objectCount; ++i)
    {
        serial.loaduint32(index);
        const char* typeName = getName(index);
        OpaqueType_t* object = produceOpaqueFromSerial(typeName, serial);
        data->objects.push(object);
    }
}

OpaqueType_t* OpaqueObjectSerialBuffer_t::produceOpaqueFromSerial(const char* name, SerialInfo_t& serial)
{
    OpaqueType_t* object = 0;
    RunTimeTypeLibrary_t::RunTimeTypeEntry_t* type = RunTimeTypeLibrary_t::getInstance()->lookupType(name);
    if (type)
        object = type->factory->produceOpaqueObjectFromSerial(name, serial, *this);
    else if (!stricmp(name, "Opaque UserType"))
        return ScriptHostInterface_t::getHostInterface()->produceOpaqueUserTypeFromSerial(serial, *this);
    else if (!stricmp(name, "ScriptEvent"))
        return ScriptHostInterface_t::getHostInterface()->produceScriptEventFromSerial(serial, *this);
    else
        ModuleDebugBreak();
    return object;
}
