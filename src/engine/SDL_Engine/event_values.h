#ifndef REH2_EVENT_VALUES_H
#define REH2_EVENT_VALUES_H

#include "engine/SDL_Engine/inevent.h"
#include "engine/SDL_Engine/scriptevents.h"

// VC6 decides which stack operations to inline in the translator body.
// A separate inline string function changes that decision for long events.
#define COPY_EVENT_STRING(Factory, Stack, Slot, Value)                     \
    do {                                                                   \
        OpaqueType_t* text = (Factory)->produceOpaqueObject("String", 0);  \
        text->setStringValue(Value);                                       \
        (Stack)[Slot].copyOpaque(text);                                    \
        text->dispose();                                                   \
    } while (0)

static inline ScriptEvent_t* TranslateStringEvent(ScriptEventFactory_t* factory, const char* name,
    const char* value)
{
    ScriptEvent_t* event = factory->createScriptEvent(name);
    if (event)
    {
        FixedStack_t& stack = *event->getEventData();
        COPY_EVENT_STRING(factory, stack, 0, value);
    }
    return event;
}

// Keep the three assignments in the enclosing translator. Introducing
// another call or block changes VC6's choice of inlined stack checks.
#define COPY_EVENT_FLOAT3(Stack, Slot, Values, Start)         \
    ((Stack)[Slot] = (Values)[Start],                         \
     (Stack)[(Slot) + 1] = (Values)[(Start) + 1],             \
     (Stack)[(Slot) + 2] = (Values)[(Start) + 2])

// ActorHit and ZHM2HitEvent share eleven words. The HM2 payload
// appends two more integers. Keep their distinct field names.
#define COPY_STANDARD_EVENT(Factory, Stack, Hit, Point, Kind, Part)   \
    do {                                                              \
        COPY_EVENT_FLOAT3(Stack, 0, Point, 0);                        \
        COPY_EVENT_FLOAT3(Stack, 3, (Hit)->direction, 0);             \
        Stack[6] = (Hit)->damage;                                     \
        Stack[7] = static_cast<int>((Hit)->source);                   \
        COPY_EVENT_STRING(Factory, Stack, 8, (Hit)->animation);       \
        Stack[9] = Kind;                                              \
        Stack[10] = Part;                                             \
    } while (0)

#endif
