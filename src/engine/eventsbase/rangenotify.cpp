#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\rangenotify.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zlist.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/reftab_run.h"

#pragma pack(push, 1)
class ZRangeNotify;
class ZRANGEHALFINGLIST;

// LINKREFTAB::Add returns the payload following the first reference word.
struct RANGEENTITY
{
    unsigned int first;
    unsigned int second;
    int frame;
    RANGEENTITY* prev;
    RANGEENTITY* next;
    ZRANGEHALFINGLIST* list;
};

struct SRangeNotifyRuntimeVals
{
    // SLUS 0x26c860. These defaults differ from Init's missing-payload fallback.
    SRangeNotifyRuntimeVals()
        : list1(0), list2(0), enterRange(0.0f), leaveRange(0.0f), enter(0), leave(0),
          speed(30.0f), maxFrames(0.0f), maxRange(0.0f) {}

    unsigned int list1;
    unsigned int list2;
    float enterRange;
    float leaveRange;
    unsigned short enter;
    unsigned short leave;
    float speed;
    float maxFrames;
    float maxRange;
};

class ZRANGEHALFINGLIST
{
public:
    ZRANGEHALFINGLIST(ZRangeNotify*, int, int);
    bool Save(ZSaveGame*);
    bool Load(ZLoadGame*);
    void CalcNrToChkEachFrame();
    void InsertEntity(RANGEENTITY*);
    void RemoveEntity(RANGEENTITY*);
    void FrmChk();

    int m_min;
    int m_width;
    int m_count;
    int m_checks;
    ZRangeNotify* m_owner;
    RANGEENTITY* m_first;
    RANGEENTITY* m_current;
};

class ZRangeNotify : public CBaseEvent<ZLIST>
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void End();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void TimeUpdate();
    void ShowListContents();
    void InitHalfingLists();
    RANGEENTITY* FindRefCombo(REFTAB*, unsigned int, unsigned int);
    void AddEntity(unsigned int, unsigned int);
    void AddedToList1(unsigned int);
    void AddedToList2(unsigned int);
    void Remove(unsigned int);
    int GetInsertTabNr(int);
    void InsertEntity(RANGEENTITY*, int, float);

    int m_frame;
    float m_enterRange;
    float m_leaveRange;
    unsigned short m_enter;
    unsigned short m_leave;
    unsigned int m_list1;
    unsigned int m_list2;
    float m_speed;
    int m_maxFrames;
    float m_maxRange;
    int m_numLists;
    unsigned short m_added1;
    unsigned short m_added2;
    unsigned short m_removed;
    bool m_started;
    bool m_inCommand;
    ZRANGEHALFINGLIST* m_inside;
    ZRANGEHALFINGLIST** m_lists;
    LINKREFTAB* m_entities;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_RangeNotify_ClassInfo(
    "ZLIST_RangeNotify", sizeof(ZRangeNotify), 0, "RangeNotify", "ZLIST",
    10, EventType::Init | EventType::End | EventType::TimeUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZRangeNotify>::AllocOne);

void ZRangeNotify::Init(ZLIST*, DBREAD& input)
{
    unsigned int list1 = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
    unsigned int list2;
    float enterRange, leaveRange;
    unsigned short leave, enter;
    float speed, maxFrames, maxRange;
    if (!(m_flags & EventFlag::AddedAtRunTime))
    {
        list2 = input;
        enterRange = input;
        leaveRange = input;
        enter = input;
        leave = input;
        speed = input;
        maxFrames = input;
        maxRange = input;
    }
    else
    {
        SRangeNotifyRuntimeVals* vals = (SRangeNotifyRuntimeVals*)m_event.m_data;
        if (vals)
        {
            list1 = vals->list1;
            list2 = vals->list2;
            enterRange = vals->enterRange;
            leaveRange = vals->leaveRange;
            enter = vals->enter;
            leave = vals->leave;
            speed = vals->speed;
            maxFrames = vals->maxFrames;
            maxRange = vals->maxRange;
        }
        else
        {
            list1 = 0;
            list2 = 0;
            enterRange = 300.0f;
            leaveRange = 300.0f;
            enter = 0xffff;
            leave = 0xffff;
            speed = 30.0f;
            maxFrames = 30.0f;
            maxRange = 30.0f;
        }
    }
    m_inCommand = false;
    m_started = false;
    m_added1 = REH2_REGISTER_MESSAGE("AddGeomToRangeNotify1", 81);
    m_added2 = REH2_REGISTER_MESSAGE("AddGeomToRangeNotify2", 82);
    m_removed = REH2_REGISTER_MESSAGE("RemoveGeomFromRangeNotify", 83);
    m_enterRange = enterRange;
    m_leaveRange = leaveRange;
    m_enter = enter;
    m_leave = leave;
    m_list1 = list1;
    m_list2 = list2;
    m_speed = speed;
    m_maxFrames = (int)maxFrames;
    m_maxRange = maxRange;
    m_entities = new LINKREFTAB(128, (sizeof(RANGEENTITY) - 1) / sizeof(REF));
    InitHalfingLists();
    m_frame = 0;

    ZLIST* first = (ZLIST*)g_pSysInterface->m_engine->GeomRefToPtr(m_list1);
    ZLIST* second = (ZLIST*)g_pSysInterface->m_engine->GeomRefToPtr(m_list2);
    if (!first || !second)
        return;
    first->AddNotifyGeom(m_list1, m_added1, m_removed);
    second->AddNotifyGeom(m_list1, m_added2, m_removed);
    if (!first->m_refs || !second->m_refs)
        return;
    RefRun outer;
    REH2_FOR_EACH_REF(first->m_refs, outer, a)
    {
        RefRun inner;
        if (second->m_refs)
        {
            REH2_FOR_EACH_REF(second->m_refs, inner, b)
                AddEntity(a, b);
        }
    }
    SetTimerInterval(1.0f / 30.0f);
}

void ZRangeNotify::InitHalfingLists()
{
    int min = 0;
    int width = 1;
    m_numLists = 10;
    m_lists = new ZRANGEHALFINGLIST*[m_numLists];
    for (int i = 0; i != m_numLists; ++i)
    {
        int step = width;
        if (step < 2)
            step = 2;
        m_lists[i] = new ZRANGEHALFINGLIST(this, min, step);
        min += step;
        width <<= 1;
    }
    m_inside = new ZRANGEHALFINGLIST(this, 0, 1);
}

void ZRangeNotify::End()
{
    delete m_entities;
    if (m_lists)
    {
        for (int i = 0; i != m_numLists; ++i)
            delete m_lists[i];
        delete[] m_lists;
    }
    if (m_inside)
        delete m_inside;
}

int ZRangeNotify::Command(unsigned short command, void* data)
{
    m_inCommand = true;
    if (command == m_added1)
        AddedToList1((unsigned int)data);
    else if (command == m_added2)
        AddedToList2((unsigned int)data);
    else if (command == m_removed)
        Remove((unsigned int)data);
    m_inCommand = false;
    return 0;
}

bool ZRangeNotify::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_enterRange;
    *game << m_leaveRange;
    *game << m_enter;
    *game << m_leave;
    *game << m_list1;
    *game << m_list2;
    *game << m_speed;
    *game << m_maxFrames;
    *game << m_maxRange;
    *game << m_added1;
    *game << m_added2;
    *game << m_removed;
    *game << m_started;
    *game << m_inCommand;
    *game << m_frame;
    for (int i = 0; i != m_numLists; ++i)
        m_lists[i]->Save(game);
    m_inside->Save(game);
    return true;
}

bool ZRangeNotify::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    m_entities = new LINKREFTAB(128, (sizeof(RANGEENTITY) - 1) / sizeof(REF));
    InitHalfingLists();
    *game >> m_enterRange;
    *game >> m_leaveRange;
    *game >> m_enter;
    *game >> m_leave;
    *game >> m_list1;
    *game >> m_list2;
    *game >> m_speed;
    *game >> m_maxFrames;
    *game >> m_maxRange;
    *game >> m_added1;
    *game >> m_added2;
    *game >> m_removed;
    *game >> m_started;
    *game >> m_inCommand;
    *game >> m_frame;
    for (int i = 0; i != m_numLists; ++i)
        m_lists[i]->Load(game);
    m_inside->Load(game);
    return true;
}

RANGEENTITY* ZRangeNotify::FindRefCombo(REFTAB* tab, unsigned int first, unsigned int second)
{
    RefRun iter;
    if (tab)
    {
        REH2_FOR_EACH_REF_PTR(tab, iter, ptr)
        {
            RANGEENTITY* entry = (RANGEENTITY*)ptr;
            if (entry->first == first)
            {
                if (entry->second == second)
                    return entry;
            }
            else if (entry->first == second && entry->second == first)
                return entry;
        }
    }
    return 0;
}

// Read both references before resolving the first one.
static inline void ResolveRangePair(const RANGEENTITY* entry, ZGEOM*& a, ZGEOM*& b)
{
    unsigned int first = entry->first;
    unsigned int second = entry->second;
    a = g_pSysInterface->m_engine->GeomRefToPtr(first);
    b = g_pSysInterface->m_engine->GeomRefToPtr(second);
}

// The second dispatch reads the command again after the first callback.
static inline void NotifyRangePair(ZGEOM* a, ZGEOM* b, const unsigned short& command)
{
    a->CallEvents(EventType::Command, b, command, 0);
    b->CallEvents(EventType::Command, a, command, 0);
}

static inline void RangeDelta(ZGEOM* a, ZGEOM* b, float* pos1, float* pos2, float* delta)
{
    a->GetRootPoint(pos1);
    b->GetRootPoint(pos2);
    vsub(delta, pos2, pos1);
}

static inline int RangeFrames(float distance, float speed)
{
    return (int)(distance / speed);
}

// Load reads the three stream locals after the virtual Add call.
static inline RANGEENTITY* AddRangeEntity(LINKREFTAB* entities, const unsigned int& first,
                                          const unsigned int& second, const int& frame)
{
    RANGEENTITY* entry = (RANGEENTITY*)(entities->Add(0) - 1);
    entry->first = first;
    entry->second = second;
    entry->frame = frame;
    return entry;
}

void ZRangeNotify::AddEntity(unsigned int first, unsigned int second)
{
    ZGEOM* a = g_pSysInterface->m_engine->GeomRefToPtr(first);
    ZGEOM* b = g_pSysInterface->m_engine->GeomRefToPtr(second);
    if (!a || !b || b == a || FindRefCombo(m_entities, first, second))
        return;
    float pos1[3] = {0, 0, 0};
    float pos2[3] = {0, 0, 0};
    float delta[3];
    RangeDelta(a, b, pos1, pos2, delta);
    float distance = vlen(delta);
    if (m_maxRange != 0 && distance > m_maxRange)
        return;
    int frames = RangeFrames(distance, m_speed);
    if (m_maxFrames && frames > m_maxFrames)
        return;
    RANGEENTITY* entry = AddRangeEntity(m_entities, first, second, -1);
    InsertEntity(entry, frames, distance);
}

void ZRangeNotify::AddedToList1(unsigned int first)
{
    ZLIST* list = (ZLIST*)g_pSysInterface->m_engine->GeomRefToPtr(m_list2);
    RefRun iter;
    if (list && list->m_refs)
    {
        REH2_FOR_EACH_REF(list->m_refs, iter, ref)
            AddEntity(first, ref);
    }
}

void ZRangeNotify::AddedToList2(unsigned int second)
{
    ZLIST* list = (ZLIST*)g_pSysInterface->m_engine->GeomRefToPtr(m_list1);
    RefRun iter;
    if (list && list->m_refs)
    {
        REH2_FOR_EACH_REF(list->m_refs, iter, ref)
            AddEntity(ref, second);
    }
}

void ZRangeNotify::Remove(unsigned int ref)
{
    RefRun iter;
    if (m_entities)
    {
        REH2_FOR_EACH_REF_PTR(m_entities, iter, ptr)
        {
            RANGEENTITY* entry = (RANGEENTITY*)ptr;
            if (entry->first == ref || entry->second == ref)
            {
                if (m_inCommand)
                {
                    entry->first = 0;
                    entry->second = 0;
                }
                else
                {
                    entry->list->RemoveEntity(entry);
                    m_entities->RunDelRef(&iter);
                }
            }
        }
    }
}

int ZRangeNotify::GetInsertTabNr(int frames)
{
    for (int i = 0; i != m_numLists; ++i)
        if (frames < m_lists[i]->m_min + m_lists[i]->m_width)
            return i;
    return m_numLists - 1;
}

void ZRangeNotify::InsertEntity(RANGEENTITY* entry, int frames, float distance)
{
    if (distance < m_enterRange)
    {
        m_inside->InsertEntity(entry);
        if (m_started)
        {
            ZGEOM* a;
            ZGEOM* b;
            ResolveRangePair(entry, a, b);
            NotifyRangePair(a, b, m_enter);
        }
    }
    else
        m_lists[GetInsertTabNr(frames)]->InsertEntity(entry);
}

// SLUS and earlier Windows retain this diagnostic walk. The earlier
// call passes both MYSTR objects through varargs by value.
inline void ZRangeNotify::ShowListContents()
{
    for (int i = 0; i != m_numLists; ++i)
    {
        ZRANGEHALFINGLIST* list = m_lists[i];
        if (!list->m_count)
            continue;
        RANGEENTITY* entry = list->m_first;
        while (entry)
        {
            ZGEOM* a;
            ZGEOM* b;
            ResolveRangePair(entry, a, b);
            MYSTR first = a->CalcTotalName(true);
            MYSTR second = b->CalcTotalName(true);
            float pos1[3] = {0, 0, 0};
            float pos2[3] = {0, 0, 0};
            float delta[3];
            RangeDelta(a, b, pos1, pos2, delta);
            float distance = vlen(delta);
            g_pSysCom->SetFileAndLine(REH2_SOURCE_FILE, 358)->UPrintF(
                "rangenotify %d pair: %s <-> %s    dist: %f", i, first, second, distance);
            entry = entry->next;
        }
    }
}

static inline RANGEENTITY* RemoveAndNext(ZRANGEHALFINGLIST* list, RANGEENTITY* entry)
{
    RANGEENTITY* next = entry->next;
    list->RemoveEntity(entry);
    return next;
}

void ZRangeNotify::TimeUpdate()
{
    if (!m_started)
    {
        RANGEENTITY* entry = m_inside->m_first;
        while (entry)
        {
            ZGEOM* a;
            ZGEOM* b;
            ResolveRangePair(entry, a, b);
            if (a && b)
            {
                NotifyRangePair(a, b, m_enter);
                entry = entry->next;
            }
            else
            {
                entry = RemoveAndNext(m_inside, entry);
            }
        }
    }
    m_started = true;
    if (!m_entities->Count())
        return;
    ZGEOM* list1 = g_pSysInterface->m_engine->GeomRefToPtr(m_list1);
    ZGEOM* list2 = g_pSysInterface->m_engine->GeomRefToPtr(m_list2);
    if (!list1 || !list2)
        return;

    ++m_frame;
    for (int i = 0; i != m_numLists; ++i)
        if (m_lists[i]->m_count)
            m_lists[i]->FrmChk();

    RANGEENTITY* entry = m_inside->m_first;
    while (entry)
    {
        ZGEOM* a;
        ZGEOM* b;
        ResolveRangePair(entry, a, b);
        if (!a || !b)
        {
            entry = RemoveAndNext(m_inside, entry);
            continue;
        }
        if (entry->frame == m_frame)
        {
            entry = entry->next;
            continue;
        }
        entry->frame = m_frame;
        float pos1[3] = {0, 0, 0};
        float pos2[3] = {0, 0, 0};
        float delta[3];
        RangeDelta(a, b, pos1, pos2, delta);
        float distance = vlen(delta);
        if (a->m_pBaseGeom->Active() && b->m_pBaseGeom->Active() && m_leaveRange <= distance)
        {
            NotifyRangePair(a, b, m_leave);
            int frames = RangeFrames(distance, m_speed);
            RANGEENTITY* next = RemoveAndNext(m_inside, entry);
            InsertEntity(entry, frames, distance);
            entry = next;
        }
        else
            entry = entry->next;
    }
}

ZRANGEHALFINGLIST::ZRANGEHALFINGLIST(ZRangeNotify* owner, int min, int width)
{
    m_owner = owner;
    m_min = min;
    m_width = width;
    m_count = 0;
    m_first = 0;
    m_current = 0;
    m_checks = 0;
}

bool ZRANGEHALFINGLIST::Save(ZSaveGame* game)
{
    *game << m_min;
    *game << m_width;
    *game << m_count;
    *game << m_checks;
    for (RANGEENTITY* entry = m_first; entry; entry = entry->next)
    {
        *game << entry->first;
        *game << entry->second;
        *game << entry->frame;
    }
    *game << (unsigned int)-1;
    return true;
}

bool ZRANGEHALFINGLIST::Load(ZLoadGame* game)
{
    *game >> m_min;
    *game >> m_width;
    *game >> m_count;
    *game >> m_checks;
    unsigned int first, second;
    int frame;
    *game >> first;
    RANGEENTITY* previous = 0;
    m_first = 0;
    while (first != (unsigned int)-1)
    {
        *game >> second;
        *game >> frame;
        RANGEENTITY* entry = AddRangeEntity(m_owner->m_entities, first, second, frame);
        entry->list = this;
        entry->prev = previous;
        if (previous)
            previous->next = entry;
        previous = entry;
        entry->next = 0;
        *game >> first;
        if (!m_first)
            m_first = entry;
    }
    return true;
}

void ZRANGEHALFINGLIST::CalcNrToChkEachFrame()
{
    if (!m_min)
        m_checks = m_count;
    else
    {
        m_checks = (m_count + m_min - 1) / m_min;
        if (m_checks < 0)
            m_checks = 0;
    }
}

void ZRANGEHALFINGLIST::InsertEntity(RANGEENTITY* entry)
{
    if (!m_count)
        m_current = entry;
    entry->list = this;
    entry->prev = 0;
    entry->next = m_first;
    if (m_first)
        m_first->prev = entry;
    m_first = entry;
    ++m_count;
    CalcNrToChkEachFrame();
}

void ZRANGEHALFINGLIST::RemoveEntity(RANGEENTITY* entry)
{
    if (!entry->prev)
        m_first = entry->next;
    else
        entry->prev->next = entry->next;
    if (entry->next)
        entry->next->prev = entry->prev;
    if (m_current == entry)
    {
        m_current = entry->next;
        if (!m_current)
            m_current = m_first;
    }
    --m_count;
    CalcNrToChkEachFrame();
}

void ZRANGEHALFINGLIST::FrmChk()
{
    float speed = m_owner->m_speed;
    int frame = m_owner->m_frame;
    RANGEENTITY* entry = m_current;
    int checks = m_checks;
    for (int i = 0; i != checks; ++i)
    {
        if (!entry)
        {
            entry = m_first;
            if (!entry)
                break;
        }
        if (entry->frame == frame)
        {
            entry = entry->next;
            continue;
        }
        entry->frame = frame;
        ZGEOM* a;
        ZGEOM* b;
        ResolveRangePair(entry, a, b);
        if (!a || !b)
        {
            entry = RemoveAndNext(this, entry);
            continue;
        }
        float pos1[3] = {0, 0, 0};
        float pos2[3] = {0, 0, 0};
        float delta[3];
        RangeDelta(a, b, pos1, pos2, delta);
        float distance = vlen(delta);
        int frames = RangeFrames(distance, speed);
        if (frames >= m_min && m_min + m_width > frames && !(distance < m_owner->m_enterRange))
            entry = entry->next;
        else
        {
            RANGEENTITY* next = RemoveAndNext(this, entry);
            m_owner->InsertEntity(entry, frames, distance);
            entry = next;
        }
    }
    if (!entry)
        entry = m_first;
    m_current = entry;
}
