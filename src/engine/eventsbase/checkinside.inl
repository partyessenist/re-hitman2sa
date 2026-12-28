// Shared implementation for the engine and laser-door events. The including
// unit supplies the owning class, save format and actor filter.
#include "engine/geomsbase/geomcenter.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsextend/zactor.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/zstring.h"
#include "engine/eventsbase/checktrack_inline.h"

void CheckInsideEvent::ReadInput(DBREAD& input)
{
    m_state.m_track = static_cast<REF>(input);
    m_state.m_target = static_cast<REF>(input);
    m_state.m_enter = static_cast<unsigned short>(input);
    m_state.m_leave = static_cast<unsigned short>(input);
    ReadCheckFlags(input, m_state.m_hide, m_state.m_followCamera, m_state.m_targetList);
    m_state.m_sendOwner = static_cast<int>(input) != 0;
    m_state.m_camera = ReadSceneCom("MainCamera");
}

void CheckInsideEvent::Init(ZGEOM*, DBREAD& input)
{
    ReadInput(input);
    if (!m_state.m_target && !m_state.m_targetList)
        m_state.m_target = ReadSceneCom("HitmanGround");
    if (!m_state.m_track)
        m_state.m_track = ReadSceneCom("HitmanGround");
    if (!m_state.m_target)
        m_state.m_target = g_pSysInterface->m_engine->GeomPtrToRef(FindNamedList("TrackLinkObjects"));
    if (m_state.m_hide)
        m_geom->Hide(true);
    if (!g_pSysInterface->m_engine->GeomRefToPtr(m_state.m_track) && !m_state.m_followCamera)
    {
        m_geom->CalcTotalName(true);
        Remove();
        return;
    }
    if (m_state.m_followCamera && !g_pSysInterface->m_engine->GeomRefToPtr(m_state.m_camera))
    {
        (char*)m_geom->CalcTotalName(true);
        Remove();
        return;
    }
    m_geom->DispBound(true);
}

bool CheckInsideEvent::Save(ZSaveGame* save)
{
    ZEventBase::Save(save);
    *save << m_state.m_inside;
    *save << m_state.m_first;
    *save << m_state.m_target;
    if (saveTrack)
        *save << m_state.m_track;
    return true;
}

bool CheckInsideEvent::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    ReadInput(*GetInput());
    *load >> m_state.m_inside;
    *load >> m_state.m_first;
    *load >> m_state.m_target;
    if (saveTrack)
        *load >> m_state.m_track;
    return true;
}

ZGEOM* CheckInsideEvent::GetTrackObj()
{
    if (!m_state.m_followCamera)
        return g_pSysInterface->m_engine->GeomRefToPtr(m_state.m_track);
    ZGEOM* geom = GetCheckFollowGeom(m_state.m_camera, m_state.m_getFollowGeom);
    if (geom)
        return geom;
    return ReadSceneGeom<ZGEOM>("HitmanGround");
}

void CheckInsideEvent::TimeUpdate()
{
    ZGEOM* track = GetTrackObj();
    if (track)
    {
        if (track->IsDerivedFrom(ZLIST::TypeID))
            CheckInsideList(static_cast<ZLIST*>(track));
        else
            CheckInsideGeom(track);
        m_state.m_first = false;
    }
}

void CheckInsideEvent::CheckInsideGeom(ZGEOM* geom)
{
    if (CenterInsideBox(m_geom, geom))
    {
        if (m_state.m_first || !m_state.m_inside)
        {
            m_state.m_inside = true;
            SendMessage(m_state.m_enter);
        }
    }
    else if (m_state.m_inside)
    {
        m_state.m_inside = false;
        SendMessage(m_state.m_leave);
    }
}

void CheckInsideEvent::CheckInsideList(ZLIST* list)
{
    bool inside = false;
    if (list->m_refs)
    {
        RefRun iter;
        REH2_FOR_EACH_REF(list->m_refs, iter, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (skipInactiveActors && geom->IsDerivedFrom(ZActor::TypeID) &&
                ((ZActor*)geom)->GetActorState() == ZActor::Inactive)
                continue;
            if (CenterInsideBox(m_geom, geom))
            {
                inside = true;
                break;
            }
        }
    }
    if (inside && (m_state.m_first || !m_state.m_inside))
    {
        m_state.m_inside = true;
        SendMessage(m_state.m_enter);
    }
    else if (m_state.m_inside && !inside)
    {
        m_state.m_inside = false;
        SendMessage(m_state.m_leave);
    }
}

void CheckInsideEvent::SendMessage(unsigned short message)
{
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_state.m_target);
    if (!target)
        return;
    unsigned int self = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
    if (m_state.m_targetList && target->IsDerivedFrom(ZLIST::TypeID))
    {
        ZLIST* list = static_cast<ZLIST*>(target);
        if (list->m_refs)
        {
            RefRun iter;
            REH2_FOR_EACH_REF(list->m_refs, iter, ref)
                m_geom->SendCommand(ref, message, (void*)(m_state.m_sendOwner ? self : ref));
        }
    }
    else
        m_geom->SendCommand(m_state.m_target, message, (void*)(m_state.m_sendOwner ? self : m_state.m_track));
}
