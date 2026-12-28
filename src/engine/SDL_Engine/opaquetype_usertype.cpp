// buildCMM calls the shared copy and string destructor. Vector destruction
// and the first signature cleanup are inlined at this depth.
#define REH2_STRING_EXTERNAL_DESTRUCTOR
#pragma inline_depth(6)
#include "engine/system/module_operators.h"
#include "opaquetype_usertype.h"
#include "runtime_signature.h"
#include "scriptvm.h"
#include "engine/SDL_Shared/opaque_methoddata.h"
#include "engine/SDL_Shared/serialize.h"
#include "engine/system/module_debug.h"

enum { MaxCallMethodsInArray = 50 };
DEFINE_CALL_TABLE(OpaqueUserType_t, MaxCallMethodsInArray)

OpaqueUserType_t::OpaqueUserType_t(int count) : data(count)
{
    StackData_t empty;
    while (count--)
        data.push() = empty;
    if (!numCallMethods)
        buildCMM();
}

OpaqueUserType_t::~OpaqueUserType_t()
{
    cleanStack();
}

OpaqueUserType_t::OpaqueUserType_t(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
    : OpaqueType_t(serial, buffer), data(10)
{
    if (!numCallMethods)
        buildCMM();
    fromSerial(serial, buffer);
}

void OpaqueUserType_t::toSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    OpaqueType_t::toSerial(serial, buffer);
    serial.saveuint32(data.size);
    for (unsigned int i = 0; i < data.size; ++i)
        data.entries[i].toSerial(serial, buffer, 0);
}

void OpaqueUserType_t::fromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    unsigned int count;
    serial.loaduint32(count);
    data.flushAndReinit(count);
    for (unsigned int i = 0; i < count; ++i)
        data.push().fromSerial(serial, buffer, 0);
}

OpaqueUserType_t* __fastcall OpaqueUserType_t::produceFromSerial(
    SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    return new OpaqueUserType_t(serial, buffer);
}

void OpaqueUserType_t::cleanStack()
{
    while (data.size)
    {
        StackData_t value;
        data.pop(value);
        value.cleanup();
    }
}

void OpaqueUserType_t::clean()
{
    cleanCMM();
}

void OpaqueUserType_t::opaqueCall(OpaqueCallParameters_t& args)
{
    if (args.method < numCallMethods)
        (this->*pCMArray[args.method])(args);
    else
    {
        args.method -= numCallMethods;
        OpaqueType_t::opaqueCall(args);
    }
}

void OpaqueUserType_t::stackIdx(OpaqueCallParameters_t& args)
{
    unsigned int idx = (*args.input)[0].value;
    int type = data.entries[idx].type;
    switch (type)
    {
    case StackData_t::Empty:
    case StackData_t::Integer:
    case StackData_t::Real:
        (*args.output)[0] = data.entries[idx];
        break;
    case StackData_t::Opaque:
        (*args.output)[0].copyOpaque(data.entries[idx].object);
        break;
    default:
        ModuleDebugBreak();
    }
}

void OpaqueUserType_t::assignIdxConst(OpaqueCallParameters_t& args)
{
    unsigned int idx = (*args.input)[1].value;
    data.entries[idx].cleanup();
    data.entries[idx] = (*args.input)[0];
}

void OpaqueUserType_t::explodedAssign(OpaqueCallParameters_t& args)
{
    OpaqueUserType_t* value = NewUserType(data.size);
    for (unsigned int i = 0; i < data.size; ++i)
        value->data.entries[i] = (*args.input)[i];
    (*args.output)[0].copyOpaque(value);
    value->dispose();
}

void OpaqueUserType_t::convertTo(const char*, AppendStack_t& result)
{
    result.push().copyOpaque(this);
}

DEFINE_BUILD_CMM(OpaqueUserType_t)
inline DEFINE_CLEAN_CMM(OpaqueUserType_t)

DEFINE_OPAQUE_REGISTRATION(OpaqueUserType_t)

void OpaqueUserType_t::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    methods.addMethod("=IdxConst", "", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueUserType_t::assignIdxConst);
    methods.addMethod("stackIdx", "", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueUserType_t::stackIdx);
    methods.addMethod("explodedAssignIO", "", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueUserType_t::explodedAssign);
    methods.registerCalls = false;
    OpaqueType_t::addMethodDefinitions(methods);
}

void OpaqueUserType_t::initialize(RunTimeSignature_t* signature, Process_t* process)
{
    for (int i = 0; i < (int)signature->elements.getNumStacked(); ++i)
        signature->elements[i].type->initStackData(data.entries[i], &process->factory);
}

void OpaqueUserType_t::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    buffer.addUniqueName(getTypeName());
    for (unsigned int i = 0; i < data.size; ++i)
    {
        if (data.entries[i].type == StackData_t::Opaque)
        {
            buffer.addUniqueName(data.entries[i].object->getTypeName());
            data.entries[i].object->collectOpaqueInfo(buffer);
            buffer.addUniqueOpaqueObject(data.entries[i].object);
        }
    }
}

DEFINE_FACTORY_TYPE_INFO(OpaqueUserTypeFactory_t)

OpaqueType_t* OpaqueUserTypeFactory_t::produceOpaqueObjectFromSerial(
    const char*, SerialInfo_t&, OpaqueObjectSerialBuffer_t&)
{
    ModuleDebugBreak();
    return 0;
}
