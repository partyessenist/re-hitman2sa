#define REH2_INLINE_TIME_CONVERSION
#include "allocmany.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/zgeom_init.h"

__declspec(dllexport) ZGEOMCLASSINFO ZAllocMany_ClassInfo("ZAllocMany", sizeof(ZAllocMany), "ZGROUP", ZAllocMany::TypeID,
    0, 0, ZGEOMAllocator<ZAllocMany>::AllocOne);

ZAllocMany::ZAllocMany(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base)
{
    m_count = 0;
    m_available = 0;
    m_clones = 0;
    m_free = 0;
    m_owner = 0;
    m_clone = false;
}

void ZAllocMany::Activate(bool active)
{
    ZGROUP::Activate(active);
}

ZAllocMany::~ZAllocMany()
{
    if (m_clones)
        delete[] m_clones;
    if (m_free)
        delete[] m_free;
}

void ZAllocMany::CopyDataBlock(DBLK* block)
{
    ZGROUP::CopyDataBlock(block);
    block->Get(&m_count, 1);
    block->Get(&m_command, 1);
    unsigned int clone;
    block->Get(&clone, 1);
    m_clone = clone != 0;
    block->Get(&m_group, 1);
    block->NextBlock();
}

void ZAllocMany::CopyData(const ZGEOM* source)
{
    ZGROUP::CopyData(source);
    if (source->IsDerivedFrom(ZAllocMany::TypeID))
        m_count = static_cast<const ZAllocMany*>(source)->m_count;
}

void ZAllocMany::ClassInit()
{
    if (!m_count)
        return;
    if (!m_clone)
    {
        m_clones = new ZAllocMany*[m_count];
        m_free = new unsigned int[m_count];
        m_available = m_count;
        ZGROUP* group = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_group));
        if (group)
        {
            int index = 0;
            for (ZBaseGeom* child = group->m_first; child; child = child->Next)
            {
                ZAllocMany* clone = static_cast<ZAllocMany*>(child->m_pExtraGeom);
                m_clones[index] = clone;
                clone->m_owner = this;
                m_free[index++] = g_pSysInterface->m_engine->GeomPtrToRef(clone);
            }
        }
    }
    else
        MakeInactive();
}

void ZAllocMany::ClassInit2()
{
    ZGROUP::ClassInit2();
    if (m_clone)
        return;
    const int initialCount = m_count;
    int i = 0;
    if (initialCount <= 0)
        return;

    // The loop tests the current count again after the initialization callbacks.
    do
    {
        ZAllocMany* clone = m_clones[i];
        if (clone->m_pBaseGeom->Control() & BaseGeomControl::EventsInitialized)
            continue;

        REFTAB32 refs;
        ZBaseGeom* node = clone->m_pBaseGeom;
        while (node)
        {
            refs.Add(g_pSysInterface->m_engine->GeomPtrToRef(node));
            clone->RecurGetNext((const ZBaseGeom**)&node);
        }

        g_pSysInterface->m_engine->GeomPtrToRef(clone);
        RefRun run;
        REH2_FOR_EACH_REF(&refs, run, ref)
        {
            node = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
            if (!node || node->Control() & BaseGeomControl::EventsInitialized)
                continue;
            node->ClassInit();
            if (!g_pSysInterface->m_engine->GeomRefToBasePtr(ref))
                continue;
            node->CallEvents(EventType::Init, 0, 0, 0);
            if (!g_pSysInterface->m_engine->GeomRefToBasePtr(ref))
                continue;
            node->CallEvents(EventType::Init2, 0, 0, 0);
            if (!g_pSysInterface->m_engine->GeomRefToBasePtr(ref))
                continue;
            node->SetControl(BaseGeomControl::EventsInitialized, 0);
            node->ClassInit2();
            node->MakeInactive();
        }
    } while (++i < m_count);
}

bool ZAllocMany::Save(ZSaveGame* game)
{
    if (!ZGROUP::Save(game))
        return false;
    *game << m_clone;
    *game << m_command;
    if (m_clone)
        *game << m_owner;
    else
    {
        *game << m_count;
        *game << m_available;
        game->Add(m_clones, sizeof(*m_clones) * m_count);
        game->Add(m_free, sizeof(*m_free) * m_available);
    }
    return true;
}

bool ZAllocMany::Load(ZLoadGame* game)
{
    if (!ZGROUP::Load(game))
        return false;
    *game >> m_clone;
    *game >> m_command;
    if (m_clone)
    {
        *game >> reinterpret_cast<ZGEOM*&>(m_owner);
        m_count = 0;
        m_available = 0;
        m_clones = 0;
        m_free = 0;
    }
    else
    {
        *game >> m_count;
        *game >> m_available;
        m_clones = new ZAllocMany*[m_count];
        m_free = new unsigned int[m_count];
        game->Get(m_clones, sizeof(*m_clones) * m_count);
        game->Get(m_free, sizeof(*m_free) * m_available);
        m_owner = 0;
    }
    return true;
}

ZAllocMany* ZAllocMany::AllocOne(ZGROUP*, float*, float*)
{
    VerifyClones();
    if (m_available > 0)
    {
        ZAllocMany* clone = static_cast<ZAllocMany*>(g_pSysInterface->m_engine->GeomRefToPtr(
            m_free[m_available - 1]));
        --m_available;
        return clone;
    }
    return 0;
}

void ZAllocMany::FreeOne(ZAllocMany* clone)
{
    REF ref = g_pSysInterface->m_engine->GeomPtrToRef(clone);
    clone->MakeInactive();
    for (int i = 0; i < m_available; ++i)
        if (m_free[i] == ref)
            return;
    m_free[m_available] = g_pSysInterface->m_engine->GeomPtrToRef(clone);
    ++m_available;
}

// SLUS 0x2fa540. VerifyClones itself is empty even in SLUS.
inline void ZAllocMany::VerifyClonesChildren(ZGROUP* root, ZGROUP* source)
{
    for (ZBaseGeom* child = source->m_first; child; child = child->Next)
    {
        ZGEOM* match = root->FindGeom(child->Name(), 0);
        if (!match)
            child->Name();
        else if (child->IsDerivedFrom(ZGROUP::TypeID))
            VerifyClonesChildren(static_cast<ZGROUP*>(match), static_cast<ZGROUP*>(child->m_pExtraGeom));
    }
}

void ZAllocMany::VerifyClones()
{
}

ZGEOM* ZAllocMany::Duplicate(ZGROUP* parent, DBLK*, char*, char*, bool)
{
    ZAllocMany* clone = AllocOne(parent, 0, 0);
    if (clone)
    {
        clone->MakeActive();
        clone->SendCommandRecursive(m_command, 0, 0);
        parent->AttachGeom(clone, false, true);
    }
    return clone;
}

ZGEOM* ZAllocMany::DuplicateInit(ZGROUP* parent, const float* matrix, const float* position,
    DBLK*, char*, char*, bool)
{
    ZAllocMany* clone = AllocOne(parent, 0, 0);
    if (clone)
    {
        parent->AttachGeom(clone, false, true);
        clone->SetMatPos(matrix, position);
        clone->MakeActive();
        clone->SendCommandRecursive(m_command, 0, 0);
    }
    return clone;
}

void ZAllocMany::Free()
{
    if (!m_clone)
        ModuleDebugBreak();
    m_owner->FreeOne(this);
}

inline void ZAllocMany::CheckDelete()
{
}

void ZAllocMany::operator delete(void* data)
{
    static_cast<ZAllocMany*>(data)->CheckDelete();
    ZGROUP::operator delete(data);
}

inline void ZAllocMany::operator delete[](void* data)
{
    static_cast<ZAllocMany*>(data)->CheckDelete();
    ZGROUP::operator delete(data);
}

void ZAllocMany::operator delete(void* data, void* extra)
{
    // SLUS 0x2fa83c selects the placement argument for this check.
    static_cast<ZAllocMany*>(extra)->CheckDelete();
    ZGROUP::operator delete(data, extra);
}

#pragma pack(push, 1)
class CTimeOutDelete : public CBaseEvent<ZGEOM>
{
public:
    void ReadInput(DBREAD& input);
    virtual void Init(ZGEOM*, DBREAD& input);
    void StartCountdown();
    virtual void FrameUpdate();
    virtual int Command(unsigned short command, void* data);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);

private:
    float m_delay;
    unsigned short m_command;
    unsigned int m_action;
    TIMETYPE m_deadline;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_TimeOutDelete_ClassInfo("ZGEOM_TimeOutDelete", sizeof(CTimeOutDelete),
    0, "TimeOutDelete", "ZGEOM", 0x64, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CTimeOutDelete>::AllocOne);

void CTimeOutDelete::ReadInput(DBREAD& input)
{
    m_delay = input;
    m_command = input;
    m_action = input;
}

void CTimeOutDelete::Init(ZGEOM*, DBREAD& input)
{
    ReadInput(input);
    if ((int)input && m_geom->m_pBaseGeom->Active())
        StartCountdown();
}

void CTimeOutDelete::StartCountdown()
{
    m_deadline = g_pSysInterface->m_frameTime + m_delay;
    Activate(EventType::FrameUpdate);
}

void CTimeOutDelete::FrameUpdate()
{
    if (m_deadline.secs > g_pSysInterface->m_frameTime.secs)
        return;
    switch (m_action)
    {
    case 0:
        Deactivate(EventType::FrameUpdate, false);
        m_geom->MakeInactive();
        if (m_geom->IsDerivedFrom(ZAllocMany::TypeID))
            static_cast<ZAllocMany*>(m_geom)->Free();
        break;
    case 1:
        delete m_geom;
        break;
    }
}

int CTimeOutDelete::Command(unsigned short command, void*)
{
    if (command == m_command)
        StartCountdown();
    return 0;
}

bool CTimeOutDelete::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_deadline;
    return true;
}

bool CTimeOutDelete::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    ReadInput(*GetInput());
    *game >> m_deadline;
    return true;
}
