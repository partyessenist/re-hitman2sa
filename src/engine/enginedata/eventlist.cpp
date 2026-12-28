#include "eventlist.h"
#include "frameupdatetimer.h"
#include "engine/system/_wintel/sysinterfacewintel.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom.h"
#include "enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/quicksort.h"

#include "engine/zstdlib/zstring.h"

#include <malloc.h>
#include <string.h>

ZEventList::ZEventList(unsigned int capacity, unsigned int addCapacity, unsigned int limit)
{
    m_capacity = capacity;
    m_addCapacity = addCapacity;
    m_limit = limit;
    m_events = new unsigned int[capacity];
    m_add = new unsigned int[addCapacity];
    m_count = 0;
    m_addCount = 0;
    m_removeCount = 0;
    m_updating = false;
}

ZEventList::~ZEventList()
{
    delete[] m_events;
    delete[] m_add;
}

unsigned int ZEventList::NrEvents()
{
    return m_count;
}

void ZEventList::Update()
{
    // Windows advances by one or three slots. PS2 always visits every slot.
    const unsigned int& bits = static_cast<ZSysInterfaceWin*>(g_pSysInterface)->m_counter | 0x10;
    unsigned int stride = (bits >> 4) & 3;
    RemoveAddEvents();
    m_updating = true;
    g_pSysInterface->m_eventTime = g_pSysInterface->m_frameTime;
    bool paused = g_pSysInterface->m_engine->IsPaused();
    ZEventBase* only = g_pSysInterface->m_engine->GetOnlyEventUpdate();
    for (unsigned int i = 0; i < m_count;)
    {
        unsigned int ref = m_events[i];
        i += stride;
        ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
        if (!event || !(event->m_active & EventType::FrameUpdate))
            continue;
        unsigned int ownerRef = event->m_event.m_owner;
        ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(ownerRef);
        if (event->m_pause.secs)
        {
            if (g_pSysInterface->m_frameTime.secs < event->m_pause.secs)
                continue;
            event->m_pause = TIMETYPE();
        }
        if ((!paused || (event->m_mask & RoutCase::UpdateWhenPaused)) && event->m_classCall)
        {
            if (!only || only == event)
                g_frameTimer.ClassFrameUpdate(owner, event);
        }
        else if (!paused || (event->m_mask & RoutCase::UpdateWhenPaused))
        {
            if (!only || only == event)
                g_frameTimer.EventFrameUpdate(event);
        }
    }
    m_updating = false;
}

unsigned int ZEventList::GetSortVal(ZEventBase* event)
{
    return event->m_priority;
}

void ZEventList::AddEvent(ZEventBase* event)
{
    if (m_addCapacity <= m_addCount)
    {
        if (m_updating)
            return;
        RemoveAddEvents();
    }
    if (m_addCount < m_addCapacity)
    {
        m_add[m_addCount] = ConvPtr(event);
        ++m_addCount;
    }
}

void ZEventList::RemoveEvent(ZEventBase*)
{
    // The threshold is fixed even though the constructor accepts a third limit.
    if (++m_removeCount > 200 && !m_updating)
    {
        RemoveEvents();
        m_removeCount = 0;
    }
}

static inline void EventOrder(ZEventBase* event, unsigned int& order)
{
    order = 0;
    if (event)
    {
        if (event->m_classCall)
        {
            ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(event->m_classCall);
            if (owner)
                order = owner->m_classInfo->m_iClassInfoNr;
        }
        else
            order = static_cast<ZBaseConRout*>(event)->m_routInfo->m_iClassInfoNr;
        order = event->m_order | (order << 20);
    }
}

void ZEventList::SortAddList()
{
    if (m_addCount)
    {
        unsigned int* keys = static_cast<unsigned int*>(_alloca(m_addCount * sizeof(unsigned int)));
        int count = 0;
        int i;
        for (i = 0; i != m_addCount; ++i)
        {
            ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(m_add[i]));
            if (event)
            {
                m_add[count] = m_add[i];
                keys[count] = GetSortVal(event);
                ++count;
            }
        }
        if (count > 1)
        {
            QuickSort(keys, m_add, 0, count - 1);
            // Reuse the key buffer to sort each equal-priority run by class and event order.
            unsigned int priority = keys[0];
            int first = 0;
            for (i = 0; i != count; ++i)
            {
                unsigned int next = keys[i];
                if (priority != next)
                {
                    if (i - first > 1)
                        QuickSort(keys + first, m_add + first, 0, i - first - 1);
                    priority = next;
                    first = i;
                }
                unsigned int order;
                EventOrder(static_cast<ZEventBase*>(ResolveReference(m_add[i])), order);
                keys[i] = order;
            }
            if (i - first > 1)
                QuickSort(keys + first, m_add + first, 0, i - first - 1);
        }
        m_addCount = count;
    }
}

inline void ZEventList::AppendPending(unsigned int ref, unsigned int& count)
{
    ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
    if ((event->m_active & EventType::FrameUpdate)
            && !(event->m_listFlags & EventType::FrameUpdate))
    {
        event->m_listFlags |= EventType::FrameUpdate;
        m_events[count++] = ref;
    }
}

void ZEventList::RemoveAddEvents()
{
    RemoveEvents();
    SortAddList();
    if (!m_addCount)
        return;

    // The merge writes back into m_events while consuming the previous list.
    unsigned int* old = static_cast<unsigned int*>(_alloca(m_count * sizeof(unsigned int)));
    memcpy(old, m_events, m_count * sizeof(unsigned int));
    unsigned int i = 0;
    unsigned int j = 0;
    unsigned int count = 0;
    if (m_count)
    {
        ZEventBase* add = static_cast<ZEventBase*>(ResolveReference(m_add[j]));
        ZEventBase* current = static_cast<ZEventBase*>(ResolveReference(old[i]));
        unsigned int newPriority = GetSortVal(add);
        unsigned int oldPriority = GetSortVal(current);
        unsigned int newOrder;
        EventOrder(add, newOrder);
        unsigned int oldOrder;
        EventOrder(current, oldOrder);
        while (j != m_addCount)
        {
            if (count == m_capacity)
                return;
            if (newPriority < oldPriority || (newPriority == oldPriority && newOrder < oldOrder))
            {
                unsigned int ref = m_add[j++];
                if (j < m_addCount)
                {
                    ZEventBase* next = static_cast<ZEventBase*>(ResolveReference(m_add[j]));
                    newPriority = GetSortVal(next);
                    EventOrder(next, newOrder);
                }
                AppendPending(ref, count);
            }
            else
            {
                m_events[count++] = old[i++];
                if (i == m_count)
                    oldPriority = ~0u;
                else
                {
                    ZEventBase* next = static_cast<ZEventBase*>(ResolveReference(old[i]));
                    oldPriority = GetSortVal(next);
                    EventOrder(next, oldOrder);
                }
            }
        }
        if (i != m_count)
        {
            unsigned int left = m_count - i;
            memcpy(m_events + count, old + i, left * sizeof(unsigned int));
            count += left;
        }
    }
    while (j != m_addCount)
    {
        unsigned int ref = m_add[j++];
        AppendPending(ref, count);
    }
    m_count = count;
    m_addCount = 0;
}

void ZEventList::RemoveEvents()
{
    unsigned int* input = m_events;
    unsigned int* output = m_events;
    for (unsigned int i = 0; i != m_count; ++i)
    {
        unsigned int ref = *input++;
        ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
        if (event)
        {
            if (!(event->m_active & EventType::FrameUpdate)
                    && (event->m_listFlags & EventType::FrameUpdate))
                event->m_listFlags &= ~EventType::FrameUpdate;
            else
                *output++ = ref;
        }
    }
    m_count = output - m_events;
}

void ZEventList::DumpFrameUpdate()
{
    // Only the lookup and name construction remain in the Windows diagnostic.
    for (unsigned int i = 0; i != m_count; )
    {
        ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(m_events[i++]));
        if (!event || !(event->m_active & EventType::FrameUpdate))
            continue;
        if (event->m_classCall)
            g_pSysInterface->m_engine->GeomRefToPtr(event->m_classCall);
        else
        {
            unsigned int ref = event->m_event.m_owner;
            ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (owner)
            {
                if (event->m_classCall)
                    g_pSysInterface->m_engine->GeomRefToPtr(event->m_classCall);
                (char*)owner->CalcTotalName(true);
            }
        }
    }
}
