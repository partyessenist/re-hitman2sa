#ifndef REH2_SOUNDROOMS_INLINE_H
#define REH2_SOUNDROOMS_INLINE_H

#include "engine/drawing/renderbase.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/zroom.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/reftab.h"

template<class Source>
static inline bool SoundRoomAllowed(Source* source, ZGEOM* room, bool excludeRoot)
{
    if (excludeRoot && room == g_pSysInterface->m_engine->m_pRoot)
        return false;
    if (!source->AllowedRooms() && !source->ExcludedRooms())
        return true;
    RefRun it;
    REFTAB* allowed = source->AllowedRooms();
    if (allowed && allowed->Count())
    {
        allowed->RunInitNxtRef(&it);
        for (unsigned int ref = allowed->RunNxtRef(&it); it._RunPtr; ref = allowed->RunNxtRef(&it))
            if (room == g_pSysInterface->m_engine->GeomRefToPtr(ref))
                return true;
        return false;
    }
    REFTAB* excluded = source->ExcludedRooms();
    if (excluded && excluded->Count())
    {
        excluded->RunInitNxtRef(&it);
        for (unsigned int ref = excluded->RunNxtRef(&it); it._RunPtr; ref = excluded->RunNxtRef(&it))
            if (room == g_pSysInterface->m_engine->GeomRefToPtr(ref))
                return false;
    }
    return true;
}

static inline ZGEOM* CurrentSoundRoom()
{
    unsigned int ref = g_pSysInterface->m_currentRender->GetCamera(0);
    ZROOM* room = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref))->CurrentRoom();
    if (!room)
        room = g_pSysInterface->m_engine->m_pRoot;
    return room;
}

#endif
