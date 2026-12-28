#include "engine/ScriptInterfaces/std_event_translator.h"
#include "engine/geomsbase/zgeomfriend.h"
#include "engine/audio/soundengine/eventcontroller.h"
#include "engine/SDL_Engine/event_values.h"
#include "engine/geomsextend/zactor_hit.h"
#include "engine/zstdlib/ccom.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zgeom.h"

ScriptEvent_t* EmptyEventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    return factory->createScriptEvent(name);
}

ScriptEvent_t* TriggerEventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(reinterpret_cast<unsigned int>(args));
        const char* label;
        if (geom)
        {
            ZGeomFriend info(geom);
            label = info.m_pName;
        }
        else
        {
            // PS2 copies the diagnostic here. Its lifetime ends before the
            // call below, and VC6 drops the copy, leaving a dangling pointer.
            char error[] = "ERROR: no object defined";
            label = error;
        }
        (*event->getEventData())[0].object->setStringValue(label);
    }
    return event;
}

ScriptEvent_t* VisibleEventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        stack[0].setInt(reinterpret_cast<int>(args));
    }
    return event;
}

ScriptEvent_t* SoundEventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        // Provisional view. Both builds match the notification layout, but
        // neither script factory registers this translator.
        const CEVENTCONTROLLER::Notification* sound = static_cast<const CEVENTCONTROLLER::Notification*>(args);
        FixedStack_t& stack = *event->getEventData();
        COPY_EVENT_FLOAT3(stack, 0, sound->position, 0);
        stack[3] = static_cast<int>(sound->type);
        stack[4] = sound->distance;
        stack[5] = static_cast<int>(sound->source);
        stack[6] = static_cast<int>(sound->unknown);
        stack[7] = static_cast<int>(sound->data);
    }
    return event;
}

// File-local diagnostic retained in both builds. Neither link translator
// currently has an observed use of the missing-name text.
static char errtext[] = "ERROR: no anim name";

ScriptEvent_t* LinkEventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        int animID;
        static_cast<CSharedCom*>(args)->GetVal("lAnimID", &animID);
        stack[0] = animID;
    }
    return event;
}

ScriptEvent_t* StdEventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        const ActorHit* hit = static_cast<const ActorHit*>(args);
        FixedStack_t& stack = *event->getEventData();
        COPY_STANDARD_EVENT(factory, stack, hit, hit->point, hit->type, hit->part);
    }
    return event;
}

ScriptEvent_t* StringEventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    return TranslateStringEvent(factory, name, static_cast<const char*>(args));
}
