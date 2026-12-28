#include "baseevent.h"
#include "engine/system/uprintf.h"
#include "zgeom.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/frameupdatetimer.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/reftab.h"

#include <new.h>
#include <string.h>

EVENTDAT::EVENTDAT()
{
    m_timeData = 0;
    m_type = 0;
    m_data = 0;
    m_value = 0;
    m_owner = 0;
    m_command = 0;
}

EVENTDAT::~EVENTDAT()
{
    if (m_start.GetDataBlock())
        ::operator delete(m_start.GetDataBlock());
}

static inline TIMETYPE EventTime(float seconds)
{
    TIMETYPE time;
    // VC6 folds the negative scale into the multiplication before conversion.
    time.secs = g_pSysInterface->m_frameTime.secs - static_cast<int>(seconds * -1024.0f);
    return time;
}

void ZEventBase::Activate(unsigned int mask)
{
    mask &= ~m_active & (EventType::TimeUpdate | EventType::FrameUpdate | EventType::PushPopScene);
    if (mask)
    {
        m_mask |= mask;
        ZBaseGeom* owner = g_pSysInterface->m_engine->GeomRefToBasePtr(m_event.m_owner);
        if (owner->Active())
        {
            m_active |= mask;
            if (mask & EventType::TimeUpdate)
            {
                m_time = EventTime(g_pSysInterface->m_engine->m_fEvenOutTimers * m_interval);
                g_pSysInterface->m_engine->m_fEvenOutTimers += 0.1f;
                if (1.0f <= g_pSysInterface->m_engine->m_fEvenOutTimers)
                    g_pSysInterface->m_engine->m_fEvenOutTimers = 0.0f;
            }
            g_pSysInterface->m_engine->AddEventToUpdateLists(this, mask);
        }
    }
}

void ZEventBase::Deactivate(unsigned int mask, bool keep)
{
    mask &= m_active & (EventType::TimeUpdate | EventType::FrameUpdate | EventType::PushPopScene);
    if (mask)
    {
        m_active &= ~mask;
        if (!keep)
            m_mask &= ~mask;
        g_pSysInterface->m_engine->RemoveEventFromUpdateLists(this, mask);
    }
}

void ZEventBase::SetPause(float seconds)
{
    m_pause = EventTime(seconds);
}

void ZEventBase::UnPause()
{
    m_pause = TIMETYPE();
}

int ZEventBase::Call(unsigned int type, void* data, int value)
{
    if (type == EventType::Init && (m_flags & EventFlag::InitCalled))
        return 1;
    if (type == EventType::Init2 && (m_flags & EventFlag::Init2Called))
        return 1;

    ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(m_event.m_owner);
    if (!(m_flags & EventFlag::InitCalled) && (m_mask & EventType::Init) && !(type & EventType::Init))
    {
        if (type != EventType::End)
            REH2_UPRINTF("IMPORTANT: %s->%s's callevent was ejected, because geom wasn't initialized first. Needs to be fixed!!!",
                (char*)owner->CalcTotalName(true), m_name);
        return 1;
    }
    if (type == EventType::End)
    {
        if (!(m_mask & (EventType::Init | EventType::End)))
            return 0;
        if (!(m_flags & EventFlag::InitCalled))
            return 0;
    }
    else if (!(m_flags & EventFlag::InitCalled) && (m_mask & EventType::Init) && type != EventType::Init)
    {
        REH2_UPRINTF("WARNING: Trying to call event %s on geom %s when event has not been initialized yet.",
            m_name, (char*)owner->CalcTotalName(true));
        return 1;
    }

    void* oldData = m_event.m_data;
    int oldValue = m_event.m_value;
    unsigned int oldCommand = m_event.m_command;
    int oldType = m_event.m_type;
    m_event.m_data = data;
    m_event.m_value = value;
    m_event.m_type = type;
    m_event.m_reader = m_event.m_start;
    m_event.m_command = (unsigned short)value;

    if (!g_pSysCom->m_timeData && m_event.m_timeData)
        m_event.m_timeData = 0;
    // The Windows timing path assumes collection cannot start inside DoEvent.
    int start;
    if ((type & 0x38) && g_pSysCom->m_timeData)
        start = (int)g_pSysInterface->TimeStampCounter("Z:\\code\\engine\\geomsbase\\baseevent.cpp", 133);

    unsigned int ref = m_event.m_owner;
    DoEvent(&m_event);
    if (!g_pSysInterface->m_engine->GeomRefToPtr(ref))
        return 0;

    if ((type & 0x38) && g_pSysCom->m_timeData)
    {
        int elapsed = (int)g_pSysInterface->TimeStampCounter("Z:\\code\\engine\\geomsbase\\baseevent.cpp", 149) - start;
        if (!m_event.m_timeData)
        {
            FrameUpdateTimer::AllocateTimeData(m_event.m_timeData);
            m_event.m_timeData->m_rGeom = m_event.m_owner;
            m_event.m_timeData->m_rEvent = ConvPtr(this);
            m_event.m_timeData->m_lCurType = type;
            m_event.m_timeData->m_pTimerName = m_name;
        }
        m_event.m_timeData->m_lCurTime += elapsed;
    }
    if (m_event.m_type & EventType::Init)
        m_flags |= EventFlag::InitCalled;
    if (m_event.m_type & EventType::Init2)
        m_flags |= EventFlag::Init2Called;
    if (m_flags & EventFlag::RemoveRequested)
    {
        m_event.m_type = EventType::End;
        DoEvent(&m_event);
        m_flags |= EventFlag::EndForRemoval;
        Delete(owner);
    }
    else
    {
        m_event.m_data = oldData;
        m_event.m_value = oldValue;
        m_event.m_command = (unsigned short)oldCommand;
        m_event.m_type = oldType;
    }
    return 1;
}

void ZEventBase::SetTimerInterval(float interval)
{
    if (g_pSysInterface->m_engine->GeomRefToPtr(m_event.m_owner))
        m_interval = interval;
}

void ZEventBase::Remove()
{
    m_flags |= EventFlag::RemoveRequested;
}
