#ifndef REH2_SOUNDSTOP_INLINE_H
#define REH2_SOUNDSTOP_INLINE_H

#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/geomsbase/zsndobj.h"

// Provisional helper. Some callers already tested the handle.
// The caller owns clearing its reference after the lookup.
inline void DeleteSoundObject(const SREF& ref)
{
    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
    if (sound)
        delete sound;
}

// Keep StopSound on its owner. ZMoveOnSpline dispatches it virtually,
// while the scope camera calls it directly. Both clear only after return.
template<class Owner>
inline void StopAndClearSound(Owner* owner, SREF Owner::* member)
{
    if (owner->*member)
    {
        owner->StopSound(owner->*member);
        owner->*member = 0;
    }
}

#endif
