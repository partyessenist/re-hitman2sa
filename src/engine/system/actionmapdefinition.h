#ifndef REH2_ACTIONMAPDEFINITION_H
#define REH2_ACTIONMAPDEFINITION_H

#include "engine/system/actions.h"
#include "engine/system/actionactivation.h"

// The definition pointer follows the sentinel. Each map has a distinct
// virtual table and a separate startup initializer.
#define REH2_ACTION_MAP(name, debug) \
    class ZActionMap##name : public ZActionMapDefinition \
    { \
    public: \
        static SInputActionDefinition* m_pActionDefinitions; \
        virtual SInputActionDefinition* GetActionDefinitions() { return m_pActionDefinitions; } \
        virtual bool IsDebug() { return debug; } \
    }; \
    SInputActionDefinition* ZActionMap##name::m_pActionDefinitions = ZActionMapActions##name; \
    ZActionMap##name ZActionMap##name##Instance;

#endif
