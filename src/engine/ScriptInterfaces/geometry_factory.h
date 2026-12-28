#ifndef REH2_GEOMETRY_FACTORY_H
#define REH2_GEOMETRY_FACTORY_H

#include "script_methods.h"
#include "engine/SDL_Engine/Glacier/saveload.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"

// Each level writes its own reference after its base. Keep the stream
// access in the constructor, after the virtual fromSerial step.
#define DEFINE_GEOMETRY_SERIALIZATION(Owner, Base, Type, Member)            \
    Owner::Owner(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)  \
        : Base(serial, buffer)                                              \
    {                                                                       \
        incMapCount();                                                      \
        fromSerial(serial, buffer);                                         \
        unsigned int ref;                                                   \
        static_cast<LoadSerialInfo_t&>(serial).gameStream() >> ref;         \
        Member = (Type*)g_pSysInterface->m_engine->GeomRefToPtr(ref);  \
    }                                                                       \
    void Owner::toSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& b) \
    {                                                                       \
        Base::toSerial(serial, b);                                          \
        static_cast<SaveSerialInfo_t&>(serial).gameStream() <<              \
            g_pSysInterface->m_engine->GeomPtrToRef((ZGEOM*)Member);   \
    }                                                                       \
    void Owner::fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&) {}

#define DEFINE_SERIAL_PRODUCER(Owner)                                       \
    OpaqueType_t* __fastcall Owner::produceFromSerial(                      \
        SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)           \
    {                                                                       \
        return new Owner(serial, buffer);                                   \
    }

#define DEFINE_GEOMETRY_PRODUCER(Owner, Type)                               \
    OpaqueType_t* __fastcall Owner::produce(int arg)                        \
    {                                                                       \
        return new Owner((Type*)arg);                                       \
    }

#define DEFINE_GEOMETRY_CONSUMER(Owner)                                     \
    void Owner::consume(OpaqueType_t* object) { delete object; }

#define DEFINE_GEOMETRY_CLEAN(Owner)                                        \
    void Owner::clean() {}

#define DEFINE_GEOMETRY_PRODUCERS(Owner, Type)                              \
    DEFINE_SERIAL_PRODUCER(Owner)                                           \
    DEFINE_GEOMETRY_PRODUCER(Owner, Type)

#define DEFINE_GEOMETRY_FACTORY(Owner, Type)                                \
    DEFINE_GEOMETRY_PRODUCERS(Owner, Type)                                  \
    DEFINE_GEOMETRY_CONSUMER(Owner)                                         \
    DEFINE_GEOMETRY_CLEAN(Owner)

#define DEFINE_COUNTED_GEOMETRY_FACTORY(Owner, Type)                        \
    DEFINE_GEOMETRY_PRODUCERS(Owner, Type)                                  \
    DEFINE_GEOMETRY_CONSUMER(Owner)                                         \
    DEFINE_INSTANCE_COUNT(Owner)                                            \
    DEFINE_GEOMETRY_CLEAN(Owner)

#endif
