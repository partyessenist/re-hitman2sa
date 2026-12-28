#include "zlist.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/dblk.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/geomcenter.h"

struct NotifyGeom
{
    REF ref;
    unsigned short onAdd, onRemove;
};

__declspec(dllexport) ZGEOMCLASSINFO ZLIST_ClassInfo("ZLIST", sizeof(ZLIST), "ZGEOM", ZLIST::TypeID, 0, 0,
    ZGEOMAllocator<ZLIST>::AllocOne);

ZLIST::ZLIST(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGEOM(info, name, base), m_refs(0), m_notify(0)
{
}

ZLIST::~ZLIST()
{
    if (m_refs)
        delete m_refs;
    if (m_notify)
    {
        RefRun run;
        REH2_FOR_EACH_REF(m_notify, run, ref)
            NotifyList(ref, false);
        delete m_notify;
    }
}

void ZLIST::ClassInit()
{
    ZGEOM::ClassInit();
}

bool ZLIST::Save(ZSaveGame* save)
{
    if (!ZGEOM::Save(save))
        return false;
    if (m_refs)
    {
        save->Add(1);
        unsigned int pool = m_refs->PoolSize();
        unsigned int size = m_refs->Size();
        save->Add(&pool, sizeof(pool));
        save->Add(&size, sizeof(size));
        save->AddRefTabRaw(m_refs);
    }
    else
        save->Add(0);
    if (m_notify)
    {
        save->Add(1);
        save->AddRefTabRaw(m_notify);
    }
    else
        save->Add(0);
    return true;
}

bool ZLIST::Load(ZLoadGame* load)
{
    if (!ZGEOM::Load(load))
        return false;
    if (m_refs)
    {
        delete m_refs;
        m_refs = 0;
    }
    if (m_notify)
    {
        delete m_notify;
        m_notify = 0;
    }
    unsigned int present;
    load->Get(&present);
    if (present)
    {
        unsigned int pool, size;
        load->Get(&pool, sizeof(pool));
        load->Get(&size, sizeof(size));
        m_refs = new REFTAB(pool, size - 1);
        load->GetRefTabRaw(m_refs);
    }
    load->Get(&present);
    if (present)
    {
        m_notify = new REFTAB(2, sizeof(NotifyGeom) / sizeof(REF) - 1);
        load->GetRefTabRaw(m_notify);
    }
    return true;
}

void ZLIST::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    REFTAB32 refs;
    block->Get(&refs);
    if (!m_refs)
        m_refs = new REFTAB(32);
    RefRun run;
    REH2_FOR_EACH_REF(&refs, run, ref)
    {
        if (g_pSysInterface->m_engine->GeomRefToPtr(ref))
            m_refs->Add(ref);
    }
    block->NextBlock();
}

void ZLIST::SendCommandRecursive(unsigned short command, void* data, ZGEOM* sender)
{
    ZGEOM::SendCommandRecursive(command, data, sender);
    if (m_refs)
    {
        RefRun run;
        REH2_FOR_EACH_REF(m_refs, run, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (geom)
                geom->SendCommandRecursive(command, data, sender);
        }
    }
}

void ZLIST::AddGeom(unsigned int ref)
{
    if (!m_refs)
        m_refs = new REFTAB(32);
    if (!m_refs->Exists(ref))
        m_refs->Add(ref);
    NotifyList(ref, true);
}

void ZLIST::AddGeom(ZGEOM* geom)
{
    AddGeom(g_pSysInterface->m_engine->GeomPtrToRef(geom));
}

void ZLIST::RemoveGeom(unsigned int ref)
{
    if (m_refs)
    {
        NotifyList(ref, false);
        m_refs->Remove(ref);
    }
}

void ZLIST::RemoveGeom(ZGEOM* geom)
{
    RemoveGeom(g_pSysInterface->m_engine->GeomPtrToRef(geom));
}

void ZLIST::AddNotifyGeom(unsigned int ref, unsigned short onAdd, unsigned short onRemove)
{
    if (!m_notify)
        m_notify = new REFTAB(2, sizeof(NotifyGeom) / sizeof(REF) - 1);
    NotifyGeom* entry = reinterpret_cast<NotifyGeom*>(m_notify->Add(ref) - 1);
    entry->onAdd = onAdd;
    entry->onRemove = onRemove;
}

void ZLIST::RemoveNotifyGeom(unsigned int ref)
{
    if (m_notify && m_notify->RemoveIfExists(ref) && !m_notify->Count())
    {
        delete m_notify;
        m_notify = 0;
    }
}

void ZLIST::NotifyList(unsigned int ref, bool added)
{
    if (m_notify)
    {
        RefRun run;
        m_notify->RunInitNxtRef(&run);
        while (NotifyGeom* entry = reinterpret_cast<NotifyGeom*>(m_notify->RunNxtRefPtr(&run)))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(entry->ref);
            if (geom)
            {
                if (added)
                    geom->SendCommand(entry->onAdd, reinterpret_cast<void*>(ref), 0);
                else
                    geom->SendCommand(entry->onRemove, reinterpret_cast<void*>(ref), 0);
            }
        }
    }
}

void ZLIST::CalcCenSize()
{
    SetEmptyBounds(this);
}

bool ZLIST::CheckPointInside(const float* point, float margin) const
{
    if (m_refs)
    {
        RefRun run;
        REH2_FOR_EACH_REF(m_refs, run, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (geom && geom->CheckPointInside(point, margin))
                return true;
        }
    }
    return false;
}

bool ZLIST::AddMeshNrs(MeshNrs*)
{
    return false;
}

void ZLIST::GetMembers(REFTAB* members, long mask)
{
    ZGEOM::GetMembers(members, mask);
    if (m_refs)
    {
        RefRun run;
        REH2_FOR_EACH_REF(m_refs, run, ref)
        {
            if (!members->Exists(ref))
            {
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                if (geom)
                    geom->GetMembers(members, mask);
            }
        }
    }
}

unsigned int ZLIST::Script_GetRefNr(int index)
{
    return m_refs->GetRefNr(index);
}

unsigned int ZLIST::Script_GetCount()
{
    return m_refs->Count();
}

bool ZLIST::DisableParentBoundAdjust()
{
    return true;
}
