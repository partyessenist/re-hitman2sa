#ifndef REH2_SCRIPT_EVENTS_H
#define REH2_SCRIPT_EVENTS_H

#include "engine/SDL_Shared/runtime_typelib.h"
#include "engine/system/module_debug.h"

class ScriptEvent_t;

class ScriptEventFactory_t : public OpaqueFactory_t
{
public:
    virtual unsigned int typeInfoSerialSize(const char*)
    {
        ModuleDebugBreak();
        return 0;
    }
    virtual void typeInfoToSerial(const char*, SerialInfo_t&) {}
    virtual void typeInfoFromSerial(const char*, SerialInfo_t&) {}
    virtual ScriptEvent_t* createScriptEvent(const char*) = 0;
    virtual void recycle(ScriptEvent_t*) = 0;
};

#endif
