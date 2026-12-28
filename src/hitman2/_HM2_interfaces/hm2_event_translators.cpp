#include "hitman2/_HM2_interfaces/hm2_event_translators.h"
#include "engine/geomsextend/zactor_sound.h"
#include "engine/geomsextend/helprequest.h"
#include "engine/SDL_Engine/event_values.h"
#include "hitman2/characters/damage.h"
#include "engine/ScriptInterfaces/script_stack.h"
#include "engine/shared/vehicles/vehicleevents.h"

ScriptEvent_t* HM2EmptyEventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    return factory->createScriptEvent(name);
}

ScriptEvent_t* HM2SoundEventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        const ActorSoundMessage* sound = static_cast<const ActorSoundMessage*>(args);
        FixedStack_t& stack = *event->getEventData();
        // The middle two reals and both integers call checkType out of line.
        stack[0] = sound->position[0];
        WriteFloat(stack[1], sound->position[1]);
        WriteFloat(stack[2], sound->position[2]);
        stack[3] = sound->distance;
        WriteInt(stack[4], static_cast<int>(sound->source));
        WriteInt(stack[5], static_cast<int>(sound->data));
    }
    return event;
}

ScriptEvent_t* Signature_i_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        stack[0] = reinterpret_cast<int>(args);
    }
    return event;
}

ScriptEvent_t* Signature_ii_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        stack[0] = static_cast<int*>(args)[0];
        stack[1] = static_cast<int*>(args)[1];
    }
    return event;
}

ScriptEvent_t* Signature_iii_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        stack[0] = static_cast<int*>(args)[0];
        stack[1] = static_cast<int*>(args)[1];
        stack[2] = static_cast<int*>(args)[2];
    }
    return event;
}

ScriptEvent_t* Signature_fff_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        COPY_EVENT_FLOAT3(stack, 0, static_cast<float*>(args), 0);
    }
    return event;
}

ScriptEvent_t* VehicleEventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        // Both vector payloads begin with this pair. VehicleLastCall skips it.
        VehicleEventVectors* vectors = static_cast<VehicleEventVectors*>(args);
        FixedStack_t& stack = *event->getEventData();
        if (!stricmp(name, "VehicleNear"))
        {
            VehicleNearArgs* nearData = static_cast<VehicleNearArgs*>(args);
            COPY_EVENT_FLOAT3(stack, 0, (*vectors)[0], 0);
            COPY_EVENT_FLOAT3(stack, 3, (*vectors)[1], 0);
            stack[6] = static_cast<int>(nearData->ref);
        }
        else if (!stricmp(name, "VehicleLastCall"))
        {
            VehicleLastCallArgs* lastData = static_cast<VehicleLastCallArgs*>(args);
            stack[0] = lastData->distance;
            stack[1] = lastData->unknown;
            stack[2] = static_cast<int>(lastData->ref);
        }
        else
        {
            VehicleHitArgs* hitData = static_cast<VehicleHitArgs*>(args);
            COPY_EVENT_FLOAT3(stack, 0, (*vectors)[0], 0);
            COPY_EVENT_FLOAT3(stack, 3, (*vectors)[1], 0);
            stack[6] = hitData->speed;
            stack[7] = static_cast<int>(hitData->ref);
        }
    }
    return event;
}

ScriptEvent_t* HM2_Heavy_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        int* integers = static_cast<int*>(args);
        float* reals = static_cast<float*>(args);
        const char** strings = static_cast<const char**>(args);
        FixedStack_t& stack = *event->getEventData();
        if (!stricmp("AmbientBehaviorMeet", name))
        {
            COPY_EVENT_STRING(factory, stack, 1, strings[1]);
            stack[0] = integers[0];
            stack[2] = reals[2];
            stack[3] = integers[3];
            COPY_EVENT_FLOAT3(stack, 4, reals, 4);
        }
        else if (!stricmp("HelpRequest", name))
        {
            const HelpRequest* request = static_cast<const HelpRequest*>(args);
            COPY_EVENT_STRING(factory, stack, 5, request->name);
            COPY_EVENT_FLOAT3(stack, 0, reals, 0);
            stack[3] = request->type;
            stack[4] = static_cast<int>(request->target);
            stack[6] = static_cast<int>(request->source);
        }
        else if (!stricmp("MSG_ALARM_REFPOS", name))
        {
            stack[0] = integers[0];
            COPY_EVENT_FLOAT3(stack, 1, reals, 1);
        }
        // Both platforms test the same literal twice.
        else if (!stricmp("MusicEnter", name) || !stricmp("MusicEnter", name))
        {
            stack[0] = integers[0];
            stack[1] = integers[1];
            stack[2] = integers[2];
            stack[3] = integers[3];
            stack[4] = integers[4];
            stack[5] = integers[5];
            stack[6] = integers[6];
            stack[7] = integers[7];
        }
    }
    return event;
}

ScriptEvent_t* Signature_s_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    return TranslateStringEvent(factory, name, static_cast<const char*>(args));
}

ScriptEvent_t* Signature_is_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        stack[0] = static_cast<int*>(args)[0];
        COPY_EVENT_STRING(factory, stack, 1, static_cast<const char*>(args));
    }
    return event;
}

ScriptEvent_t* Signature_isi_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        stack[0] = static_cast<int*>(args)[0];
        stack[2] = static_cast<int*>(args)[2];
        COPY_EVENT_STRING(factory, stack, 1, static_cast<const char*>(args));
    }
    return event;
}

ScriptEvent_t* Signature_if_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        struct Values { int integer; float real; };
        Values* values = static_cast<Values*>(args);
        stack[0] = values->integer;
        stack[1] = values->real;
    }
    return event;
}

ScriptEvent_t* Signature_f_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        // The single real travels in the argument word itself.
        stack[0] = reinterpret_cast<float&>(args);
    }
    return event;
}

ScriptEvent_t* Signature_ptri_EventTranslator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        if (stack.getSize() > 0)
            stack[0] = *static_cast<int*>(args);
    }
    return event;
}

ScriptEvent_t* HM2ProjectilHit_Translator_t::handleEventTranslation(
    ScriptEventFactory_t* factory, const char* name, void* args)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        const ZHM2HitEvent* hit = static_cast<const ZHM2HitEvent*>(args);
        FixedStack_t& stack = *event->getEventData();
        COPY_STANDARD_EVENT(factory, stack, hit, hit->position, hit->ammoType, hit->bone);
        stack[11] = hit->type;
        stack[12] = hit->big;
    }
    return event;
}
