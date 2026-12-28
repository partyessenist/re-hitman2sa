#ifndef REH2_SCRIPT_FACTORY_H
#define REH2_SCRIPT_FACTORY_H

#include "script_methods.h"

// Global factories replace their saved instance on load. Each interface
// supplies its own consume path. Dialog also needs custom cleanup.
#define DEFINE_SCRIPT_SERIALIZATION(Owner)                                  \
    void Owner::toSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& b) \
    {                                                                       \
        OpaqueType_t::toSerial(serial, b);                                  \
    }                                                                       \
    void Owner::fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&) {}

#define DEFINE_GLOBAL_FACTORY(Owner, Global)                                \
    static Owner* Global = 0;                                               \
    OpaqueType_t* __fastcall Owner::produceFromSerial(                      \
        SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)           \
    {                                                                       \
        if (Global)                                                         \
            clean();                                                        \
        Global = new Owner(serial, buffer);                                 \
        Global->buildCMM();                                                 \
        return Global;                                                      \
    }

#endif
