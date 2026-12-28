#ifndef REH2_INEVENT_H
#define REH2_INEVENT_H

#include "opaquetype_usertype.h"
#include "event_translator.h"

class ScriptEventFactory_t;

class ScriptEvent_t : public OpaqueUserType_t
{
public:
    ScriptEvent_t(unsigned int value, ScriptEventFactory_t* source)
        : OpaqueUserType_t(value), stack(data, 0, 0), factory(source)
    {
        name[0] = 0;
    }
    ScriptEvent_t(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer);
    virtual unsigned int serialSize();
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual const char* getTypeName() { return "ScriptEvent"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual FixedStack_t* getEventData();
    virtual void setEventName(const char*);
    virtual const char* getEventName();
    static ScriptEvent_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);

private:
    FixedStack_t stack;
    char name[32];
    ScriptEventFactory_t* factory;
};

class ScriptEngine_t;
struct ScriptEventManagerData_t;

class ScriptEventManager_t
{
public:
    ScriptEventManager_t(ScriptEngine_t* engine);
    ~ScriptEventManager_t();
    virtual void sendEvent(Process_t* process, const char* name, void* data);
    virtual void registerEvent(const char* name, ScriptEventTranslator_t* translator);
    virtual void unregisterEvent(const char* name, ScriptEventTranslator_t* translator);

private:
    ScriptEngine_t* engine;
    ScriptEventManagerData_t* data;
};

#endif
