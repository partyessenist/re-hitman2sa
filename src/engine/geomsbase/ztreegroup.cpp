#include "zroom.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/zstdlib/treecommon_inline.h"
#include "engine/drawing/zcollisionbase_inline.h"
#include "zgroup_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/octreecompiled.h"
#include "engine/zstdlib/chunk.h"
#include "engine/zstdlib/align16.h"
#include "engine/zstdlib/quadtree.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/drawing/renderbasedll.h"
#include <string.h>
#include "engine/geomsbase/geomcenter.h"

LINKREFTAB* g_pChildTreeGroupsList;

__declspec(dllexport) ZGEOMCLASSINFO ZTreeGroup_ClassInfo("ZTreeGroup", sizeof(ZTreeGroup), "ZGROUP", ZTreeGroup::TypeID, 0, 0,
    ZGEOMAllocator<ZTreeGroup>::AllocOne);

bool __fastcall GeomBoundCubeChk(unsigned int reference, SOctreeChk* check)
{
    SGeomBoundCubeChk* query = static_cast<SGeomBoundCubeChk*>(check);
    ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(reference);
    return CollectTreeGeom(query, geom, query->GeomConOn);
}

ZTreeGroup::ZTreeGroup(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base)
{
    m_lists = 0;
    m_dynamicTree = 0;
    m_private = false;
    m_staticContainer = false;
    m_dynamicContainer = false;
    m_children = 0;
    m_treeOffset = -1;
    InitGlobalBounds();
}

ZTreeGroup::~ZTreeGroup()
{
    DeleteGroupChildren(this);
    if (Parent() && !IsPrivate() && Parent())
    {
        ZTreeGroup* tree = Parent()->m_pBaseGeom->GetTreeGroup();
        if (tree)
            tree->RemoveChildTreeGroup(this);
    }
    FreeGlobalBounds();
    FreeDynamicTrees();
}

eGlobalTreeType ZTreeGroup::GetBoundTreeType()
{
    return GT_TreeGroups;
}

void ZTreeGroup::CopyDataBlock(DBLK* block)
{
    ZGROUP::CopyDataBlock(block);
    if (block->GetType() == DataTag::Long)
    {
        int dynamic = 0;
        int fixed = 0;
        int privateTree = 0;
        block->Get(&dynamic, 1);
        if (block->GetType() == DataTag::Long)
            block->Get(&fixed, 1);
        if (block->GetType() == DataTag::Long)
            block->Get(&privateTree, 1);
        if (IsDerivedFrom(ZROOM::TypeID))
            fixed = 1;
        MakeDynamicContainer(dynamic != 0);
        MakeStaticContainer(fixed != 0);
        MakePrivate(privateTree != 0);
    }
    block->NextBlock();
}

void ZTreeGroup::CopyData(const ZGEOM* source)
{
    source->IsDerivedFrom(ZTreeGroup::TypeID);
    ZGROUP::CopyData(source);
}

void ZTreeGroup::ClassInit()
{
    ZGROUP::ClassInit();
    CQuadtree* tree = GetDynamicTreePtr();
    if (tree)
    {
        REFTAB32 geoms;
        STreeGetAll info;
        info.Geoms = &geoms;
        info.pChkFunc = TreeGetAllCallBack;
        tree->GetEverything(&info);
        RefRun it;
        REH2_FOR_EACH_REF(&geoms, it, ref)
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
            if (geom)
            {
                geom->DetachFromDynamicContainer(0);
                geom->AttachToDynamicContainer();
            }
        }
    }
}

// Private groups never forward a child. Forwarding stops at the
// matching container, except when changing the container itself.
enum Forwarding { AnyParent, StaticChild, DynamicChild };

// Privacy transitions transfer only the static children. Reload
// the list pointer after every child operation.
static inline void TransferChildren(ZTreeGroup* group, ZTreeGroup* tree, Forwarding mode, bool add)
{
    if (!group->m_lists)
        return;
    if (mode == DynamicChild)
    {
        for (unsigned int i = 0; i != group->m_lists->dynamicCount; ++i)
        {
            if (add)
                tree->AddDynamicChildTreeGroup(group->m_lists->dynamicList[i]);
            else
                tree->RemoveDynamicChildTreeGroup(group->m_lists->dynamicList[i]);
        }
    }
    else
    {
        for (unsigned int i = 0; i != group->m_lists->staticCount; ++i)
        {
            if (add)
                tree->AddStaticChildTreeGroup(group->m_lists->staticList[i]);
            else
                tree->RemoveStaticChildTreeGroup(group->m_lists->staticList[i]);
        }
    }
}

void ZTreeGroup::MakePrivate(bool enable)
{
    if (m_private != enable)
    {
        if (Parent())
        {
            ZTreeGroup* dynamicTree = Parent()->m_pBaseGeom->GetDynamicTreeGroup();
            if (dynamicTree)
            {
                if (enable)
                    dynamicTree->DetachDynamicGeoms(m_pBaseGeom);
                else
                    dynamicTree->AttachDynamicGeoms(m_pBaseGeom);
            }
            ZTreeGroup* tree = Parent()->m_pBaseGeom->GetTreeGroup();
            if (tree)
            {
                if (enable)
                {
                    tree->RemoveChildTreeGroup(this);
                    TransferChildren(this, tree, StaticChild, false);
                }
                else
                {
                    tree->AddChildTreeGroup(this);
                    TransferChildren(this, tree, StaticChild, true);
                }
            }
        }
        m_private = enable;
    }
}

void ZTreeGroup::AddChildTreeGroup(ZTreeGroup* child)
{
    if (!m_children)
        m_children = new REFTAB(4);
    m_children->Add(reinterpret_cast<unsigned int>(child));
    if (child->IsStaticContainer())
        AddStaticChildTreeGroup(child);
    if (child->IsDynamicContainer())
        AddDynamicChildTreeGroup(child);
}

void ZTreeGroup::RemoveChildTreeGroup(ZTreeGroup* child)
{
    m_children->Remove(reinterpret_cast<unsigned int>(child));
    if (!m_children->Count())
    {
        delete m_children;
        m_children = 0;
    }
    if (child->IsStaticContainer())
        RemoveStaticChildTreeGroup(child);
    if (child->IsDynamicContainer())
        RemoveDynamicChildTreeGroup(child);
}

REFTAB* ZTreeGroup::GetChildTreeGroupList() const
{
    return m_children;
}

// LINKREFTAB::Add returns the payload after the reference word. The
// two child counts occupy that word, followed by 256 and 32 pointers.
static inline void AllocateLists(TreeGroupLists*& lists)
{
    REF* values = g_pChildTreeGroupsList->Add(0);
    lists = reinterpret_cast<TreeGroupLists*>(values - 1);
    memset(lists, 0, sizeof(TreeGroupLists));
}

static inline void FreeLists(ZTreeGroup* group)
{
    g_pChildTreeGroupsList->DelRefPtr(reinterpret_cast<REF*>(group->m_lists));
    group->m_lists = 0;
    if (!g_pChildTreeGroupsList->Count())
    {
        delete g_pChildTreeGroupsList;
        g_pChildTreeGroupsList = 0;
    }
}

// Both removals assume the child is present and fill its slot with the last entry.
static inline unsigned int FindChild(ZTreeGroup** items, unsigned short count, ZTreeGroup* child)
{
    unsigned int i;
    for (i = 0; i != count; ++i)
        if (items[i] == child)
            break;
    return i;
}

static inline ZTreeGroup* ContainerParent(ZTreeGroup* group, Forwarding mode = AnyParent)
{
    if (group->IsPrivate())
        return 0;
    if (mode == StaticChild && group->IsStaticContainer())
        return 0;
    if (mode == DynamicChild && group->IsDynamicContainer())
        return 0;
    if (group->Parent())
        return group->Parent()->m_pBaseGeom->GetTreeGroup();
    return 0;
}

void ZTreeGroup::AddStaticChildTreeGroup(ZTreeGroup* child)
{
    if (!m_lists)
    {
        if (!g_pChildTreeGroupsList)
            g_pChildTreeGroupsList = new LINKREFTAB(1, sizeof(TreeGroupLists) / sizeof(unsigned int) - 1);
        AllocateLists(m_lists);
    }
    m_lists->staticList[m_lists->staticCount] = child;
    ++m_lists->staticCount;
    if (ZTreeGroup* tree = ContainerParent(this, StaticChild))
        tree->AddStaticChildTreeGroup(child);
}

void ZTreeGroup::RemoveStaticChildTreeGroup(ZTreeGroup* child)
{
    unsigned int i = FindChild(m_lists->staticList, m_lists->staticCount, child);
    --m_lists->staticCount;
    if (m_lists->staticCount)
        m_lists->staticList[i] = m_lists->staticList[m_lists->staticCount];
    else if (!m_lists->dynamicCount)
    {
        FreeLists(this);
    }
    if (ZTreeGroup* tree = ContainerParent(this, StaticChild))
        tree->RemoveStaticChildTreeGroup(child);
}

unsigned short ZTreeGroup::GetStaticChildTreeGroupList(ZTreeGroup*** list) const
{
    *list = 0;
    if (!m_lists)
        return 0;
    *list = m_lists->staticList;
    return m_lists->staticCount;
}

void ZTreeGroup::AddDynamicChildTreeGroup(ZTreeGroup* child)
{
    if (!m_lists)
    {
        if (!g_pChildTreeGroupsList)
            g_pChildTreeGroupsList = new LINKREFTAB(1, sizeof(TreeGroupLists) / sizeof(unsigned int) - 1);
        AllocateLists(m_lists);
    }
    m_lists->dynamicList[m_lists->dynamicCount] = child;
    ++m_lists->dynamicCount;
    if (ZTreeGroup* tree = ContainerParent(this, DynamicChild))
        tree->AddDynamicChildTreeGroup(child);
}

void ZTreeGroup::RemoveDynamicChildTreeGroup(ZTreeGroup* child)
{
    unsigned int i = FindChild(m_lists->dynamicList, m_lists->dynamicCount, child);
    --m_lists->dynamicCount;
    if (m_lists->dynamicCount)
        m_lists->dynamicList[i] = m_lists->dynamicList[m_lists->dynamicCount];
    else if (!m_lists->staticCount)
    {
        FreeLists(this);
    }
    if (ZTreeGroup* tree = ContainerParent(this, DynamicChild))
        tree->RemoveDynamicChildTreeGroup(child);
}

unsigned short ZTreeGroup::GetDynamicChildTreeGroupList(ZTreeGroup*** list) const
{
    *list = 0;
    if (!m_lists)
        return 0;
    *list = m_lists->dynamicList;
    return m_lists->dynamicCount;
}

bool __fastcall CalcColiLort(SExtendedImpactInfo* impact, ZBaseGeom* geom,
    const float* position, const float* vector, unsigned int mask, unsigned int typeMask, bool bothSides)
{
    float point[3], direction[3];
    vcpy(point, position);
    vcpy(direction, vector);
    geom->GetLocalPoint(point);
    geom->GetLocalVect(direction);
    float t;
    if (!TestLineBounds(geom, point, direction, t) || !(t < impact->fPercent))
        return false;

    if (geom->GetType() & GeomType::Group)
    {
        bool hit = false;
        ZGROUP* group = static_cast<ZGROUP*>(geom->GetGeom());
        for (ZBaseGeom* child = group->m_first; child; child = child->Next)
        {
            if (IsCollisionChild(child))
                hit |= CalcColiLort(impact, child, position, vector, mask, typeMask, bothSides);
        }
        return hit;
    }
    if (!(geom->Control() & mask) || !(geom->GetType() & typeMask))
        return false;
    return TestLineGeometry(impact, geom, point, direction, mask, bothSides);
}

bool ZTreeGroup::ChkLineColi(COLI* coli, eGlobalTreeType type, int mask, int typeMask,
    bool first, bool second) const
{
    if (!m_pBaseGeom->Active())
        return false;
    SExtendedImpactInfo impact;
    impact.fPercent = coli->t;
    impact.m_BoneId = 0;
    if (!g_pSysInterface->m_renderer->m_collision->CalcLineColi(
            &impact, type, coli->lp, coli->ln, coli->m_bBothSides, mask, first, second))
        return false;

    unsigned int& boneId = coli->m_BoneId;
    coli->ColiRef = g_pSysInterface->m_engine->GeomPtrToRef(impact.pBaseGeom);
    coli->t = impact.fPercent;
    coli->m_HitCache = impact.m_HitCache;
    boneId = impact.m_BoneId;
    vcpy(coli->cp, impact.vPosition);
    vcpy(coli->vP1, impact.vP1);
    vcpy(coli->vP2, impact.vP2);
    vcpy(coli->vP3, impact.vP3);
    return true;
}

bool ZTreeGroup::CheckDynamicLineColi(eGlobalTreeType, float*, float*, bool, int, int) const
{
    return false;
}

bool ZTreeGroup::CalcDynamicLineColiRecur(SExtendedImpactInfo* impact, eGlobalTreeType type,
    float* position, float* vector, bool bothSides, int mask, int typeMask) const
{
    if (!m_pBaseGeom->Active())
        return false;
    bool hit = false;
    CQuadtree* tree = GetDynamicTreePtr();
    if (tree)
    {
        float point[3], direction[3], end[3];
        vcpy(point, position);
        vcpy(direction, vector);
        GetLocalPoint(point);
        GetLocalVect(direction);
        vadd(end, point, direction);
        ZBaseGeom* geoms[2048];
        STreeGetRightType query;
        query.Init(geoms, geoms + 2048, mask);
        tree->CheckLinesegment(&query, point, end);
        for (unsigned int i = 0; i != query.lNrGeomsInList; ++i)
        {
            ZBaseGeom* geom = geoms[i];
            hit |= CalcColiLort(impact, geom, position, vector, mask, typeMask, bothSides);
        }
    }
    if (m_lists)
    {
        for (int j = 0; j != m_lists->dynamicCount; ++j)
            hit |= m_lists->dynamicList[j]->CalcDynamicLineColiRecur(
                impact, type, position, vector, bothSides, mask, typeMask);
    }
    return hit;
}

bool ZTreeGroup::CalcDynamicLineColi(SExtendedImpactInfo* impact, eGlobalTreeType type,
    float* position, float* vector, bool bothSides, int mask, int typeMask) const
{
    if (!m_pBaseGeom->Active())
        return false;
    CQuadtree* tree = GetDynamicTreePtr();
    if (!tree)
        return false;
    bool hit = false;
    ZBaseGeom* geoms[2048];
    STreeGetRightType query;
    query.Init(geoms, geoms + 2048, mask);
    float end[3];
    vadd(end, position, vector);
    tree->CheckLinesegment(&query, position, end);
    for (unsigned int i = 0; i != query.lNrGeomsInList; ++i)
    {
        ZBaseGeom* geom = geoms[i];
        hit |= CalcColiLort(impact, geom, position, vector, mask, typeMask, bothSides);
    }
    return hit;
}

CQuadtree* ZTreeGroup::GetDynamicTreePtr() const
{
    return m_dynamicTree;
}

// Both callbacks are identity functions, folded together in the EXE.
unsigned int __fastcall RemapGeomIDSave(unsigned int id)
{
    return id;
}

unsigned int __fastcall RemapGeomIDLoad(unsigned int id)
{
    return id;
}

// Provisional .OCT layout. Empty slots omit scale and origin.
namespace BoundTreeRecord
{
    enum
    {
        EmptySize = 16,
        Padding = EmptySize - sizeof(int),
        HeaderSize = EmptySize + sizeof(float) + sizeof(V3)
    };
}

unsigned int ZTreeGroup::SaveBoundTrees(CHUNK* chunk, unsigned int offset)
{
    m_treeOffset = offset;
    for (int i = 0; i != GT_SIZE; ++i)
    {
        if (m_globalTrees[i])
        {
            int size;
            void* data = m_globalTrees[i]->Compile(size);
            ZOctreeCompiled tree;
            tree.Init(data);
            tree.RemapObjects(RemapGeomIDSave);
            chunk->Add(&size, sizeof(size));
            float scale = m_globalTrees[i]->GetScale();
            V3 origin;
            m_globalTrees[i]->GetOrigin(origin);
            chunk->Add(&scale, sizeof(scale));
            chunk->Add(origin, sizeof(origin));
            unsigned int padding[4] = {0, 0, 0, 0};
            chunk->Add(padding, BoundTreeRecord::Padding);
            chunk->Add(data, size);
            chunk->Add(padding, Padding16(size));
            ::operator delete(data);
            offset += BoundTreeRecord::HeaderSize + size + Padding16(size);
        }
        else
        {
            int zero = 0;
            chunk->Add(&zero, sizeof(zero));
            unsigned int padding[4] = {0, 0, 0, 0};
            chunk->Add(padding, BoundTreeRecord::Padding);
            offset += BoundTreeRecord::EmptySize;
        }
    }
    return offset;
}

char* ZTreeGroup::LoadBoundTrees(char* data)
{
    FreeGlobalBounds();
    for (int i = 0; i != GT_SIZE; ++i)
    {
        int size = *reinterpret_cast<int*>(data);
        data += sizeof(size);
        if (size)
        {
            float scale = *reinterpret_cast<float*>(data);
            data += sizeof(scale);
            V3 origin;
            vcpy(origin, reinterpret_cast<float*>(data));
            data += sizeof(origin) + BoundTreeRecord::Padding;
            ZOctreeCompiled* tree = new ZOctreeCompiled;
            tree->Init(data);
            tree->SetScale(scale);
            tree->SetOrigin(origin);
            m_globalTrees[i] = tree;
            data += Align16(size);
            tree->RemapObjects(RemapGeomIDLoad);
        }
        else
        {
            m_globalTrees[i] = 0;
            data += BoundTreeRecord::Padding;
        }
    }
    return data;
}

void ZTreeGroup::MakeStaticContainer(bool enable)
{
    if (m_staticContainer != enable)
    {
        if (enable)
        {
            m_staticContainer = true;
            if (ZTreeGroup* tree = ContainerParent(this))
            {
                tree->AddStaticChildTreeGroup(this);
                TransferChildren(this, tree, StaticChild, false);
            }
        }
        else
        {
            FreeGlobalBounds();
            m_staticContainer = false;
            if (ZTreeGroup* tree = ContainerParent(this))
            {
                tree->RemoveStaticChildTreeGroup(this);
                TransferChildren(this, tree, StaticChild, true);
            }
        }
    }
}

void ZTreeGroup::MakeDynamicContainer(bool enable)
{
    if (this == g_pSysInterface->m_engine->m_pRoot &&
        m_dynamicContainer != enable)
    {
        if (enable)
        {
            m_dynamicContainer = true;
            if (ZTreeGroup* tree = ContainerParent(this))
            {
                tree->AddDynamicChildTreeGroup(this);
                TransferChildren(this, tree, DynamicChild, false);
            }
        }
        else
        {
            m_dynamicContainer = false;
            FreeDynamicTrees();
            if (ZTreeGroup* tree = ContainerParent(this))
            {
                tree->RemoveDynamicChildTreeGroup(this);
                TransferChildren(this, tree, DynamicChild, true);
            }
        }
    }
}

bool ZTreeGroup::IsStaticContainer() const
{
    return m_staticContainer;
}

bool ZTreeGroup::IsDynamicContainer() const
{
    return m_dynamicContainer;
}

bool ZTreeGroup::IsPrivate() const
{
    return m_private;
}

void ZTreeGroup::CreateDynamicTrees()
{
    m_dynamicTree = new CQuadtree(10240);
    float origin[3];
    float size = GetOriginAndSize(origin);
    if (size < 1000.0f)
        size = 1000.0f;
    m_dynamicTree->SetOrigin(origin);
    m_dynamicTree->SetScale(32000.0f / size);
    AttachDynamicGeoms(m_pBaseGeom);
    if (m_lists)
        for (unsigned int i = 0; i != m_lists->dynamicCount; ++i)
            m_lists->dynamicList[i]->CreateDynamicTrees();
}

static inline void DynamicBounds(ZTreeGroup* group, ZBaseGeom* geom,
    float* low, float* high)
{
    float mat[9], center[3], size[3];
    mreset(mat);
    geom->GetCen(center);
    geom->GetRootMatPos(mat, center);
    geom->GetSize(size);
    REH2_PROJECT_LOCAL_BOX(group, mat, center, size);
    low[0] = center[0] - size[0];
    low[1] = center[1] - size[1];
    low[2] = center[2] - size[2];
    high[0] = center[0] + size[0];
    high[1] = center[1] + size[1];
    high[2] = center[2] + size[2];
}

CQuadtreeObj* ZTreeGroup::AddDynamicGeom(ZBaseGeom* geom)
{
    CQuadtree* tree = GetDynamicTreePtr();
    if (!tree)
        return 0;
    float low[3], high[3];
    DynamicBounds(this, geom, low, high);
    return tree->AddMinMax(low, high, g_pSysInterface->m_engine->GeomPtrToRef(geom));
}

void ZTreeGroup::MoveDynamicGeom(ZBaseGeom* geom)
{
    if (geom->m_pDynId)
    {
        CQuadtree* tree = GetDynamicTreePtr();
        float low[3], high[3];
        DynamicBounds(this, geom, low, high);
        tree->Move(geom->m_pDynId, low, high);
    }
}

void ZTreeGroup::RemoveDynamicGeom(ZBaseGeom* geom)
{
    if (geom->m_pDynId)
    {
        CQuadtree* tree = GetDynamicTreePtr();
        tree->Delete(geom->m_pDynId);
    }
}

unsigned int ZTreeGroup::GetStaticGeomsInBound(ZBaseGeom** out, ZBaseGeom** end, eGlobalTreeType type,
    const float* matrix, const float* center, const float* size, unsigned int mask, bool filter) const
{
    ZOctree* tree = GetGlobalTreePtr(type);
    if (!tree)
        return 0;

    SGeomBoundCubeChk query;
    query.GeomConOn = mask;
    query.pGeomListEnd = end;
    query.lNrGeomsInList = 0;
    query.pChkFunc = GeomBoundCubeChk;
    query.pGeomList = out;
    float extent[3], low[3], high[3];
    TreeQueryBounds(extent, low, high, matrix, center, size);
    tree->CheckCube(&query, low, high);
    if (filter && query.lNrGeomsInList)
    {
        float m[9], p[3];
        vcpy(p, center);
        mcpy(m, matrix);
        GetRootMatPos(m, p);
        query.lNrGeomsInList = FilterGeometryBounds(out, query.lNrGeomsInList, m, p, size);
    }
    return query.lNrGeomsInList;
}

void ZTreeGroup::InitGlobalBounds()
{
    for (int i = 0; i != GT_SIZE; ++i)
        m_globalTrees[i] = 0;
}

void ZTreeGroup::FreeGlobalBounds()
{
    for (int i = 0; i != GT_SIZE; ++i)
    {
        if (m_globalTrees[i])
        {
            delete m_globalTrees[i];
            m_globalTrees[i] = 0;
        }
    }
}

void ZTreeGroup::FreeDynamicTrees()
{
    if (m_dynamicTree)
    {
        delete m_dynamicTree;
        m_dynamicTree = 0;
    }
}

// RecurGetNext advances geom through its address. Preserve each read.
static inline void ReadTreeBox(const ZBaseGeom* const& geom, float* matrix, float* center, float* extent)
{
    REH2_READ_GEOM_BOX(geom, center, extent);
    mreset(matrix);
    geom->GetRootMatPos(matrix, center);
}

static inline void ExtendLocalBounds(ZTreeGroup* group, float* low, float* high,
    float* matrix, float* center, float* extent)
{
    REH2_PROJECT_LOCAL_BOX(group, matrix, center, extent);
    float boxLow[3], boxHigh[3];
    REH2_BOUNDS_FROM_CENTER(boxLow, boxHigh, center, extent);
    vmin(low, boxLow);
    vmax(high, boxHigh);
}

float ZTreeGroup::GetOriginAndSize(float* origin)
{
    float size[3], center[3], extent[3], low[3], high[3], padding[3];
    float matrix[9];
    REH2_READ_GEOM_BOX(m_pBaseGeom, origin, size);
    REH2_BOUNDS_FROM_CENTER(low, high, origin, size);
    const ZBaseGeom* geom = m_pBaseGeom;
    while (geom)
    {
        if (geom->GetType() & GeomType::Light)
        {
            ReadTreeBox(geom, matrix, center, extent);
            ExtendLocalBounds(this, low, high, matrix, center, extent);
        }
        if (geom->Control() & BaseGeomControl::ExpandTreeBounds)
        {
            ReadTreeBox(geom, matrix, center, extent);
            if (ZGEOM* child = geom->GetGeom())
                child->ExpandBounds(matrix, center, extent, 0);
            ExtendLocalBounds(this, low, high, matrix, center, extent);
        }
        RecurGetNext(&geom);
    }
    vset(padding, 0.1f, 0.1f, 0.1f);
    vsub(low, padding);
    vadd(high, padding);
    HalfExtents(size, high, low);
    vadd(origin, low, size);
    float result;
    REH2_LARGEST_EXTENT(result, size);
    return result;
}

void ZTreeGroup::RemoveGlobalBound(eGlobalTreeType type, ZBaseGeom*, COctreeObj* object)
{
    m_globalTrees[type]->Delete(object, false);
}

void ZTreeGroup::MoveGlobalBound(eGlobalTreeType type, ZBaseGeom*, COctreeObj* object,
    float* low, float* high)
{
    m_globalTrees[type]->Move(object, low, high);
}

ZOctree* ZTreeGroup::GetGlobalTreePtr(eGlobalTreeType type) const
{
    return m_globalTrees[type];
}

static inline void VisitDynamic(ZTreeGroup* tree, ZBaseGeom* geom, bool attach)
{
    if (geom->GetType() & GeomType::Group)
    {
        ZGROUP* group = static_cast<ZGROUP*>(geom->GetGeom());
        if (geom->IsDerivedFrom(ZTreeGroup::TypeID))
        {
            ZTreeGroup* child = static_cast<ZTreeGroup*>(group);
            if (child->IsPrivate() || (child->IsDynamicContainer() && geom != tree->m_pBaseGeom))
                return;
        }
        for (ZBaseGeom* p = group->m_first; p; p = p->Next)
        {
            if (attach)
                tree->AttachDynamicGeoms(p);
            else
                tree->DetachDynamicGeoms(p);
        }
    }
    if (geom != tree->m_pBaseGeom && (!attach || geom->Active()) && (geom->Control() & BaseGeomControl::Dynamic))
    {
        if (attach)
            geom->AttachToDynamicContainer();
        else
            geom->DetachFromDynamicContainer(0);
    }
}

void ZTreeGroup::AttachDynamicGeoms(ZBaseGeom* geom)
{
    VisitDynamic(this, geom, true);
}

void ZTreeGroup::DetachDynamicGeoms(ZBaseGeom* geom)
{
    VisitDynamic(this, geom, false);
}

static inline void VisitGroups(ZTreeGroup* owner, ZBaseGeom* geom, bool attach)
{
    if (geom->GetType() & GeomType::Group)
    {
        ZTreeGroup* tree = owner->m_pBaseGeom->GetTreeGroup();
        if (tree)
        {
            if (geom->IsDerivedFrom(ZTreeGroup::TypeID))
            {
                ZTreeGroup* child = static_cast<ZTreeGroup*>(geom->GetGeom());
                if (!child->IsPrivate())
                {
                    if (attach)
                        tree->AddChildTreeGroup(child);
                    else
                        tree->RemoveChildTreeGroup(child);
                }
            }
            else
            {
                for (ZBaseGeom* p = static_cast<ZGROUP*>(geom->GetGeom())->m_first;
                     ForGroupsCheck(p); p = p->Next)
                {
                    if (attach)
                        owner->AttachTreeGroupChilds(p);
                    else
                        owner->DetachTreeGroupChilds(p);
                }
            }
        }
    }
}

void ZTreeGroup::AttachTreeGroupChilds(ZBaseGeom* geom)
{
    VisitGroups(this, geom, true);
}

void ZTreeGroup::DetachTreeGroupChilds(ZBaseGeom* geom)
{
    VisitGroups(this, geom, false);
}

void ZTreeGroup::AddZGEOMBoxLst(eGlobalTreeType type, REFTAB* list, const float* matrix,
    const float* position, const float* size, int mask, int, bool dynamic) const
{
    // Both targets query the current count and discard the result.
    list->Count();
    float rootMatrix[9], rootPosition[3];
    mcpy(rootMatrix, matrix);
    vcpy(rootPosition, position);
    GetRootMatPos(rootMatrix, rootPosition);

    ZBaseGeom* geoms[2048];
    unsigned int count = g_pSysInterface->m_renderer->m_collision->GetGeomsInBox(
        geoms, geoms + 2048, type, rootMatrix, rootPosition, size, mask, true, dynamic, true);
    for (unsigned int i = 0; i != count; ++i)
        list->Add(g_pSysInterface->m_engine->GeomPtrToRef(geoms[i]));
}

char* ZTreeGroupParameters =
    "bool DynamicContainer=false;"
    "bool StaticContainer=true;"
    "bool Private=false;";
