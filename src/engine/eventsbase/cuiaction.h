#ifndef REH2_CUIACTION_H
#define REH2_CUIACTION_H

#include "engine/eventsbase/action.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/reftab_run.h"

// Shared inventory definition. The character units use local helpers.
unsigned int __fastcall AddCUIAction(ZGEOM* geom, const char* name, const char* text, int type,
                                   unsigned short message, unsigned int ref, int priority, int value);

static inline unsigned int __fastcall CreateCUIAction(ZGEOM* geom, const char* name, const char* text, int type,
                                   unsigned short message, unsigned int ref, int priority, int value)
{
    unsigned int refAction = 0;
    CAction* action = (CAction*)geom->AddEventRunTime("ZGEOM_Action", 0);
    if (action)
    {
        action->Call(EventType::Init, geom, 0);
        action->Initialize(name, text, (EActionType)type, message, ref, priority, value, 0);
        action->Call(EventType::Init2, 0, 0);
        refAction = ConvPtr(action);
    }
    return refAction;
}

// Both game units embed their own source path and line in the removal message.
static inline void __fastcall RemoveNamedCUIAction(ZGEOM* geom, const char* name, char* file, int line)
{
    geom->SendCommand(g_pSysInterface->m_engine->RegisterZMsg(
        "RemoveNamedAction", 0, file, line), (void*)name, 0);
}

// Keep the table and cached message live across the virtual calls.
// The inventory registers its own message before walking its action list.
static inline void RemoveActions(REFTAB32* const& actions, const unsigned short& remove)
{
    RefRun iter;
    REH2_FOR_EACH_REF(actions, iter, id)
    {
        CAction* action = static_cast<CAction*>(ResolveReference(id));
        if (action)
            action->Call(EventType::Command, 0, remove);
    }
}

#endif
