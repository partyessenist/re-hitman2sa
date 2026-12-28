#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\zpathfinderblocker.cpp"

#include "zpathfinderblocker.h"
#include "zlnkobj.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/zbasegeom.h"

CPathUserProfile::CPathUserProfile()
{
    m_user = 0;
    m_canOpen = REH2_REGISTER_MESSAGE("CanOpen", 9);
    m_forceLock = false;
    m_forceOpen = false;
}

CPathUserProfile::CPathUserProfile(ZLNKOBJ* user)
{
    m_user = user;
    m_canOpen = REH2_REGISTER_MESSAGE("CanOpen", 17);
    m_forceLock = false;
    m_forceOpen = false;
}

CPathUserProfile::CPathUserProfile(unsigned int ref)
{
    m_user = static_cast<ZLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    m_canOpen = REH2_REGISTER_MESSAGE("CanOpen", 25);
    m_forceLock = false;
    m_forceOpen = false;
}

bool CPathUserProfile::CanOpenDoor(ZGEOM* door) const
{
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(m_user);
    door->SendCommand(m_canOpen, &ref, 0);
    return ref ? true : false;
}

bool CPathUserProfile::CanPassPerson(ZLNKOBJ*) const
{
    return false;
}

inline SuperUserPathFinder::SuperUserPathFinder()
{
}

inline SuperUserPathFinder::SuperUserPathFinder(ZLNKOBJ* user)
    : CPathUserProfile(user)
{
}

inline SuperUserPathFinder::SuperUserPathFinder(unsigned int ref)
    : CPathUserProfile(ref)
{
}

inline bool SuperUserPathFinder::CanOpenDoor(ZGEOM*) const
{
    return true;
}

inline bool SuperUserPathFinder::CanPassPerson(ZLNKOBJ*) const
{
    return true;
}

void CDoorBlocker::GetPos(float* pos) const
{
    if (m_door)
    {
        m_door->m_pBaseGeom->GetCen(pos);
        m_door->GetRootPoint(pos);
    }
}

bool CDoorBlocker::isOpen(const CPathUserProfile* profile)
{
    if (!profile)
        return true;
    return profile->CanOpenDoor(m_door);
}

void CDoorBlocker::Activate(const CPathUserProfile* profile)
{
    ZLNKOBJ* user = profile->GetUser();
    if (profile->m_forceLock)
        user->SendCommand(m_door, REH2_REGISTER_MESSAGE("ForceLock", 96), 0);
    if (profile->m_forceOpen)
        user->SendCommand(m_door, REH2_REGISTER_MESSAGE("ForceOpen71", 103),
            (void*)g_pSysInterface->m_engine->GeomPtrToRef(user));
    else
        user->SendCommand(m_door, REH2_REGISTER_MESSAGE("DoorOpen", 105),
            (void*)g_pSysInterface->m_engine->GeomPtrToRef(user));
}

// Keep the member by reference. GetRootPoint reloads the pointer after GetPos.
static inline void GetBlockerPosition(ZGEOM* const& geom, float* pos)
{
    if (geom)
    {
        geom->m_pBaseGeom->GetPos(pos);
        geom->GetRootPoint(pos);
    }
}

void CPersonBlocker::GetPos(float* pos) const
{
    GetBlockerPosition(m_geom, pos);
}

bool CPersonBlocker::isOpen(const CPathUserProfile*)
{
    return false;
}

void CPersonBlocker::Activate(const CPathUserProfile* profile)
{
    profile->GetUser();
}

void CLiftBlocker::GetPos(float* pos) const
{
    GetBlockerPosition(m_geom, pos);
}

bool CLiftBlocker::isOpen(const CPathUserProfile*)
{
    return true;
}

void CLiftBlocker::Activate(const CPathUserProfile* profile)
{
    profile->GetUser();
}
