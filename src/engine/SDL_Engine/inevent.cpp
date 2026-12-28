// Through SDL::Map and zstd::map the event data destructor inlines
// the tree cleanup through the pair's deleting destructor.
#pragma inline_depth(7)
// The erased pair expands the string destructor through the empty char range cleanup.
#define REH2_STRING_CHAR_RANGE
#include "engine/system/module_operators.h"
#include <new>
#include "scriptengine.h"
#include "inevent.h"
#include "engine/SDL_Shared/serialize.h"
#include "engine/system/module_debug.h"

FixedStack_t* ScriptEvent_t::getEventData()
{
    stack.reset();
    return &stack;
}

void ScriptEvent_t::setEventName(const char* value)
{
    if (strlen(value) > 30)
        ModuleDebugBreak();
    strcpy(name, value);
}

const char* ScriptEvent_t::getEventName()
{
    return name;
}

void ScriptEvent_t::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    OpaqueUserType_t::collectOpaqueInfo(buffer);
    buffer.addUniqueName(getTypeName());
}

unsigned int ScriptEvent_t::serialSize()
{
    ModuleDebugBreak();
    return 0;
}

void ScriptEvent_t::toSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    OpaqueUserType_t::toSerial(serial, buffer);
    serial.savecharptr(name);
}

void ScriptEvent_t::fromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    OpaqueUserType_t::fromSerial(serial, buffer);
    const char* value;
    serial.loadcharptr(value);
    strcpy(name, value);
}

ScriptEvent_t::ScriptEvent_t(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
    : OpaqueUserType_t(serial, buffer), stack(data, 0, 0), factory(0)
{
    istring value;
    serial.loadistring(value);
    if (value.size() > sizeof(name))
        ModuleDebugBreak();
    strcpy(name, value.c_str());
}

ScriptEvent_t* __fastcall ScriptEvent_t::produceFromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    return new ScriptEvent_t(serial, buffer);
}

struct ScriptEventManagerData_t
{
    typedef SDL::Map<istring, ScriptEventTranslator_t*, 0> EventMap;
    EventMap events;
};

ScriptEventManager_t::ScriptEventManager_t(ScriptEngine_t* owner)
    : engine(owner), data(new ScriptEventManagerData_t)
{
}

ScriptEventManager_t::~ScriptEventManager_t()
{
    delete data;
}

void ScriptEventManager_t::registerEvent(const char* name, ScriptEventTranslator_t* translator)
{
    data->events[name] = translator;
}

void ScriptEventManager_t::unregisterEvent(const char* name, ScriptEventTranslator_t* translator)
{
    ScriptEventManagerData_t::EventMap::iterator i = data->events.find(name);
    if (i != data->events.end() && i->second == translator)
        data->events.erase(i);
}

void ScriptEventManager_t::sendEvent(Process_t* process, const char* name, void* args)
{
    if (!engine->checkValidProcess(process))
    {
        ModuleDebugBreak();
        return;
    }
    if (!stricmp("ScriptEvent", name))
    {
        name = *static_cast<const char**>(args);
        args = static_cast<const char**>(args) + 1;
    }

    ScriptEventManagerData_t::EventMap::iterator i = data->events.find(name);
    if (i != data->events.end())
    {
        ScriptEvent_t* event = i->second->handleEventTranslation(process, name, args);
        if (event)
        {
            process->enqueueScriptEvent(event);
            engine->handleEventsForProcess(process);
        }
    }
}
