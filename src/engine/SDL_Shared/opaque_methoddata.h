#ifndef REH2_OPAQUE_METHODDATA_H
#define REH2_OPAQUE_METHODDATA_H

#include <new.h>
#include "native_method_data.h"
#include "serialize.h"
#include "engine/SDL_Shared/sdl_vector.h"
#include "engine/system/module_debug.h"

class OpaqueMethodList_t
{
public:
    explicit OpaqueMethodList_t(bool calls) : registerCalls(calls)
#ifdef REH2_FULL_NIF
        , exportSignatures(!calls)
#endif
    {
        methods.reserve(50);
    }
    ~OpaqueMethodList_t();
    void addMethod(const char* name, const char* returns, const char* arguments);

    unsigned int serialSize()
    {
        unsigned int size = 4;
        for (unsigned int i = 0; i < methods.size(); ++i)
            size += methods[i]->serialSize();
        return size;
    }

    void toSerial(SerialInfo_t& serial)
    {
        serial.saveuint32(methods.size());
        for (unsigned int i = 0; i < methods.size(); ++i)
            methods[i]->toSerial(serial);
    }

    SDL::Vector<NativeMethodData_t*> methods;
    bool registerCalls;
#ifdef REH2_FULL_NIF
    // A derived interface clears registerCalls when visiting its base during
    // gameplay. That must not turn a dispatch-table build into an export.
    const bool exportSignatures;
#endif
};

inline OpaqueMethodList_t::~OpaqueMethodList_t()
{
    for (unsigned int i = 0; i < methods.size(); ++i)
        delete methods[i];
    methods.clear();
}

inline void OpaqueMethodList_t::addMethod(const char* name, const char* returns, const char* arguments)
{
    for (unsigned int i = 0; i < methods.size(); ++i)
        if (methods[i]->name == name)
            ModuleDebugBreak();

    NativeMethodData_t* method = new NativeMethodData_t(0);
    method->name = name;
    method->returns.setSignature(returns);
    method->arguments.setSignature(arguments);
#ifdef REH2_FULL_NIF
    // setSignature resolves type indices but leaves the source text empty.
    if (exportSignatures)
    {
        method->returns.text = returns;
        method->arguments.text = arguments;
    }
#endif
    methods.push_back(method);
    method->index = methods.size() - 1;
}

// The member pointer must retain its owner even in derived interfaces.
// SLUS gives the same pair of file-local names for each class.
#define DEFINE_CALL_TABLE(Owner, Limit)             \
    static Owner::CallMethod pCMArray[Limit] = {0}; \
    static unsigned int numCallMethods = 0;

// Unlike script interfaces, opaque registration overflow breaks directly.
#define DEFINE_OPAQUE_REGISTRATION(Owner)                     \
    void Owner::registerCallMethod(CallMethod method)         \
    {                                                         \
        if (numCallMethods < MaxCallMethodsInArray)           \
            pCMArray[numCallMethods++] = method;              \
        else                                                  \
            ModuleDebugBreak();                               \
    }

// Each buildCMM owns a temporary method list. The virtual call fills
// the class-specific table and can also add signature records to the list.
#define DEFINE_BUILD_CMM(Owner)                  \
    void Owner::buildCMM()                       \
    {                                            \
        if (!numCallMethods)                     \
        {                                        \
            OpaqueMethodList_t methods(true);    \
            addMethodDefinitions(methods);       \
        }                                        \
    }

#define DEFINE_CLEAN_CMM(Owner)                                             \
    void Owner::cleanCMM()                                                  \
    {                                                                       \
        memset(pCMArray, 0, sizeof(pCMArray));                              \
        numCallMethods = 0;                                                 \
    }

// The factory size includes an extra word beyond the count written by
// the list. Both targets add it before releasing the temporary object.
#define DEFINE_FACTORY_TYPE_INFO(Owner)                                   \
    unsigned int Owner::typeInfoSerialSize(const char* type)              \
    {                                                                     \
        OpaqueType_t* object = produceOpaqueObject(type, 0);              \
        OpaqueMethodList_t methods(false);                                \
        object->addMethodDefinitions(methods);                            \
        unsigned int size = methods.serialSize() + 4;                     \
        consumeOpaqueObject(object);                                      \
        return size;                                                      \
    }                                                                     \
    void Owner::typeInfoToSerial(const char* type, SerialInfo_t& serial)  \
    {                                                                     \
        OpaqueType_t* object = produceOpaqueObject(type, 0);              \
        OpaqueMethodList_t methods(false);                                \
        object->addMethodDefinitions(methods);                            \
        methods.toSerial(serial);                                         \
        consumeOpaqueObject(object);                                      \
    }                                                                     \
    void Owner::typeInfoFromSerial(const char*, SerialInfo_t&)            \
    {                                                                     \
        ModuleDebugBreak();                                               \
    }

#endif
