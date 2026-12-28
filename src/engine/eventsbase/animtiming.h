#ifndef REH2_ANIMTIMING_H
#define REH2_ANIMTIMING_H

#include "engine/zstdlib/dbread.h"
#include "engine/geomsbase/cameracommand.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom.h"

// Return whether RunOffScreen appeared before Loop in the packed event.
static inline bool ReadAnimationFlags(DBREAD& input, bool& offscreen, bool& loop)
{
    loop = (int)input != 0;
    if (input.GetType() == DataTag::Float)
        return false;
    offscreen = loop;
    loop = (int)input != 0;
    return true;
}

// Offscreen animations already update independently of camera messages.
static inline void WaitForAnimationCamera(CBaseEvent<ZGEOM>* event, const bool& offscreen)
{
    if (!offscreen)
    {
        event->m_geom->CameraMessages(true);
        event->Deactivate(EventType::FrameUpdate, false);
    }
}

// Enter and Leave consume the visibility branch even when RunOffScreen is set.
static inline bool HandleAnimationCamera(ZEventBase* event, unsigned short command, const bool& offscreen)
{
    if (command == CameraCommand::Enter)
    {
        if (!offscreen)
            event->Activate(EventType::FrameUpdate);
    }
    else if (command == CameraCommand::Leave)
    {
        if (!offscreen)
            event->Deactivate(EventType::FrameUpdate, false);
    }
    else
        return false;
    return true;
}

#endif
