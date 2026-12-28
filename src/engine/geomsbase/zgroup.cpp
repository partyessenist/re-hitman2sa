#include "engine/zstdlib/reftab_run.h"
#include "zgroup_inline.h"
#include "engine/audio/audio.h"
#include "engine/audio/soundevent.h"
#include "engine/audio/soundstate.h"
#include "zsndobj.h"
#include "zbound.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "zroom.h"
#include "zgeom_inline.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/geomsbase/geomcenter.h"

#include "engine/system/sysinterface.h"
#include "engine/enginedata/geomlist_inline.h"
#include "engine/enginedata/geombuffer.h"
#include "engine/system/module_debug.h"
#include "engine/drawing/renderbase.h"
#include "engine/zstdlib/zstring.h"
#include "zgeom_init.h"
#include <string.h>

class ZEditorGroup : public ZGROUP
{
public:
    ZEditorGroup(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void CopyDataBlock(DBLK* block);
};

__declspec(dllexport) ZGEOMCLASSINFO ZEditorGroup_ClassInfo("ZEditorGroup", sizeof(ZEditorGroup), "ZGROUP", 0x10002b, 0, 0,
    ZGEOMAllocator<ZEditorGroup>::AllocOne);

ZEditorGroup::ZEditorGroup(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base)
{
}

void ZEditorGroup::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    block->NextBlock();
}

__declspec(dllexport) ZGEOMCLASSINFO ZGROUP_ClassInfo("ZGROUP", sizeof(ZGROUP), "ZGEOM", ZGROUP::TypeID, 0, 0,
    ZGEOMAllocator<ZGROUP>::AllocOne);

ZGROUP::ZGROUP(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGEOM(info, name, base)
{
    m_unknown_0034 = -1;
    m_groupControl = LightPropagation;
    m_pfResMultiplier = 1.0f;
    m_worldFileId = 0;
    m_bounds = 0;
    m_overrideNearFar[1] = m_overrideNearFar[0] = 0.0f;
    vset(m_size, 0.0f, 0.0f, 0.0f);
    vset(m_center, 0.0f, 0.0f, 0.0f);
}

ZGROUP::~ZGROUP()
{
    DeleteGroupChildren(this);
    if (m_bounds)
    {
        delete m_bounds;
        m_bounds = 0;
    }
}

bool ZGROUP::Save(ZSaveGame* save)
{
    if (!ZGEOM::Save(save))
        return false;
    *save << m_size;
    *save << m_center;
    *save << m_groupControl;
    *save << m_unknown_0034;
    *save << m_worldFileId;
    *save << m_overrideNearFar[0];
    *save << m_overrideNearFar[1];
    *save << m_pfResMultiplier;
    return true;
}

bool ZGROUP::Load(ZLoadGame* load)
{
    if (!ZGEOM::Load(load))
        return false;
    *load >> m_size;
    *load >> m_center;
    *load >> m_groupControl;
    *load >> m_unknown_0034;
    *load >> m_worldFileId;
    *load >> m_overrideNearFar[0];
    *load >> m_overrideNearFar[1];
    *load >> m_pfResMultiplier;
    return true;
}

void ZGROUP::ClassInit()
{
    ZGEOM::ClassInit();
}

void ZGROUP::PrintStatus(int, int) const
{
}

void ZGROUP::SendCommandRecursive(unsigned short command, void* data, ZGEOM* sender)
{
    ZGEOM::SendCommandRecursive(command, data, sender);
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
        if (ZGEOM* child = geom->GetGeom())
            child->SendCommandRecursive(command, data, sender);
}

void ZGROUP::SetOverRideNearFar(float* values)
{
    m_overrideNearFar[0] = values[0];
    m_overrideNearFar[1] = values[1];
    if (m_overrideNearFar[0] == 0.0f && m_overrideNearFar[1] == 0.0f)
        m_groupControl &= ~OverrideNearFar;
    else
        m_groupControl |= OverrideNearFar;
}

float ZGROUP::GetPFResMultiplier() const
{
    return m_pfResMultiplier;
}

void ZGROUP::LinkBound(unsigned int ref)
{
    if (!m_bounds)
        m_bounds = new REFTAB(32);
    else if (m_bounds->Exists(ref))
        return;
    m_bounds->Add(ref);
}

void ZGROUP::RemoveBound(unsigned int ref)
{
    if (m_bounds)
    {
        m_bounds->Remove(ref);
        if (!m_bounds->Count())
        {
            delete m_bounds;
            m_bounds = 0;
        }
    }
}

static inline void LocalBoundPoint(float* local, const float* point, const ZGEOM* bound)
{
    vsub(local, point, bound->m_pBaseGeom->Pos());
    vmtmul(local, bound->m_pBaseGeom->Mat());
}

bool ZGROUP::GetAmbientSettings(const float*, float*, float*, float*) const
{
    return false;
}

bool ZGROUP::CheckBoxInside(const float* matrix, const float* center, const float* size) const
{
    M33 localMatrix;
    mreset(localMatrix);
    if (!rectBoxColi(localMatrix, m_center, m_size, matrix, center, size))
        return false;
    if (!m_bounds)
        return true;

    RefRun run;
    REH2_FOR_EACH_REF(m_bounds, run, ref)
    {
        ZGEOM* bound = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (bound)
        {
            V3 local;
            LocalBoundPoint(local, center, bound);
            mmtmul(localMatrix, matrix, bound->m_pBaseGeom->Mat());
            if (bound->CheckBoxInside(localMatrix, local, size))
                return true;
        }
        else
            m_bounds->RunDelRef(&run);
    }
    return false;
}

bool ZGROUP::CheckPointInside(const float* point, float margin) const
{
    V3 local;
    vsub(local, m_center, point);
    if (fast_fabs(local[0]) > m_size[0] - margin ||
        fast_fabs(local[1]) > m_size[1] - margin ||
        fast_fabs(local[2]) > m_size[2] - margin)
        return false;
    if (!m_bounds)
        return true;

    RefRun run;
    REH2_FOR_EACH_REF(m_bounds, run, ref)
    {
        ZGEOM* bound = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (bound)
        {
            LocalBoundPoint(local, point, bound);
            if (bound->CheckPointInside(local, margin))
                return true;
        }
        else
            m_bounds->RunDelRef(&run);
    }
    return false;
}

float ZGROUP::GetPointInsideDistance(const float* point)
{
    V3 offset;
    if (!m_bounds)
    {
        vsub(offset, m_center, point);
        return DistanceBoxAndPoint(offset, m_size);
    }

    float best = 1e38f;

    RefRun run;
    REH2_FOR_EACH_REF(m_bounds, run, ref)
    {
        ZGEOM* bound = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (bound)
        {
            V3 local;
            LocalBoundPoint(local, point, bound);
            float distance = bound->GetPointInsideDistance(local);
            if (best > distance)
                best = distance;
        }
        else
            m_bounds->RunDelRef(&run);
    }
    return best;
}

void ZGROUP::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    // The first and last optional integers are consumed but not retained.
    int reset = GRReset;
    if (block->GetType() == DataTag::Long)
        block->Get(&reset, 1);
    m_pfResMultiplier = 1.0f;
    if (block->GetType() == DataTag::Float)
        block->Get(&m_pfResMultiplier, 1);
    m_groupControl |= LightPropagation;
    if (block->GetType() == DataTag::Long)
    {
        int lightShinesIn;
        block->Get(&lightShinesIn, 1);
        if (!lightShinesIn)
            m_groupControl &= ~LightShinesIn;
    }
    if (block->GetType() == DataTag::Long)
    {
        int lightShinesOut;
        block->Get(&lightShinesOut, 1);
        if (!lightShinesOut)
            m_groupControl &= ~LightShinesOut;
    }
    int coliMaskOff = 0;
    if (block->GetType() == DataTag::Long)
        block->Get(&coliMaskOff, 1);
    block->NextBlock();
}

bool ZGROUP::CopyResetGroupData(DBLK* block)
{
    int reset;
    block->Get(&reset, 1);
    if (reset != GRNoReset)
        return false;
    return true;
}

void ZGROUP::CopyData(const ZGEOM* source)
{
    const ZGROUP* group = static_cast<const ZGROUP*>(source);
    m_overrideNearFar[0] = group->m_overrideNearFar[0];
    m_overrideNearFar[1] = group->m_overrideNearFar[1];
    m_groupControl &= LoadWorld;
    m_groupControl |= group->m_groupControl & ~LoadWorld;
    m_worldFileId = group->m_worldFileId;
    ZGEOM::CopyData(source);
}

ZGEOM* ZGROUP::Duplicate(ZGROUP* parent, DBLK* block, char* name, char* type, bool recursive)
{
    ZGROUP* copy = static_cast<ZGROUP*>(ZGEOM::Duplicate(parent, block, name, type, false));
    if (recursive && copy)
        for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
        {
            ZGEOM* child = geom->GetGeom();
            if (child)
            {
                const char* childType = child->m_classInfo->ClassInfoName();
                child->Duplicate(copy, 0, const_cast<char*>(objectName(child)), const_cast<char*>(childType), true);
            }
        }
    return copy;
}

static inline REF PrepareGroupCopy(ZGEOM* copy, const float* matrix, const float* position)
{
    REF root = g_pSysInterface->m_engine->GeomPtrToRef(copy);
    if (matrix && position)
        copy->SetMatPos(matrix, position);
    return root;
}

ZGEOM* ZGROUP::DuplicateInit(ZGROUP* parent, const float* matrix, const float* position, DBLK* block, char* name, char* type, bool recursive)
{
    ZGEOM* copy = Duplicate(parent, block, name, type, recursive);
    if (!copy)
        return 0;
    REF root = PrepareGroupCopy(copy, matrix, position);
    REFTAB32 refs;
    InitGeomHierarchy(copy, refs, true);
    if (!g_pSysInterface->m_engine->GeomRefToBasePtr(root))
        return 0;
    return copy;
}

ZGEOM* ZGROUP::DuplicateToResource(ZGROUP* parent, unsigned int id, DBLK* block, char* name, bool recursive)
{
    ZGROUP* copy = static_cast<ZGROUP*>(ZGEOM::DuplicateToResource(parent, id, block, name, false));
    if (recursive && copy)
        for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
        {
            if (!geom->GetGeom())
                ModuleDebugBreak();
            ZGEOM* child = geom->GetGeom();
            child->DuplicateToResource(copy, id, 0, const_cast<char*>(objectName(child)), true);
        }
    return copy;
}

ZGEOM* ZGROUP::DuplicateToResourceInit(ZGROUP* parent, unsigned int id, const float* matrix, const float* position, DBLK* block, char* name, bool recursive)
{
    ZGEOM* copy = DuplicateToResource(parent, id, block, name, recursive);
    if (!copy)
        return 0;
    REF root = PrepareGroupCopy(copy, matrix, position);
    REFTAB32 refs;
    InitGeomHierarchy(copy, refs, true);
    if (!g_pSysInterface->m_engine->GeomRefToBasePtr(root))
        return 0;
    return copy;
}

void ZGROUP::AttachGeom(ZGEOM* geom, bool update, bool adjust)
{
    AttachGeom(geom->m_pBaseGeom, update, adjust);
}

// Both insertion paths keep groups ahead of the other children.
static inline void PrependChild(ZGROUP* group, ZBaseGeom* geom)
{
    geom->Next = group->m_first;
    geom->SetPrev(0);
    if (group->m_first)
        group->m_first->SetPrev(geom);
    else
        group->m_last = geom;
    group->m_first = geom;
    ++group->m_count;
}

static inline void AppendChild(ZGROUP* group, ZBaseGeom* geom)
{
    geom->SetPrev(group->m_last);
    geom->Next = 0;
    if (group->m_last)
        group->m_last->Next = geom;
    else
        group->m_first = geom;
    group->m_last = geom;
    ++group->m_count;
}

static inline void InsertChildBefore(ZGROUP* group, ZBaseGeom* geom, ZBaseGeom* before)
{
    geom->SetPrev(before->GetPrev());
    geom->Next = before;
    if (geom->GetPrev())
        geom->GetPrev()->Next = geom;
    else
        group->m_first = geom;
    before->SetPrev(geom);
    ++group->m_count;
}

void ZGROUP::AttachGeom(ZBaseGeom* geom, bool front, bool adjust)
{
    // Both builds query the parent once before testing the base pointer.
    geom->ParentGroup();
    if (geom->Parent())
        geom->ParentGroup()->DetachGeom(geom, false);
    if (!m_pBaseGeom->Active() && geom->Active())
        geom->MakeInactive();

    unsigned int control = geom->Control();
    if (GetBaseGeomListType(geom->GetType(), control) == BGLT_Light)
        m_lightList = g_pSysInterface->m_engine->m_pGeomBuffer->AddGeoms(m_lightList, geom, geom);
    geom->SetParent(m_pBaseGeom);
    if (front)
    {
        if (!(geom->GetType() & GeomType::Group))
        {
            ZBaseGeom* before = 0;
            for (ZBaseGeom* p = m_last; p && !(p->GetType() & GeomType::Group); p = p->GetPrev())
                before = p;
            if (before)
                InsertChildBefore(this, geom, before);
            else
                AppendChild(this, geom);
        }
        else
            PrependChild(this, geom);
    }
    else
    {
        if (!(geom->GetType() & GeomType::Group))
            AppendChild(this, geom);
        else
            PrependChild(this, geom);
    }

    if (m_pBaseGeom->Control() & BaseGeomControl::Hidden)
        geom->Hide(true);
    if (g_pSysInterface->m_engine->IsPureWorldFile() && !(geom->Control() & BaseGeomControl::Dynamic) && adjust)
        geom->CalcMaxMin();
    if (geom->GetType() == ZBOUND::TypeID)
        LinkBound(g_pSysInterface->m_engine->GeomPtrToRef(geom));
    ZTreeGroup* tree = m_pBaseGeom->GetTreeGroup();
    if (tree)
        tree->AttachTreeGroupChilds(geom);
    ZTreeGroup* dynamicTree = m_pBaseGeom->GetDynamicTreeGroup();
    if (dynamicTree)
        dynamicTree->AttachDynamicGeoms(geom);
    if (geom->Control() & BaseGeomControl::Dynamic)
        InvalidateBounds();
    else if ((geom->GetType() & GeomType::Group) &&
             (static_cast<ZGROUP*>(geom->GetGeom())->m_groupControl & BoundsInvalid))
        InvalidateBounds();
    if ((geom->GetType() & GeomType::Light) || ((geom->GetType() & GeomType::Group) &&
        (static_cast<ZGROUP*>(geom->GetGeom())->m_groupControl & ContainsLight)))
        GroupContainsLight();
    if (m_pBaseGeom->Control() & BaseGeomControl::DynamicMask)
    {
        if (m_pBaseGeom->Control() & BaseGeomControl::Dynamic)
            geom->SetDynamicParent(m_pBaseGeom);
        else
            geom->SetDynamicParent(m_pBaseGeom->GetDynamicParent());
    }
    if (!(geom->Control() & BaseGeomControl::ExcludedFromRoomLists) && (geom->Control() & BaseGeomControl::Dynamic))
    {
        if (!geom->m_pDynId)
            geom->AttachToDynamicContainer();
        geom->AssignToRooms();
    }
    geom->AttachToRoomsDrawLists(0);
}

void ZGROUP::InvalidateBounds()
{
    for (ZGROUP* group = this; group; group = static_cast<ZGROUP*>(group->Parent()))
        group->m_groupControl |= BoundsInvalid;
}

void ZGROUP::GroupContainsLight()
{
    for (ZGROUP* group = this; group; group = static_cast<ZGROUP*>(group->Parent()))
        group->m_groupControl |= ContainsLight;
}

void ZGROUP::DetachGeom(ZBaseGeom* geom, bool update)
{
    geom->DetachFromRoomsDrawLists(0);
    if (!(geom->Control() & BaseGeomControl::ExcludedFromRoomLists) && (geom->Control() & BaseGeomControl::Dynamic))
    {
        if (!geom->m_pDynId)
            geom->DetachFromDynamicContainer(0);
        geom->FreeRoomList();
    }
    if (m_pBaseGeom->Control() & BaseGeomControl::DynamicMask)
        geom->RemoveDynamicParent();
    if (!update)
    {
        ZTreeGroup* dynamicTree = m_pBaseGeom->GetDynamicTreeGroup();
        if (dynamicTree)
            dynamicTree->DetachDynamicGeoms(geom);
        ZTreeGroup* tree = m_pBaseGeom->GetTreeGroup();
        if (tree)
            tree->DetachTreeGroupChilds(geom);
    }
    if (!(geom->Control() & BaseGeomControl::Dynamic) && g_pSysInterface->m_engine->IsPureWorldFile())
        CorrectCenSize();
    unsigned int control = geom->Control();
    if (GetBaseGeomListType(geom->GetType(), control) == BGLT_Light)
        m_lightList = g_pSysInterface->m_engine->m_pGeomBuffer->RemoveGeoms(m_lightList, geom, geom);
    if (geom->GetPrev())
        geom->GetPrev()->Next = geom->Next;
    else
        m_first = geom->Next;
    if (geom->Next)
        geom->Next->SetPrev(geom->GetPrev());
    else
        m_last = geom->GetPrev();
    // Both targets clear these links twice and call SetParent again after RemoveBound.
    geom->Next = 0;
    geom->SetPrev(0);
    geom->SetPrev(0);
    geom->Next = 0;
    geom->SetParent(0);
    --m_count;
    if (geom->GetType() == ZBOUND::TypeID)
        RemoveBound(g_pSysInterface->m_engine->GeomPtrToRef(geom));
    geom->SetParent(0);
}

ZGEOM* ZGROUP::CreateGeom(const char* name, const char* type, bool update, bool adjust)
{
    ZBaseGeom* geom = g_pSysInterface->m_engine->m_pGeomBuffer->AllocGeom(name, type, 0, 0);
    if (!geom)
        return 0;
    AttachGeom(geom, update, adjust);
    return geom->GetGeom();
}

ZGEOM* ZGROUP::CreateResourceGeom(const char* name, unsigned int id, unsigned int type, bool update, bool adjust)
{
    if (g_pSysInterface->m_engine->ResourcesDisabled())
    {
        const char* typeName = g_pSysInterface->m_engine->GetClassInfo(type)->ClassInfoName();
        return CreateGeom(name, typeName, update, adjust);
    }

    ZBaseGeom* geom = g_pSysInterface->m_engine->m_pGeomBuffer->AllocResourceGeom(name, id, type);
    if (!geom)
        return 0;
    AttachGeom(geom, update, adjust);
    return geom->GetGeom();
}

void ZGROUP::CreateParentsRecur(ZGROUP* source, ZGROUP** parent, bool recursive)
{
    if (source->Parent())
    {
        CreateParentsRecur(static_cast<ZGROUP*>(source->Parent()), parent, true);
        ZGROUP* group = static_cast<ZGROUP*>((*parent)->FindGeom(objectName(source), 0));
        while (group && (group->m_groupControl & LoadWorld))
            group = static_cast<ZGROUP*>((*parent)->FindGeom(objectName(source), group->m_pBaseGeom));
        if (group)
            *parent = group;
        else
            *parent = static_cast<ZGROUP*>(source->Duplicate(*parent, 0, 0, 0, false));
    }
}

void ZGROUP::SetGroupControl(unsigned int lAddBits, unsigned int lRemBits)
{
    m_groupControl = (m_groupControl & ~lRemBits) | lAddBits;
}

unsigned int ZGROUP::GroupControl() const
{
    return m_groupControl;
}

int ZGROUP::GroupDepth()
{
    int depth = 0;
    for (ZBaseGeom* geom = m_pBaseGeom; geom; geom = geom->Parent())
        ++depth;
    return depth;
}

void ZGROUP::CorrectCenSizeRecur()
{
    for (ZBaseGeom* geom = m_first; ForGroupsCheck(geom); geom = geom->Next)
        static_cast<ZGROUP*>(geom->GetGeom())->CorrectCenSizeRecur();
    CorrectCenSize();
}

void ZGROUP::CorrectCenSize()
{
    // The Windows build retains both box calculations even though their
    // results are unused after the virtual update.
    float vMax1[3], vMin1[3], vMax2[3], vMin2[3];
    vadd(vMax1, m_pBaseGeom->Cen(), m_pBaseGeom->Size());
    vsub(vMin1, m_pBaseGeom->Cen(), m_pBaseGeom->Size());
    CalcCenSize();
    if (m_pBaseGeom->GetRadius() != 0.0f)
    {
        vadd(vMax2, m_pBaseGeom->Cen(), m_pBaseGeom->Size());
        vsub(vMin2, m_pBaseGeom->Cen(), m_pBaseGeom->Size());
    }
}

static inline void BoxCorners(float* upper, float* lower, const float* center, const float* size)
{
    vadd(upper, center, size);
    vsub(lower, center, size);
}

void ZGROUP::GetCenSizeRecur(float* center, float* size, bool visibleOnly)
{
    float Max[3] = { -1e38f, -1e38f, -1e38f };
    float Min[3] = { 1e38f, 1e38f, 1e38f };
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
    {
        if (geom->DisableParentBoundAdjust())
            continue;
        if (visibleOnly && (geom->Control() & BaseGeomControl::InactiveOrHidden))
            continue;

        float Cen1[3], Size1[3], Max1[3], Min1[3];
        if (geom->GetType() & GeomType::Group)
            static_cast<ZGROUP*>(geom->GetGeom())->GetCenSizeRecur(Cen1, Size1, visibleOnly);
        else
            REH2_READ_GEOM_BOX(geom, Cen1, Size1);
        REH2_TRANSFORM_PARENT_BOX(geom, Cen1, Size1);
        BoxCorners(Max1, Min1, Cen1, Size1);
        vmax(Max, Max1);
        vmin(Min, Min1);
    }
    BoundsMidpoint(center, Max, Min);
    vsub(size, Max, center);
}

void ZGROUP::CalcCenSize()
{
    float Max[3] = { -1e38f, -1e38f, -1e38f };
    float Min[3] = { 1e38f, 1e38f, 1e38f };
    float ChildMax[3] = { -1e38f, -1e38f, -1e38f };
    float ChildMin[3] = { 1e38f, 1e38f, 1e38f };
    if (!Parent() && (m_control & Displayed))
    {
        vset(Max, 2500.0f, 0.0f, 2500.0f);
        vset(Min, -2500.0f, 0.0f, -2500.0f);
    }
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
    {
        if (geom->DisableParentBoundAdjust())
            continue;
        if (!strcmp(geom->Name(), "MOVETOCREATION"))
            continue;

        float vCen[3], vSize[3], Max1[3], Min1[3];
        if (geom->GetParentBox(vCen, vSize))
        {
            BoxCorners(Max1, Min1, vCen, vSize);
            vmax(Max, Max1);
            vmin(Min, Min1);
            vmax(ChildMax, Max1);
            vmin(ChildMin, Min1);
        }
    }

    if (Max[0] == -1e38f)
    {
        SetEmptyBounds(this);
    }
    else
    {
        float v[3];
        BoundsMidpoint(v, Max, Min);
        m_pBaseGeom->SetCen(v);
        vsub(v, Max, v);
        m_pBaseGeom->SetSize(v);
        m_pBaseGeom->SetRadius(BoundsRadius(v));
    }
    if (ChildMax[0] == -1e38f)
    {
        vset(m_size, 0.0f, 0.0f, 0.0f);
        vset(m_center, 0.0f, 0.0f, 0.0f);
    }
    else
    {
        vadd(m_center, ChildMax, ChildMin);
        vscalar(m_center, 0.5f);
        vsub(m_size, ChildMax, m_center);
    }
}

void ZGROUP::CalcCenSizeRecur()
{
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
        if (geom->GetType() & GeomType::Group)
            static_cast<ZGROUP*>(geom->GetGeom())->CalcCenSizeRecur();
        else
            geom->CalcCenSize(false);
    CalcCenSize();
}

eGlobalTreeType ZGROUP::GetBoundTreeType()
{
    return GT_Groups;
}

void ZGROUP::DrawHelpers(ZRender* render, ZCAMERA*, const float* matrix, const float* position)
{
    unsigned int control = m_control;
    if (control & Displayed)
    {
        float center[3];
        vmmul(center, m_pBaseGeom->Cen(), matrix);
        vadd(center, position);
        if (control & (Selected | DisplayBounds))
        {
            float size[3];
            vset(size, 1.0f, 1.0f, 1.0f);
            vadd(size, m_pBaseGeom->Size());
            render->DrawSelectGroupPrim(matrix, center, size);
        }
    }
}

void ZGROUP::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (m_pBaseGeom->Prim() || (m_control & Displayed))
    {
        DrawHelpers(render, camera, matrix, position);
        if (!Parent())
        {
            float scale[3];
            vset(scale, 5000.0f, 1.0f, 5000.0f);
            render->DrawGridPrim(matrix, position, scale);
        }
    }
}

void ZGROUP::Freeze(bool OnOff)
{
    ZGEOM::Freeze(OnOff);
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
        geom->Freeze(OnOff);
}

ZGEOM* ZGROUP::FindMaskGeom(const char* name, int mask) const
{
    const char* end = strchr(name, '\\');
    if (!end)
        end = name + strlen(name);
    unsigned int length = end - name;
    for (ZBaseGeom* geom = m_first; ForGroupsCheck(geom); geom = geom->Next)
    {
        ZGROUP* group = static_cast<ZGROUP*>(geom->GetGeom());
        if ((group->m_groupControl & mask) && strlen(objectName(group)) == length &&
            !memicmp(objectName(group), name, length))
        {
            if (!*end)
                return group;
            return group->FindGeom(end + 1, 0);
        }
    }
    return 0;
}

ZGEOM* ZGROUP::FindMasterGeom(const char* name) const
{
    return FindMaskGeom(name, MasterGroup);
}

ZGEOM* ZGROUP::FindLoadWorldGeom(const char* name) const
{
    return FindMaskGeom(name, LoadWorld);
}

// Sibling searches read +0x30 from the base record on both platforms.
// This overlaps the first center component. Preserve its bits without aliasing.
static inline unsigned int SiblingSearchFlags(const ZBaseGeom* geom)
{
    unsigned int flags;
    memcpy(&flags, geom->Cen(), sizeof(flags));
    return flags;
}

// The sibling and direct name searches reload GetGeom after striwcmp.
ZGEOM* ZGROUP::FindGeom(const char* name, ZBaseGeom* start)
{
    if (!Parent() && !stricmp(name, "ROOT"))
        return this;
    if (start)
    {
        const char* last = strrchr(name, '\\');
        if (last)
            name = last + 1;
        for (ZBaseGeom* geom = start->Next; geom; geom = geom->Next)
        {
            if (!(geom->GetType() & GeomType::Group) || ((geom->GetType() & GeomType::Group) &&
                    !(SiblingSearchFlags(geom) & 0x802)))
            {
                ZGEOM* child = geom->GetGeom();
                if (child && !striwcmp(objectName(child), name))
                    return geom->GetGeom();
            }
        }
        return 0;
    }

    if (strlen(name) > 5 && !memcmp(name, "ROOT\\", 5))
        name += 5;
    const char* end = strchr(name, '\\');
    if (end)
    {
        unsigned int length = end - name;
        for (ZBaseGeom* geom = m_first; ForGroupsCheck(geom); geom = geom->Next)
        {
            ZGROUP* group = static_cast<ZGROUP*>(geom->GetGeom());
            if (!(group->m_groupControl & MasterOrLoadWorld) && strlen(objectName(group)) == length &&
                !memicmp(objectName(group), name, length))
            {
                ZGEOM* found = group->FindGeom(end + 1, 0);
                if (found)
                    return found;
            }
        }
    }
    else
    {
        for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
        {
            if ((geom->GetType() & GeomType::Group) &&
                (static_cast<ZGROUP*>(geom->GetGeom())->m_groupControl & MasterOrLoadWorld))
                continue;
            ZGEOM* child = geom->GetGeom();
            if (child && !striwcmp(objectName(child), name))
                return geom->GetGeom();
        }
    }
    return 0;
}

ZHELPER* ZGROUP::AddText(const float*, const char*, int, const char*)
{
    return 0;
}

unsigned int ZGROUP::AddLine(const float*, const float*, unsigned int)
{
    return 0;
}

bool ZGROUP::ModifyLine(unsigned int, const float*, const float*, unsigned int)
{
    return false;
}

bool ZGROUP::RemoveLine(unsigned int)
{
    return false;
}

unsigned int ZGROUP::AddTriangle(const float*, const float*, const float*, unsigned int)
{
    return 0;
}

bool ZGROUP::ModifyTriangle(unsigned int, const float*, const float*, const float*, unsigned int)
{
    return false;
}

bool ZGROUP::RemoveTriangle(unsigned int)
{
    return false;
}

unsigned int ZGROUP::AddBox(const float*, const float*, const float*, int, bool)
{
    return 0;
}

bool ZGROUP::ModifyBox(unsigned int, const float*, const float*, const float*, int, bool)
{
    return false;
}

bool ZGROUP::RemoveBox(unsigned int)
{
    return false;
}

ZHELPER* ZGROUP::AddMat(const float*, const float*, const char*)
{
    return 0;
}

ZHELPER* ZGROUP::AddSphere(const float*, const float*, const float*, int, const char*)
{
    return 0;
}

SREF ZGROUP::AddSound2d(int wave)
{
    if (!g_pSysInterface->m_sound)
        return 0;
    return g_pSysInterface->m_sound->AddSound2d(wave);
}

SREF ZGROUP::AddSound3d(float* direction, float* pos, int wave, int event,
                               REF source, unsigned int data)
{
    if (!g_pSysInterface->m_sound)
        return 0;
    if (!wave)
        return 0;
    SREF ref = g_pSysInterface->m_sound->AddSound3d(this, wave, direction, pos);
    if (!ref)
        return 0;
    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
    if (!sound)
        return 0;

    int index = sound->m_wave;
    SoundDefinition* def = g_pSysInterface->m_sound->GetSoundObject(index);
    sound->SetMinDistance(def->minDistance);
    if (event != SoundEvent::Suppress)
    {
        if (event == SoundEvent::FromDefinition && def->kind == SoundKind::Sound)
            event = def->event;
        if (event)
        {
            float point[3];
            vcpy(point, pos);
            GetRootPoint(point);
            g_pSysInterface->m_sound->AddEvent(this, point, event, wave, source, data);
        }
    }
    return ref;
}

SREF ZGROUP::AddSound3d(float* direction, float* pos, int a, int b, int event,
                               REF source, unsigned int data)
{
    if (!g_pSysInterface->m_sound)
        return 0;
    int wave = g_pSysInterface->m_sound->GetMapping(a, b);
    if (!wave)
        return 0;
    return AddSound3d(direction, pos, wave, event, source, data);
}

void ZGROUP::GetMembers(REFTAB* members, int mask)
{
    ZGEOM::GetMembers(members, mask);
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(geom);
        if (!members->Exists(ref))
            g_pSysInterface->m_engine->GeomRefToPtr(ref)->GetMembers(members, mask);
    }
}

static inline void RecurNext(const ZGROUP* root, const ZBaseGeom** p, bool skipRooms)
{
    if (!root->m_count && *p == root->m_pBaseGeom)
    {
        *p = 0;
        return;
    }
    if (((*p)->GetType() & GeomType::Group) &&
        (!skipRooms || *p == root->m_pBaseGeom || !(*p)->IsDerivedFrom(ZROOM::TypeID)))
    {
        ZGROUP* group = static_cast<ZGROUP*>((*p)->GetGeom());
        if (group->m_first)
        {
            *p = group->m_first;
            return;
        }
    }
    do
    {
        if ((*p)->Next)
        {
            *p = (*p)->Next;
            return;
        }
        *p = (*p)->Parent();
        if (*p == root->m_pBaseGeom)
            *p = 0;
    } while (*p);
}

void ZGROUP::RecurGetNext(const ZBaseGeom** p) const
{
    RecurNext(this, p, false);
}

void ZGROUP::RecurGetNextGroup(const ZBaseGeom** p) const
{
    if (!m_count && *p == m_pBaseGeom)
    {
        *p = 0;
        return;
    }
    ZBaseGeom* child = static_cast<ZGROUP*>((*p)->GetGeom())->m_first;
    if (child && (child->GetType() & GeomType::Group))
    {
        *p = child;
        return;
    }
    do
    {
        if ((*p)->Next)
        {
            *p = (*p)->Next;
            if ((*p)->GetType() & GeomType::Group)
                return;
        }
        *p = (*p)->Parent();
        if (*p == m_pBaseGeom)
            *p = 0;
    } while (*p);
}

void ZGROUP::RecurGetNextExclRoom(const ZBaseGeom** p) const
{
    RecurNext(this, p, true);
}

ZBaseGeom** ZGROUP::GetStaticLights(ZBaseGeom** out, ZBaseGeom** end)
{
    SGeomPairRecursion pair;
    for (pair.InitPair(m_lightList); pair.pCur; pair.NextPair())
    {
        ZBaseGeom* const& first = pair.ReadGeom();
        unsigned int tagged;
        ZBaseGeom* last = pair.ReadGeom(tagged);
        if (GeomListTag(tagged) == BGLT_Light)
        {
            if (end <= out)
                return out;
            *out++ = first;
            *out++ = last;
        }
    }
    return out;
}

void ZGROUP::ResetGroupPosition(bool reset)
{
    if (reset)
    {
        if (m_groupControl & PositionReset)
            return;
        SetGroupControl(PositionReset, 0);
    }
    else
    {
        if (!(m_groupControl & PositionReset))
            return;
        SetGroupControl(0, PositionReset);
    }

    float offset[3];
    vcpy(offset, m_pBaseGeom->Cen());
    vcpy(m_pBaseGeom->Cen(), m_pBaseGeom->Pos());
    vcpy(m_pBaseGeom->Pos(), offset);
    vsub(offset, m_pBaseGeom->Pos(), m_pBaseGeom->Cen());
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
        vsub(geom->Pos(), offset);
}

char* ZGroupParameters =
    "enum ResetGroup={NoReset,Reset,NoResetRecursive};"
    "float PFResMultiplier=1.0;"
    "bool LightShinesIn=true;"
    "bool LightShinesOut=true;"
    "enumbits ColiMaskOff={All,Background,Shot,WaterGlass,NoWalk,Sight,Hero,Camera,NPC};";
