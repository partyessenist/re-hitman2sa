#ifndef REH2_CHECKINSIDE_H
#define REH2_CHECKINSIDE_H

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zlist.h"

// The two event classes have distinct PS2 vtables and the same packed
// Windows members from +0x72 through +0x89.
#pragma pack(push, 1)
struct SCheckInside
{
    REF m_track;
    REF m_target;
    unsigned short m_enter;
    unsigned short m_leave;
    bool m_hide;
    bool m_followCamera;
    bool m_targetList;
    bool m_sendOwner;
    REF m_camera;
    unsigned short m_getFollowGeom;
    bool m_inside;
    bool m_first;
};
#pragma pack(pop)

#endif
