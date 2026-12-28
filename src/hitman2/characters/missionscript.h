#ifndef REH2_MISSION_SCRIPT_H
#define REH2_MISSION_SCRIPT_H

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom.h"

// Shared operations of the mission events which forward messages to a script.
inline ZGEOM* ResolveScriptTarget(const REF& target)
{
    return g_pSysInterface->m_engine->GeomRefToPtr(target);
}

inline bool SaveScriptTarget(ZEventBase* event, ZSaveGame* save, const REF& target)
{
    if (!event->ZEventBase::Save(save))
        return false;
    *save << target;
    return true;
}

inline bool LoadScriptTarget(ZEventBase* event, ZLoadGame* load, REF& target)
{
    if (!event->ZEventBase::Load(load))
        return false;
    *load >> target;
    return true;
}

#endif
