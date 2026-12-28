#ifndef REH2_NIF_FACTORY_H
#define REH2_NIF_FACTORY_H

#include "script_methods.h"
#include "engine/SDL_Shared/opaque_factory.h"
#include <string.h>

#define CREATE_INTERFACE(Name, Class) \
    if (!stricmp(Name, type)) return Class::produce(value);
#define LOAD_INTERFACE(Name, Class) \
    if (!stricmp(Name, type)) return Class::produceFromSerial(serial, buffer);

// Both dispatchers use the same ordered names. Only the loading path
// clears the result after the unknown-name break (VC6 warning C4715).
#define DEFINE_NIF_FACTORY(Owner, Types)                                             \
    OpaqueType_t* Owner::produceOpaqueObjectFromSerial(                              \
        const char* type, SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)  \
    {                                                                                \
        Types(LOAD_INTERFACE)                                                        \
        ModuleDebugBreak();                                                          \
        return 0;                                                                    \
    }                                                                                \
    OpaqueType_t* Owner::produceOpaqueObject(const char* type, int value)            \
    {                                                                                \
        Types(CREATE_INTERFACE)                                                      \
        ModuleDebugBreak();                                                          \
    }                                                                                \
    DEFINE_FACTORY_CONSUME(Owner)                                                    \
    DEFINE_FACTORY_TYPE_INFO(Owner)

#endif
