#define REH2_STRING_INLINE_INITIALIZE
// As in the user type, buildCMM calls the shared vector copy.
// Preserve the two assign overloads between operator= and range assignment.
// VC6 then calls the typed allocator during string growth.
#define REH2_STRING_ASSIGN_BY_LENGTH
#pragma inline_depth(6)
#include "engine/system/module_operators.h"
#include "opaquetype_string.h"
#include "engine/SDL_Shared/dynamicarray.h"
#include "engine/SDL_Shared/hostinterface.h"
#include <ctype.h>
#include "engine/SDL_Shared/opaque_methoddata.h"
#include "engine/SDL_Shared/serialize.h"
#include "engine/system/module_debug.h"

enum { MaxCallMethodsInArray = 50 };
DEFINE_CALL_TABLE(OpaqueString_t, MaxCallMethodsInArray)

void OpaqueString_t::clean()
{
    cleanCMM();
}

OpaqueString_t::OpaqueString_t()
{
    if (!numCallMethods)
        buildCMM();
    text = new char[12];
    text[0] = 0;
    capacity = 12;
}

OpaqueString_t::~OpaqueString_t()
{
    delete[] text;
}

void OpaqueString_t::compare(OpaqueCallParameters_t& args)
{
    OpaqueString_t* a = static_cast<OpaqueString_t*>((*args.input)[0].object);
    OpaqueString_t* b = static_cast<OpaqueString_t*>((*args.input)[1].object);
    // Inequality can return the signed comparison result.
    if (*args.name == '!')
    {
        if (!stricmp(a->text, b->text))
            (*args.output)[0].setInt(0);
        else
        {
            int result = stricmp(a->text, b->text);
            (*args.output)[0].setInt(result);
        }
    }
    else
    {
        if (!stricmp(a->text, b->text))
            (*args.output)[0].setInt(1);
        else
        {
            int result = !stricmp(a->text, b->text);
            (*args.output)[0].setInt(result);
        }
    }
}

void OpaqueString_t::assignWithTypeCheck(OpaqueCallParameters_t& args)
{
    char buffer[100];
    buffer[0] = 1;
    if (!stricmp("=Bool", args.name))
        ScriptHostInterface_t::getHostInterface()->sprintf(buffer, "%s", (*args.input)[0].value ? "True" : "False");
    else
    {
        switch ((*args.input)[0].type)
        {
        case StackData_t::Integer:
            ScriptHostInterface_t::getHostInterface()->sprintf(buffer, "%i", (*args.input)[0].value);
            break;
        case StackData_t::Real:
            ScriptHostInterface_t::getHostInterface()->sprintf(buffer, "%f", (*args.input)[0].number);
            break;
        case StackData_t::Opaque:
        {
            OpaqueString_t* other = static_cast<OpaqueString_t*>((*args.input)[0].object);
            if (strlen(other->text) > capacity - 1)
            {
                delete[] text;
                text = new char[other->capacity];
                capacity = other->capacity;
            }
            strcpy(text, other->text);
            buffer[0] = 0;
            break;
        }
        default:
            ModuleDebugBreak();
        }
    }
    if (buffer[0])
    {
        if (strlen(buffer) >= capacity)
        {
            delete[] text;
            capacity = strlen(buffer) + 1;
            text = new char[capacity];
        }
        strcpy(text, buffer);
    }
    (*args.output)[0].copyOpaque(this);
}

void OpaqueString_t::toUpper(OpaqueCallParameters_t& args)
{
    OpaqueString_t* result = NewString();
    // Both targets copy only when growing the initial 12-byte buffer.
    if (result->capacity - 1 < strlen(text))
    {
        delete[] result->text;
        result->text = new char[capacity];
        result->capacity = capacity;
        strcpy(result->text, text);
    }
    for (char* p = result->text; *p; ++p)
        *p = toupper(*p);
    (*args.output)[0].copyOpaque(result);
    result->dispose();
}

void OpaqueString_t::contains(OpaqueCallParameters_t& args)
{
    OpaqueString_t* other = static_cast<OpaqueString_t*>((*args.input)[0].object);
    if (!ScriptHostInterface_t::getHostInterface()->stricmpwild(text, other->text))
        (*args.output)[0].setInt(1);
    else
        (*args.output)[0].setInt(0);
}

void OpaqueString_t::startsWith(OpaqueCallParameters_t& args)
{
    OpaqueString_t* other = static_cast<OpaqueString_t*>((*args.input)[0].object);
    istring value(text);
    if (value.find(other->text) == 0)
        (*args.output)[0].setInt(1);
    else
        (*args.output)[0].setInt(0);
}

void OpaqueString_t::endsWith(OpaqueCallParameters_t& args)
{
    OpaqueString_t* other = static_cast<OpaqueString_t*>((*args.input)[0].object);
    istring value(text);
    int index = value.rfind(other->text);
    // The original test excludes a suffix starting at index zero.
    if (index > 0 && index == value.size() - strlen(other->text))
        (*args.output)[0].setInt(1);
    else
        (*args.output)[0].setInt(0);
}

void OpaqueString_t::constAssign(OpaqueCallParameters_t& args)
{
    if (strlen((*args.input)[0].address) > capacity - 1)
    {
        delete[] text;
        capacity = strlen((*args.input)[0].address) + 1;
        text = new char[capacity];
    }
    strcpy(text, (*args.input)[0].address);
    (*args.output)[0].copyOpaque(this);
}

void OpaqueString_t::varAssign(OpaqueCallParameters_t& args)
{
    ModuleDebugBreak();
    (*args.output)[0] = (*args.input)[0];
}

void OpaqueString_t::concatString(OpaqueCallParameters_t& args)
{
    if (args.input->getSize() == 2)
    {
        OpaqueString_t* a = static_cast<OpaqueString_t*>((*args.input)[0].object);
        OpaqueString_t* b = static_cast<OpaqueString_t*>((*args.input)[1].object);
        int n = strlen(a->text) + strlen(b->text) + 1;
        if (n > capacity)
        {
            delete[] text;
            text = new char[n];
            capacity = n;
        }
        strcpy(text, a->text);
        strcpy(text + strlen(a->text), b->text);
        (*args.output)[0].copyOpaque(this);
    }
    else
        ModuleDebugBreak();
}

void OpaqueString_t::convertTo(const char*, AppendStack_t& result)
{
    result.push().copyOpaque(this);
}

DEFINE_BUILD_CMM(OpaqueString_t)
inline DEFINE_CLEAN_CMM(OpaqueString_t)

DEFINE_OPAQUE_REGISTRATION(OpaqueString_t)

void OpaqueString_t::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    methods.addMethod("toUpper", "String a", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::toUpper);
    methods.addMethod("startsWith", "int a", "String a");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::startsWith);
    methods.addMethod("endsWith", "int a", "String a");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::endsWith);
    methods.addMethod("contains", "int a", "String a");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::contains);
    methods.addMethod("=CStr", "", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::constAssign);
    methods.addMethod("=VStr", "", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::varAssign);
    methods.addMethod("=##Str", "", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::concatString);
    methods.addMethod("=Type", "", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::assignWithTypeCheck);
    methods.addMethod("==", "", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::compare);
    methods.addMethod("!=", "", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::compare);
    methods.addMethod("=Bool", "", "");
    if (methods.registerCalls)
        registerCallMethod(&OpaqueString_t::assignWithTypeCheck);
    methods.registerCalls = false;
    OpaqueType_t::addMethodDefinitions(methods);
}

void OpaqueString_t::opaqueCall(OpaqueCallParameters_t& args)
{
    if (args.method < numCallMethods)
        (this->*pCMArray[args.method])(args);
    else
    {
        args.method -= numCallMethods;
        OpaqueType_t::opaqueCall(args);
    }
}

void OpaqueString_t::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    buffer.addUniqueName(text);
}

OpaqueString_t::OpaqueString_t(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
    : OpaqueType_t(serial, buffer)
{
    if (!numCallMethods)
        buildCMM();
    fromSerial(serial, buffer);
}

OpaqueString_t* __fastcall OpaqueString_t::produceFromSerial(
    SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    return new OpaqueString_t(serial, buffer);
}

void OpaqueString_t::toSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    OpaqueType_t::toSerial(serial, buffer);
    serial.saveuint32(buffer.addUniqueName(text));
}

void OpaqueString_t::fromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    unsigned int index;
    serial.loaduint32(index);
    if (strlen(buffer.getName(index)) + 1 < 12)
        capacity = 12;
    else
        capacity = strlen(buffer.getName(index)) + 1;
    text = new char[capacity];
    strcpy(text, buffer.getName(index));
}

DEFINE_FACTORY_TYPE_INFO(OpaqueStringFactory_t)

OpaqueType_t* OpaqueStringFactory_t::produceOpaqueObjectFromSerial(
    const char*, SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    return OpaqueString_t::produceFromSerial(serial, buffer);
}

// Windows folds the two character searches. The PS2 debug symbols
// distinguish the mutable range in find from the const range in rfind.
template const char* __fastcall zstd::search(
    const char*, const char*, const char*, const char*, zstd::_Eq_traits<ichar_traits>);
