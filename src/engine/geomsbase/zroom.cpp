#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zgate.h"
#include "engine/system/module_debug.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/enginedata/geomlist_inline.h"
#include "zgroup_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"

__declspec(dllexport) ZGEOMCLASSINFO ZROOM_ClassInfo("ZROOM", sizeof(ZROOM), "ZTreeGroup", ZROOM::TypeID, 0, 0,
    ZGEOMAllocator<ZROOM>::AllocOne);

ZROOM::ZROOM(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZTreeGroup(info, name, base)
{
    m_attachedDrawRef = 0;
    m_drawRoom = 0;
    m_soundGraphId = -1;
    m_roomRef = 0;
    m_gates = 0;
    m_dynamic = 0;
    m_roomControl = 0;
    m_environment = 0;
    m_unknown_008f = 0;
    m_groupControl &= ~ZGROUP::LightPropagation;
    m_staticCustomDrawList = 0;
    m_staticPrimDrawList = 0;
    m_dynamicDrawList = 0;
    m_fogColor = 0;
}

ZROOM::~ZROOM()
{
    if (m_gates)
    {
        delete m_gates;
        m_gates = 0;
    }
    DeleteGroupChildren(this);
    FreeGeomsLists();
}

void ZROOM::SetFogColor(unsigned int color)
{
    m_fogColor = (color & 0xff00ff00) | ((color & 0xff) << 16) | ((color >> 16) & 0xff);
}

void ZROOM::SetAttachedDrawBaseGeom(ZBaseGeom* geom)
{
    m_attachedDrawRef = g_pSysInterface->m_engine->GeomPtrToRef(geom);
}

bool ZROOM::NotInRoomTree()
{
    return (RoomControl() & ExcludedFromRoomTree) ? true : false;
}

// VC6 inlines the first two NextPair calls and emits the dynamic pass out of line.
#define COLLECT_ROOM_GEOMS(table, list) \
    do { \
        SGeomPairRecursion pair; \
        for (pair.InitPair(list); pair.pCur; pair.NextPair()) { \
            ZBaseGeom* first = pair.ReadGeom(); \
            ZBaseGeom* last = pair.ReadGeom(); \
            while (first <= last) \
                (table).Add(reinterpret_cast<unsigned int>(first++)); \
        } \
    } while (0)

void ZROOM::FreeGeomsLists()
{
    FreeDynamicGeomList();
    REFTAB32 geoms;
    COLLECT_ROOM_GEOMS(geoms, m_staticPrimDrawList);
    COLLECT_ROOM_GEOMS(geoms, m_staticCustomDrawList);
    COLLECT_ROOM_GEOMS(geoms, m_dynamicDrawList);
    RefRun it;
    REH2_FOR_EACH_REF(&geoms, it, ref)
        reinterpret_cast<ZBaseGeom*>(ref)->DetachFromRoomsDrawLists(this);
}

#undef COLLECT_ROOM_GEOMS

void ZROOM::SetEnvironment(ZBaseGeom* pEnvironment)
{
    m_environment = pEnvironment;
}

ZBaseGeom* ZROOM::GetEnvironment()
{
    return m_environment;
}

ZBaseGeom** ZROOM::GetDynamicDrawGeomsLists(ZBaseGeom** out, ZBaseGeom** end) const
{
    SGeomPairRecursion pair;
    for (pair.InitPair(m_dynamicDrawList); pair.pCur; pair.NextPair())
    {
        ZBaseGeom *first, *last;
        pair.ReadRange(first, last);
        for (; first <= last; ++first)
        {
            if (end <= out)
                return out;
            if (!(first->Control() & BaseGeomControl::TraversalMarker))
                *out++ = first;
        }
    }
    return out;
}

ZBaseGeom** ZROOM::GetDynamicDrawGeomsListsNoRoomAssignGeoms(ZBaseGeom** out, ZBaseGeom** end) const
{
    SGeomPairRecursion pair;
    for (pair.InitPair(m_dynamicDrawList); pair.pCur; pair.NextPair())
    {
        ZBaseGeom *first, *last;
        pair.ReadRange(first, last);
        for (; first <= last; ++first)
        {
            if (end <= out)
                return out;
            ZBaseGeom* check = first;
            if (check->Control() & BaseGeomControl::HasDynamicParent)
                check = check->GetDynamicParent();
            if (!(check->Control() & (BaseGeomControl::TraversalMarker | BaseGeomControl::AutoRoomAssign)))
                *out++ = first;
        }
    }
    return out;
}

ZBaseGeom** ZROOM::GetDynamicLightsInRoom(ZBaseGeom** out, ZBaseGeom** end)
{
    if (m_dynamic)
    {
        RefRun it;
        REH2_FOR_EACH_REF(m_dynamic, it, ref)
        {
            if (end <= out)
                return out;
            ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(ref);
            unsigned int type = geom->GetType();
            if (type & GeomType::Light)
            {
                if (out < end)
                    *out++ = geom;
            }
            else if (type & GeomType::Group)
            {
                ZGROUP* group = static_cast<ZGROUP*>(geom->GetGeom());
                if (group->GroupControl() & ZGROUP::ContainsLight)
                {
                    const ZBaseGeom* p = group->m_pBaseGeom;
                    while (p)
                    {
                        if ((p->GetType() & GeomType::Light) && out < end)
                            *out++ = const_cast<ZBaseGeom*>(p);
                        group->RecurGetNext(&p);
                    }
                }
            }
        }
    }
    return out;
}

bool ZROOM::AddDynamicGeomToRoom(ZBaseGeom* geom)
{
    if (!m_dynamic)
        m_dynamic = new REFTAB32;
    if (!m_dynamic->Exists(reinterpret_cast<unsigned int>(geom)))
        m_dynamic->Add(reinterpret_cast<unsigned int>(geom));
    return true;
}

void ZROOM::RemoveDynamicGeomFromRoom(ZBaseGeom* geom)
{
    if (m_dynamic && m_dynamic->Exists(reinterpret_cast<unsigned int>(geom)))
        m_dynamic->Remove(reinterpret_cast<unsigned int>(geom));
}

void ZROOM::FreeDynamicGeomList()
{
    if (m_dynamic)
    {
        while (m_dynamic->Count())
        {
            if (m_dynamic)
            {
                RefRun it;
                m_dynamic->RunInitNxtRef(&it);
                ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(m_dynamic->RunNxtRef(&it));
                if (it._RunPtr)
                {
                    RemoveDynamicGeomFromRoom(geom);
                    geom->RemoveFromRoomList(this);
                }
            }
        }
        delete m_dynamic;
        m_dynamic = 0;
    }
}

bool ZROOM::Save(ZSaveGame* save)
{
    if (!ZGROUP::Save(save))
        return false;
    *save << m_soundGraphId;
    *save << m_roomRef;
    *save << m_attachedDrawRef;
    if (m_gates)
    {
        *save << static_cast<unsigned int>(m_gates->Count());
        save->AddRefTabRaw(m_gates);
    }
    else
        *save << 0u;
    *save << m_roomControl;
    return true;
}

bool ZROOM::Load(ZLoadGame* load)
{
    if (!ZGROUP::Load(load))
        return false;
    *load >> m_soundGraphId;
    *load >> m_roomRef;
    *load >> m_attachedDrawRef;
    unsigned int count;
    *load >> count;
    if (count)
    {
        m_gates = new REFTAB(32);
        load->GetRefTabRaw(m_gates);
    }
    *load >> m_roomControl;
    return true;
}

void ZROOM::CopyDataBlock(DBLK* block)
{
    ZTreeGroup::CopyDataBlock(block);
    if (block->GetType() == DataTag::Float)
    {
        float low[3], high[3];
        block->Get(low, 3);
        block->Get(high, 3);
    }
    if (block->GetType() != DataTag::End)
    {
        block->Get(&m_roomRef, 1);
        if (block->GetType() != DataTag::End)
            block->Get(&m_soundGraphId, 1);
    }
    if (block->GetType() == DataTag::Long)
    {
        unsigned int bNotInRoomTree = 0;
        block->Get(&bNotInRoomTree, 1);
        if (bNotInRoomTree)
            SetRoomControl(ExcludedFromRoomTree, 0);
    }
    m_groupControl &= ~ZGROUP::LightPropagation;
    block->NextBlock();
}

void ZROOM::CopyData(const ZGEOM* source)
{
    if (source->IsDerivedFrom(ZROOM::TypeID))
    {
        const ZROOM* room = static_cast<const ZROOM*>(source);
        m_roomRef = room->m_roomRef;
        m_soundGraphId = room->m_soundGraphId;
    }
    ZTreeGroup::CopyData(source);
}

void ZROOM::ClassInit()
{
    ZTreeGroup::ClassInit();
}

void ZROOM::LinkGate(unsigned int gate)
{
    if (!m_gates)
        m_gates = new REFTAB(32);
    else if (m_gates->Exists(gate))
        return;
    m_gates->Add(gate);
    for (ZGEOM* geom = this; geom; geom = geom->Parent())
        geom->m_pBaseGeom->SetControl(BaseGeomControl::HasGate, 0);
}

void ZROOM::RemoveGate(unsigned int gate)
{
    if (m_gates)
    {
        m_gates->Remove(gate);
        if (!m_gates->Count())
        {
            delete m_gates;
            m_gates = 0;
            for (ZBaseGeom* geom = m_first; ForGroupsCheck(geom); geom = geom->Next)
                if (geom->Control() & BaseGeomControl::HasGate)
                    return;
            for (ZGEOM* parent = this; parent; parent = parent->Parent())
            {
                if (!parent->IsDerivedFrom(ZROOM::TypeID) || static_cast<ZROOM*>(parent)->m_gates)
                    break;
                parent->m_pBaseGeom->SetControl(0, BaseGeomControl::HasGate);
            }
        }
    }
}

void ZROOM::DetachGeom(ZBaseGeom* geom, bool update)
{
    ZGROUP::DetachGeom(geom, update);
    if (geom->GetType() == ZGATE::TypeID)
        RemoveGate(g_pSysInterface->m_engine->GeomPtrToRef(geom));
}

void ZROOM::AttachGeom(ZGEOM* geom, bool update, bool adjust)
{
    AttachGeom(geom->m_pBaseGeom, update, adjust);
}

void ZROOM::AttachGeom(ZBaseGeom* geom, bool update, bool adjust)
{
    ZGROUP::AttachGeom(geom, update, adjust);
    if (geom->GetType() == ZGATE::TypeID)
        LinkGate(g_pSysInterface->m_engine->GeomPtrToRef(geom));
}

unsigned int ZROOM::GetEnv()
{
    return m_roomRef;
}

ZROOM* ZROOM::CalcBestRoom(unsigned int, const float*, const float*, const float*)
{
    ModuleDebugBreak();
    return 0;
}

void ZROOM::SetRoomControl(unsigned int add, unsigned int remove)
{
    m_roomControl = (m_roomControl & ~remove) | add;
}

unsigned int ZROOM::RoomControl()
{
    return m_roomControl;
}

static inline ZBaseGeom** StaticDrawLists(unsigned int list, ZBaseGeom**& out, ZBaseGeom** end)
{
    SGeomPairRecursion pair;
    for (pair.InitPair(list); pair.pCur; pair.NextPair())
    {
        ZBaseGeom* const& first = pair.ReadGeom();
        ZBaseGeom* last = pair.ReadGeom();
        if (end <= out)
            return out;
        *out++ = first;
        *out++ = last;
    }
    return out;
}

ZBaseGeom** ZROOM::GetStaticPrimDrawGeomsListsRecur(ZBaseGeom** out, ZBaseGeom** end)
{
    return StaticDrawLists(m_staticPrimDrawList, out, end);
}

ZBaseGeom** ZROOM::GetStaticCustomDrawGeomsListsRecur(ZBaseGeom** out, ZBaseGeom** end)
{
    return StaticDrawLists(m_staticCustomDrawList, out, end);
}

ZBaseGeom** ZROOM::GetStaticLightsRecur(ZBaseGeom** out, ZBaseGeom** end)
{
    ZGROUP* groups[256];
    unsigned int count = 0;
    for (;;)
    {
        SGeomPairRecursion pair;
        for (pair.InitPair(m_lightList); pair.pCur; pair.NextPair())
        {
            ZBaseGeom* first = pair.ReadGeom();
            unsigned int tagged;
            ZBaseGeom* last = pair.ReadGeom(tagged);
            if (GeomListTag(tagged) == BGLT_Light)
            {
                if (end <= out)
                    return out;
                *out++ = first;
                *out++ = last;
            }
            else if (GeomListTag(tagged) == BGLT_Group)
            {
                for (; first <= last; ++first)
                {
                    ZGROUP* child = static_cast<ZGROUP*>(first->GetGeom());
                    const unsigned int& flags = child->GroupControl();
                    if ((flags & ZGROUP::ContainsLight) &&
                        !(child->m_pBaseGeom->Control() & (BaseGeomControl::TraversalMarker | BaseGeomControl::NotVisible)) &&
                        !child->IsDerivedFrom(ZROOM::TypeID) && count < 256)
                        groups[count++] = child;
                }
            }
        }
        if (!count)
            return out;
        // Both targets decrement the count and rescan the room list.
        --count;
    }
}

char* ZROOMParameters =
    "RoomRef Room=0;"
    "@long SoundGraphId;"
    "bool bNotInRoomTree=false;";
