#include "engine/system/module_delete.h"
#include "zcollisionbase.h"
#include "engine/system/uprintf.h"
#include "engine/zstdlib/octreecompiled.h"
#include "engine/zstdlib/chunk.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zgate.h"
#include "engine/zstdlib/reftab.h"
#include <string.h>
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/zstdlib/treecommon_inline.h"
#include "engine/drawing/zcollisionbase_inline.h"
#include "engine/zstdlib/zbasegeom_roomlist.h"
#include "engine/system/sysmemnew.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/extpolymath.h"
#include "zprimcontrolbase.h"
#include "prims.h"
#include "renderbasedll.h"
#include "zbonemodifybase.h"
#include "engine/zstdlib/quadtree.h"
#include "engine/geomsextend/zlnkobj.h"

// Provisional query record shared by both GetRoomsLst overloads.
struct RoomQuery : SRecurseInfoCompiled
{
    char* treeData;
    ZROOM** begin;
    ZROOM** end;
    int count;
    M33 matrix;
    V3 center, size, extent;

    void Init(ZROOM** first, ZROOM** last, ZOctreeCompiled* tree, pChkFunction* callback)
    {
        treeData = static_cast<char*>(tree->GetTreeDataPtr());
        begin = first;
        end = last;
        count = 0;
        pChkFunc = callback;
    }

    // The caller clears the original list even if traversal changes begin.
    void ClearMarks(ZROOM** rooms) const
    {
        for (int i = 0; i != count; ++i)
            rooms[i]->SetRoomControl(0, ZROOM::InRoomQuery);
    }

    bool AddRoom(ZROOM* room)
    {
        if (end <= begin + count)
            return false;
        room->SetRoomControl(ZROOM::InRoomQuery, 0);
        begin[count++] = room;
        return true;
    }
};

// Compiled room trees store byte offsets from the header in CObjectInfo::iID.
static inline SRoomTreeBox* RoomBoxAt(char* tree, unsigned int offset)
{
    return reinterpret_cast<SRoomTreeBox*>(tree + offset);
}

static inline ZBaseGeom* RoomBound(const SRoomTreeBox* box)
{
    if (!box->m_rZBound)
        return 0;
    return g_pSysInterface->m_engine->GeomRefToBasePtr(box->m_rZBound);
}

// Keep the three early-out comparisons in each callback. Tests with
// unordered components retain the original strict comparisons.
#define OUTSIDE_ROOM_BOX(delta, extent) \
    ((extent)[0] < fast_fabs((delta)[0]) || \
     (extent)[1] < fast_fabs((delta)[1]) || \
     (extent)[2] < fast_fabs((delta)[2]))

static inline ZROOM* FindQueryRoom(const SRoomTreeBox* box)
{
    ZROOM* room = static_cast<ZROOM*>(g_pSysInterface->m_engine->GeomRefToPtr(box->m_rRoom));
    if (room->RoomControl() & ZROOM::InRoomQuery)
        return 0;
    return room;
}

static bool __fastcall InnerRoomFuncPoint(unsigned int offset, SOctreeChk* check)
{
    RoomQuery* query = static_cast<RoomQuery*>(check);
    SRoomTreeBox* box = RoomBoxAt(query->treeData, offset);
    ZROOM* room = FindQueryRoom(box);
    if (!room)
        return false;

    float delta[3];
    vsub(delta, query->center, box->m_vCen);
    if (!box->m_lMatIsAxisAligned)
        vmtmul(delta, box->m_mMat);
    if (OUTSIDE_ROOM_BOX(delta, box->m_vSize))
        return false;

    ZBaseGeom* bound = RoomBound(box);
    if (bound)
    {
        float point[3];
        vsub(point, query->center, box->m_vPos);
        vmtmul(point, box->m_mMat);
        unsigned int prim = bound->Prim();
        if (!g_pSysInterface->m_renderer->m_frame->CheckPointInsidePrim(
                prim, point, 0.0f))
            return false;
    }
    return query->AddRoom(room);
}

static bool __fastcall InnerRoomFuncBox(unsigned int offset, SOctreeChk* check)
{
    RoomQuery* query = static_cast<RoomQuery*>(check);
    SRoomTreeBox* box = RoomBoxAt(query->treeData, offset);
    ZROOM* room = FindQueryRoom(box);
    if (!room)
        return false;

    if (box->m_lMatIsAxisAligned)
    {
        float delta[3], extent[3];
        vsub(delta, query->center, box->m_vCen);
        vadd(extent, query->extent, box->m_vSize);
        if (OUTSIDE_ROOM_BOX(delta, extent))
            return false;
    }
    else if (!rectBoxColi(query->matrix, query->center, query->size,
                          box->m_mMat, box->m_vCen, box->m_vSize))
        return false;

    ZBaseGeom* bound = RoomBound(box);
    if (bound)
    {
        float center[3], matrix[9];
        vsub(center, query->center, box->m_vCen);
        vmtmul(center, box->m_mMat);
        mmtmul(matrix, query->matrix, box->m_mMat);
        unsigned int prim = bound->Prim();
        if (!g_pSysInterface->m_renderer->m_frame->CheckBoxInsidePrim(
                prim, matrix, center, query->size))
            return false;
    }
    return query->AddRoom(room);
}

bool __fastcall TreeGetDynamicCallBack(unsigned int reference, SOctreeChk* query);

// PS2 identifies the dynamic query and its constructor. The common
// prefix matches STreeGetRightType. Inheritance remains provisional.
struct STreeGetDynamic : STreeGetRightType
{
    eGlobalTreeType type;
    ZROOM* room;
    ZBaseGeom* marked[1024];
    unsigned int markedCount;

    STreeGetDynamic()
    {
        pChkFunc = TreeGetDynamicCallBack;
        lNrGeomsInList = 0;
        lGeomConMask = 0;
        type = GT_None;
        room = 0;
        markedCount = 0;
    }

    void Init(ZBaseGeom** begin, ZBaseGeom** end, unsigned int mask, eGlobalTreeType tree)
    {
        pGeomList = begin;
        pGeomListEnd = end;
        lGeomConMask = mask;
        type = tree;
    }

    unsigned int FilteredCount(ZBaseGeom** out, const float* matrix, const float* center,
        const float* size, bool filter)
    {
        if (filter && lNrGeomsInList)
            lNrGeomsInList = FilterGeometryBounds(out, lNrGeomsInList, matrix, center, size);
        return lNrGeomsInList;
    }

    void ClearMarks()
    {
        for (unsigned int i = 0; i != markedCount; ++i)
            marked[i]->SetControl(0, BaseGeomControl::TraversalMarker);
        markedCount = 0;
    }
};

inline bool __fastcall TreeGetDynamicCallBackRecur(STreeGetDynamic* collector, ZBaseGeom* node)
{
    if ((collector->lGeomConMask & node->Control()) == 0)
    {
        return false;
    }
    if (node->Control() & BaseGeomControl::InactiveOrHidden)
    {
        return false;
    }
    bool collected = false;
    if (node->GetBoundTreeType() == collector->type)
    {
        collected = AppendTreeGeom(collector, node);
    }
    if (node->GetType() & GeomType::Group)
    {
        for (ZBaseGeom* child = static_cast<ZGROUP*>(node->GetGeom())->m_first; child; child = child->Next)
        {
            collected = collected | TreeGetDynamicCallBackRecur(collector, child);
        }
    }
    return collected;
}

bool __fastcall TreeGetDynamicCallBack(unsigned int reference, SOctreeChk* query)
{
    STreeGetDynamic* collector = static_cast<STreeGetDynamic*>(query);
    ZBaseGeom* node = g_pSysInterface->m_engine->GeomRefToBasePtr(reference);
    if (!node)
        return false;
    if (node->Control() & BaseGeomControl::TraversalMarker)
        return false;
    if (collector->room)
    {
        SBaseGeomRoomList* rooms = node->GetRoomList();
        if (!rooms || !rooms->Exists(collector->room))
            return false;
    }
    if (collector->markedCount < 1024)
    {
        node->SetControl(BaseGeomControl::TraversalMarker, 0);
        collector->marked[collector->markedCount++] = node;
    }
    else
        REH2_UPRINTF("ERROR: too many dynamic basegeoms to mark for dynamic box check list!");
    return TreeGetDynamicCallBackRecur(collector, node);
}

ZCollisionBase::ZCollisionBase(bool)
{
    m_pack = 0;
    m_unknown_00a6 = 0;
    m_subStripCount = 0;
    m_subStrips = 0;
    m_loaded = false;
    m_collision = 0;
    m_inside = 0;
}

ZCollisionBase::~ZCollisionBase()
{
}

void* ZCollisionBase::GetCollisionPack()
{
    return m_pack;
}

static inline void FreeRoomTree(ZOctreeCompiled*& tree)
{
    if (tree)
    {
        delete tree;
        tree = 0;
    }
}

void ZCollisionBase::FreeSceneMemory()
{
    FreeRoomTree(m_collision);
    FreeRoomTree(m_inside);
}

void ZCollisionBase::InstallCollisionBuffer(char* buffer, int size)
{
    if (size != -1)
    {
        m_collision = new ZOctreeCompiled;
        m_collision->Init(buffer);
    }
}

void ZCollisionBase::InstallInsideBuffer(char* buffer, int size)
{
    if (size != -1)
    {
        m_inside = new ZOctreeCompiled;
        m_inside->Init(buffer);
    }
}

void ZCollisionBase::SaveUniqueSubStripInfo(CHUNK* chunk)
{
    chunk->Add(m_subStrips, m_subStripCount * sizeof(SUniqueSubStripInfo));
}

void ZCollisionBase::LoadUniqueSubStripInfo(char* data, unsigned int size)
{
    m_subStripCount = size / sizeof(SUniqueSubStripInfo);
    m_subStrips = reinterpret_cast<SUniqueSubStripInfo*>(data);
    m_loaded = true;
}

inline ZOctreeCompiled* SPrimStrips::PackedTree(char* base) const
{
    return reinterpret_cast<ZOctreeCompiled*>(base + (lColiId & ~1u));
}

inline ZOctreeCompiled* SPrimStrips::CollisionTree(char* base) const
{
    ZOctreeCompiled* tree = reinterpret_cast<ZOctreeCompiled*>(lColiId);
    if (lColiId & 1)
        tree = PackedTree(base);
    return tree;
}

inline ZOctreeCompiled* SPrimStrips::CollisionTree() const
{
    if (lColiId & 1)
        return PackedTree(static_cast<char*>(g_pSysInterface->m_engine->m_pPackedTreeData));
    return reinterpret_cast<ZOctreeCompiled*>(lColiId);
}

bool __fastcall CalcStripLineCallBack(unsigned int offset, SOctreeChk* check);

inline void SStripLineChk::Init(SExtendedImpactInfo* impact, SUniqueSubStripInfo* strips,
    bool bothSides, unsigned int mask)
{
    pChkFunc = CalcStripLineCallBack;
    pUniqueSubStripInfo = reinterpret_cast<char*>(strips);
    pImpact = impact;
    bBothSides = bothSides;
    ColiMask = mask;
}

bool __fastcall CalcRoomLineCallBack(unsigned int offset, SOctreeChk* check)
{
    SRoomLineChk* query = static_cast<SRoomLineChk*>(check);
    SRoomTreeBox* box = RoomBoxAt(query->m_pRoomTreePtr, offset);
    ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(box->m_rRoom);
    if (!geom || (geom->Control() & BaseGeomControl::InactiveOrHidden))
        return false;
    ZROOM* room = static_cast<ZROOM*>(geom->GetGeom());
    if (room->RoomControl() & ZROOM::InRoomQuery)
        return false;

    if (query->m_lCurWorkRoom == 16)
        query->m_bWorkRoomsWrapAround = true;
    query->m_lCurWorkRoom &= 15;
    if (query->m_bWorkRoomsWrapAround)
        query->m_pWorkRoomList[query->m_lCurWorkRoom]->SetRoomControl(0, ZROOM::InRoomQuery);
    query->m_pWorkRoomList[query->m_lCurWorkRoom++] = room;
    room->SetRoomControl(ZROOM::InRoomQuery, 0);
    ZOctree* tree = room->GetGlobalTreePtr(static_cast<eGlobalTreeType>(query->eGTT));
    if (tree)
    {
        float start[3], end[3];
        vcpy(start, query->vStart);
        vcpy(end, query->vVect);
        geom->GetLocalPointVect(start, end);
        vadd(end, start);
        if (tree->CheckLinesegment(query->pGeomLineChk, start, end))
        {
            query->fResT = query->pGeomLineChk->fResT;
            return true;
        }
    }
    return false;
}

bool __fastcall CalcGeomLineCallBack(unsigned int ref, SOctreeChk* check)
{
    SGeomLineChk* query = static_cast<SGeomLineChk*>(check);
    ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    if (!geom || (geom->Control() & BaseGeomControl::InactiveOrHidden) || !(geom->Control() & query->GeomConMask))
        return false;
    unsigned int handle = geom->Prim();
    if (!handle)
        return false;
    SPrimStrips* prim = static_cast<SPrimStrips*>(
        g_pSysInterface->m_renderer->m_frame->GetPrimData(handle));
    if (prim->lType != SPrimHeader::Strip)
        return false;
    ZOctreeCompiled* tree = prim->CollisionTree();
    float start[3], end[3];
    vcpy(start, query->vStart);
    vcpy(end, query->vVect);
    geom->GetLocalPointVect(start, end);
    if (tree)
    {
        vcpy(query->pStripLineChk->vStart, start);
        vcpy(query->pStripLineChk->vVect, end);
        vadd(end, start);
        if (tree->CheckLinesegment(query->pStripLineChk, start, end))
        {
            query->pStripLineChk->pImpact->pBaseGeom = geom;
            query->fResT = query->pStripLineChk->fResT;
            return true;
        }
    }
    else if (geom->Control() & BaseGeomControl::HasGate)
    {
        if (g_pSysInterface->m_renderer->m_collision->CalcLineCollision(
            query->pStripLineChk->pImpact, handle, start, end, query->pStripLineChk->bBothSides,
            query->GeomConMask))
        {
            query->pStripLineChk->pImpact->pBaseGeom = geom;
            query->fResT = query->pStripLineChk->pImpact->fPercent;
            return true;
        }
    }
    return false;
}

static inline const SUniqueSubStripInfo* SubStripAt(const char* table, unsigned int offset)
{
    return reinterpret_cast<const SUniqueSubStripInfo*>(table + offset);
}

bool __fastcall CalcStripLineCallBack(unsigned int offset, SOctreeChk* check)
{
    SStripLineChk* query = static_cast<SStripLineChk*>(check);
    const SUniqueSubStripInfo* strip = SubStripAt(query->pUniqueSubStripInfo, offset);
    if (g_pSysInterface->m_renderer->m_collision->CalcLineCollision(
        query->pImpact, strip, query->vStart, query->vVect, query->bBothSides, query->ColiMask))
    {
        query->fResT = query->pImpact->fPercent;
        return true;
    }
    return false;
}

bool ZCollisionBase::CalcColiLort(SExtendedImpactInfo* impact, ZBaseGeom* geom, eGlobalTreeType type,
    const float* position, const float* vector, unsigned int mask, bool bothSides) const
{
    float point[3], direction[3];
    vcpy(point, position);
    vcpy(direction, vector);
    geom->GetLocalPointVect(point, direction);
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
                hit |= CalcColiLort(impact, child, type, position, vector, mask, bothSides);
        }
        return hit;
    }
    if (!(geom->Control() & mask) || geom->GetBoundTreeType() != type)
        return false;
    return TestLineGeometry(impact, geom, point, direction, mask, bothSides);
}

bool ZCollisionBase::CalcDynamicLineCollision(SExtendedImpactInfo* impact, const ZTreeGroup* group,
    eGlobalTreeType type, float* position, float* vector, bool bothSides, int mask) const
{
    if (!group->m_pBaseGeom->Active())
        return false;
    CQuadtree* tree = group->GetDynamicTreePtr();
    if (!tree)
        return false;

    STreeGetRightType query;
    query.Init(m_dynamicGeoms, m_dynamicGeoms + 2048, mask);
    float end[3];
    vadd(end, position, vector);
    tree->CheckLinesegment(&query, position, end);
    bool hit = false;
    for (unsigned int i = 0; i != query.lNrGeomsInList; ++i)
    {
        ZBaseGeom* geom = m_dynamicGeoms[i];
        hit |= CalcColiLort(impact, geom, type, position, vector, mask, bothSides);
    }

    if (hit && impact->m_BoneId && impact->pBaseGeom->IsDerivedFrom(ZLNKOBJ::TypeID))
    {
        ZLNKOBJ* link = static_cast<ZLNKOBJ*>(impact->pBaseGeom->GetGeom());
        ZBoneModifyBase* modifier = link->GetBoneModifier();
        if (modifier)
        {
            float matrix[9], point[3];
            modifier->GetBoneMatPos(matrix, point, impact->m_BoneId, link);
            vsub(point, impact->vPosition);
            createmat(matrix, point, 0);
            vcpy(impact->vP1, impact->vPosition);
            vadd(impact->vP2, impact->vPosition, matrix + 6);
            vadd(impact->vP3, impact->vPosition, matrix + 6);
            vadd(impact->vP3, matrix + 3);
        }
        else
        {
            vset(impact->vP1, 0.0f, 0.0f, 0.0f);
            vset(impact->vP2, 1.0f, 0.0f, 0.0f);
            vset(impact->vP3, 1.0f, 1.0f, 0.0f);
        }
    }
    return hit;
}

bool ZCollisionBase::CalcLineCollision(SExtendedImpactInfo* impact, ZBaseGeom* geom,
    float* position, float* direction, bool bothSides, unsigned int mask) const
{
    if (!geom->Prim())
        return false;
    SPrimStrips* prim = static_cast<SPrimStrips*>(
        g_pSysInterface->m_renderer->m_frame->GetPrimData(geom->Prim()));
    if (prim->lType != SPrimHeader::Strip)
        return false;

    ZOctreeCompiled* tree = prim->CollisionTree();
    if (tree)
    {
        SStripLineChk query(impact);
        query.Init(impact, m_subStrips, bothSides, mask);
        vcpy(query.vStart, position);
        vcpy(query.vVect, direction);
        float end[3];
        vadd(end, position, direction);
        if (tree->CheckLinesegment(&query, position, end))
        {
            impact->pBaseGeom = geom;
            return true;
        }
    }
    else
    {
        // Both builds still format the name when the primitive has no tree.
        (char*)geom->CalcTotalName(true);
    }
    return false;
}

// Provisional OCT record. Both platforms construct the tree in place.
// The final word is 28 in the scene files and is skipped by both loaders.
struct CollisionTreeHeader
{
    unsigned int size;
    ZOctreeCompiled tree;
    unsigned int unknown_001c;
};

char* ZCollisionBase::LoadInternColiTree(char* data)
{
    CollisionTreeHeader* header = reinterpret_cast<CollisionTreeHeader*>(data);
    unsigned int size = header->size;
    ZOctreeCompiled* tree = &header->tree;
    ConstructorCall(tree);
    tree->Init(header + 1);
    return data + size;
}

ZCollisionBox* ZCollisionBase::LockCollisionBox(char* buffer, unsigned int size)
{
    m_box.Lock();
    m_box.SetMemBuffer(buffer, size);
    m_box.m_lNrStrips = 0;
    return &m_box;
}

void ZCollisionBase::UnlockCollisionBox(ZCollisionBox*)
{
    m_box.Unlock();
}

// Provisional name for the state shared by GetStripsInsideBox and its callback.
struct StripBoxQuery : SRecurseInfoCompiled
{
    const char* pUniqueSubStripInfo;
    char* current;
    char* end;
    unsigned int mask, count;
    M33 matrix;
    V3 center, size;
    ZBaseGeom* geom;
    const ZCollisionBase* collision;

    enum { MaxStripBytes = sizeof(ZRawStrip) + ZRawStrip::MaxVertices * sizeof(V3) };

    bool HasSpace() const
    {
        return static_cast<unsigned int>(end - current) >= MaxStripBytes;
    }
};

bool __fastcall CallBackStripInsideBox(unsigned int offset, SOctreeChk* check)
{
    StripBoxQuery* query = static_cast<StripBoxQuery*>(check);
    const SUniqueSubStripInfo* id = SubStripAt(query->pUniqueSubStripInfo, offset);
    ZRawStrip* strip = reinterpret_cast<ZRawStrip*>(query->current);
    if (!query->HasSpace())
        return false;
    strip->m_pBaseGeom = query->geom;
    char* next = reinterpret_cast<char*>(query->collision->GetStripVerticesFromId(
        strip, id, query->mask, query->matrix, query->center, query->size));
    if (next == query->current)
        return false;
    query->current = next;
    ++query->count;
    return true;
}

bool ZCollisionBase::GetStripsInsideBox(unsigned int* count, char* buffer, unsigned int bytes,
    const float* matrix, const float* center, const float* size, unsigned int mask, eGlobalTreeType type) const
{
    ZBaseGeom* geoms[2048];
    unsigned int n = g_pSysInterface->m_renderer->m_collision->GetGeomsInBox(
        geoms, geoms + 2048, type, matrix, center, size, mask, true, true, true);
    StripBoxQuery query;
    query.pChkFunc = CallBackStripInsideBox;
    query.current = buffer;
    query.end = buffer + bytes;
    query.pUniqueSubStripInfo = reinterpret_cast<const char*>(m_subStrips);
    query.mask = mask;
    query.collision = this;
    vcpy(query.size, size);
    query.count = 0;
    char* treeBase = static_cast<char*>(g_pSysInterface->m_engine->m_pPackedTreeData);
    unsigned char* primBase = g_pSysInterface->m_renderer->m_primBuffer;
    for (unsigned int i = 0; i != n; ++i)
    {
        ZBaseGeom* geom = geoms[i];
        if (!geom->Prim())
            continue;
        SPrimStrips* prim = reinterpret_cast<SPrimStrips*>(primBase + geom->Prim());
        if (prim->lType != SPrimHeader::Strip)
            continue;
        ZOctreeCompiled* tree = prim->CollisionTree(treeBase);
        if (!tree)
            continue;
        vcpy(query.center, center);
        mcpy(query.matrix, matrix);
        query.geom = geom;
        geom->GetLocalMatPos(query.matrix, query.center);
        V3 extent, low, high;
        vcpy(extent, size);
        TransformBox(query.matrix, extent);
        vadd(high, query.center, extent);
        vsub(low, query.center, extent);
        tree->CheckCube(&query, low, high);
    }
    *count = query.count;
    return query.HasSpace() ? true : false;
}

int ZCollisionBase::GetRoomsLst(ZROOM** begin, ZROOM** end, ZOctreeCompiled* tree,
    const float* point) const
{
    RoomQuery query;
    query.Init(begin, end, tree, InnerRoomFuncPoint);
    vcpy(query.center, point);
    tree->CheckPoint(&query, point);
    query.ClearMarks(begin);
    return query.count;
}

int ZCollisionBase::GetRoomsLst(ZROOM** begin, ZROOM** end, ZOctreeCompiled* tree,
    const float* matrix, const float* center, const float* size) const
{
    RoomQuery query;
    query.Init(begin, end, tree, InnerRoomFuncBox);
    mcpy(query.matrix, matrix);
    vcpy(query.center, center);
    vcpy(query.size, size);

    V3 extent, low, high;
    vcpy(extent, size);
    TransformBox(matrix, extent);
    vcpy(query.extent, extent);
    REH2_BOUNDS_FROM_CENTER(low, high, center, extent);
    tree->CheckCube(&query, low, high);
    query.ClearMarks(begin);
    return query.count;
}

int ZCollisionBase::GetInsideRoomsLst(ZROOM** begin, ZROOM** end,
    const float* matrix, const float* center, const float* size) const
{
    return GetRoomsLst(begin, end, m_inside, matrix, center, size);
}

int ZCollisionBase::GetColiRoomsLst(ZROOM** begin, ZROOM** end,
    const float* matrix, const float* center, const float* size) const
{
    return GetRoomsLst(begin, end, m_collision, matrix, center, size);
}

unsigned int ZCollisionBase::GetInnerRoomsLst(ZROOM** begin, ZROOM** end,
    const float* matrix, const float* center, const float* size) const
{
    if (end <= begin)
        return 0;
    int count = GetRoomsLst(begin, end, m_inside, center);
    if (!count)
        count = GetRoomsLst(begin, end, m_inside, matrix, center, size);
    if (count > 1)
    {
        for (int i = 0; i != count; ++i)
        {
            ZROOM* first = begin[i];
            if (!first)
                continue;
            unsigned int firstDepth = first->GroupDepth();
            for (int j = 0; j != count; ++j)
            {
                ZGROUP* other = begin[j];
                if (!other)
                    continue;
                unsigned int otherDepth = other->GroupDepth();
                if (firstDepth == otherDepth)
                    continue;
                if (firstDepth < otherDepth)
                {
                    while (otherDepth != firstDepth)
                    {
                        other = static_cast<ZGROUP*>(other->Parent());
                        --otherDepth;
                    }
                    if (other == first)
                        begin[i] = 0;
                }
                else
                {
                    ZGROUP* ancestor = first;
                    unsigned int depth = firstDepth;
                    while (depth != otherDepth)
                    {
                        ancestor = static_cast<ZGROUP*>(ancestor->Parent());
                        --depth;
                    }
                    if (ancestor == other)
                        begin[j] = 0;
                }
            }
        }
        int kept = 0;
        for (int k = 0; k != count; ++k)
            if (begin[k])
                begin[kept++] = begin[k];
        count = kept;
    }
    return count;
}

unsigned int ZCollisionBase::ExpandThroughGates(bool& close, ZROOM** rooms, ZROOM** roomsEnd,
    unsigned int initial, ZBaseGeom** gates, ZBaseGeom** gatesEnd, unsigned int* offsets,
    const float* matrix, const float* center, const float* size) const
{
    ZBaseGeom** next = gates;
    unsigned int count = initial;
    unsigned int capacity = roomsEnd - rooms;
    if (initial && initial < capacity)
    {
        unsigned int i;
        for (i = 0; i != initial; ++i)
            rooms[i]->SetRoomControl(ZROOM::InRoomQuery, 0);

        for (i = 0; i != count; ++i)
        {
            if (capacity <= count)
                break;
            ZROOM* room = rooms[i];
            offsets[i] = next - gates;
            room->SetRoomControl(ZROOM::GateOrdered, 0);

            REFTAB* list = room->m_gates;
            if (list && list->Count())
            {
                M33 m;
                V3 roomCenter;
                mcpy(m, matrix);
                vcpy(roomCenter, center);
                room->GetLocalMatPos(m, roomCenter);

                RefRun roomRun;
                list->RunInitNxtRef(&roomRun);
                for (unsigned int ref = list->RunNxtRef(&roomRun); roomRun._RunPtr;
                     ref = list->RunNxtRef(&roomRun))
                {
                    ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
                    if (!gate->IsOpen())
                        continue;
                    REFTAB* links = gate->GetGates();
                    if (!links || !links->Count())
                        continue;
                    if (capacity <= count)
                        break;

                    ZBaseGeom* geom = gate->m_pBaseGeom;
                    V3 gateCenter;
                    geom->GetCen(gateCenter);
                    vmmul(gateCenter, geom->Mat());
                    vadd(gateCenter, geom->Pos());
                    if (!rectBoxColi(m, roomCenter, size, geom->Mat(), gateCenter, geom->Size()))
                        continue;

                    {
                        RefRun gateRun;
                        links->RunInitNxtRef(&gateRun);
                        for (unsigned int link = links->RunNxtRef(&gateRun); gateRun._RunPtr;
                             link = links->RunNxtRef(&gateRun))
                        {
                            ZGEOM* other = g_pSysInterface->m_engine->GeomRefToPtr(link);
                            ZROOM* neighbor = static_cast<ZROOM*>(other->Parent());
                            if (neighbor->RoomControl() & ZROOM::InRoomQuery)
                            {
                                if (!(neighbor->RoomControl() & ZROOM::GateOrdered))
                                {
                                    for (unsigned int j = i + 1; j < count; ++j)
                                    {
                                        if (neighbor == rooms[j])
                                        {
                                            rooms[j] = rooms[i + 1];
                                            rooms[i + 1] = neighbor;
                                            break;
                                        }
                                    }
                                    neighbor->SetRoomControl(ZROOM::GateOrdered, 0);
                                }
                            }
                            else
                            {
                                neighbor->SetRoomControl(ZROOM::QueryFlags, 0);
                                for (unsigned int j = count; i + 1 < j; --j)
                                    rooms[j] = rooms[j - 1];
                                rooms[i + 1] = neighbor;
                                ++count;
                                if (capacity <= count)
                                    break;
                            }
                        }
                    }
                    if (next < gatesEnd)
                    {
                        close = true;
                        *next++ = geom;
                    }
                }
            }
            if (next < gatesEnd)
                *next++ = 0;
        }
        for (i = 0; i != count; ++i)
            rooms[i]->SetRoomControl(0, ZROOM::QueryFlags);
    }
    if (next < gatesEnd)
        *next = reinterpret_cast<ZBaseGeom*>(-1);
    return count;
}

void ZCollisionBase::CalcRoomPcts(float* pcts, ZROOM** rooms, ZROOM**, unsigned int count,
    ZBaseGeom** gates, ZBaseGeom**, unsigned int* offsets, const float* center) const
{
    if (pcts && count > 0)
        memset(pcts, 0, count * sizeof(float));

    for (unsigned int i = 0; i < count; ++i)
    {
        ZROOM* room = rooms[i];
        float p[3];
        vcpy(p, center);
        room->GetLocalPoint(p);
        ZBaseGeom** next = gates + offsets[i];
        ZBaseGeom* geom;
        while ((geom = *next) != 0)
        {
            ++next;
            ZGATE* gate = static_cast<ZGATE*>(geom->GetGeom());
            if (!gate->IsOpen())
                continue;
            REFTAB* links = gate->GetGates();
            const float* points = gate->GetVertices();
            float x[3], y[3], norm[3];
            vsub(x, points, points + 3);
            vsub(y, points, points + 9);
            vscalar(x, 0.5f);
            vscalar(y, 0.5f);
            vcross(norm, x, y);
            vnorm(norm);

            float local[3], d[3];
            vsub(local, p, geom->Pos());
            vmtmul(local, geom->Mat());
            vsub(d, local, geom->Cen());
            float dist = vdot(d, norm);
            if (!(fast_fabs(dist) < 50.0f))
                continue;
            float lenX = vlen(x);
            float scale = 1.0f / lenX;
            vscalar(x, scale);
            float dx = fast_fabs(vdot(x, d)) - lenX;
            if (dx < 0.0f)
                dx = 0.0f;
            else if (!(dx < 25.0f))
                continue;

            float lenY = vlen(y);
            // The second projection reuses the first edge's reciprocal.
            vscalar(y, scale);
            float dy = fast_fabs(vdot(y, d)) - lenY;
            if (dy < 0.0f)
                dy = 0.0f;
            else if (!(dy < 25.0f))
                continue;

            dist *= 0.02f;
            dx *= 0.04f;
            dy *= 0.04f;
            float weight = (dist * dist + dx * dx + dy * dy) * 0.5f;
            if (dist < 0.0f)
                weight = -weight;
            weight += 0.5f;

            if (links)
            {
                RefRun it;
                links->RunInitNxtRef(&it);
                for (unsigned int ref = links->RunNxtRef(&it); it._RunPtr; ref = links->RunNxtRef(&it))
                {
                    ZGEOM* other = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                    ZROOM* neighbor = static_cast<ZROOM*>(other->Parent());
                    unsigned int j = -1;
                    for (unsigned int k = 0; k != count; ++k)
                    {
                        if (rooms[k] == neighbor)
                        {
                            j = k;
                            break;
                        }
                    }
                    // Both builds test the weight here, leaving j unchecked.
                    if (weight != -1.0f)
                    {
                        if (pcts)
                        {
                            pcts[i] += weight;
                            pcts[j] += 1.0f - weight;
                        }
                        if (weight < 0.5f && i < j)
                        {
                            ZROOM* tmp = rooms[i];
                            rooms[i] = rooms[j];
                            rooms[j] = tmp;
                            unsigned int offset = offsets[i];
                            offsets[i] = offsets[j];
                            offsets[j] = offset;
                            if (pcts)
                            {
                                float pct = pcts[i];
                                pcts[i] = pcts[j];
                                pcts[j] = pct;
                            }
                        }
                    }
                }
            }
        }
    }
}

bool ZCollisionBase::CalcLineColi(SExtendedImpactInfo* impact, eGlobalTreeType type,
    float* position, float* vector, bool bothSides, unsigned int mask, bool getStatic, bool getDynamic) const
{
    return CalcLineColi_(impact, type, position, vector, bothSides, mask, getStatic, getDynamic);
}

bool ZCollisionBase::CalcLineColi_(SExtendedImpactInfo* impact, eGlobalTreeType type,
    float* position, float* vector, bool bothSides, unsigned int mask, bool getStatic, bool getDynamic) const
{
    bool hit = false;
    if (getStatic)
    {
        SRoomLineChk room(impact);
        SGeomLineChk geom(impact);
        SStripLineChk strip(impact);

        room.pChkFunc = CalcRoomLineCallBack;
        room.pGeomLineChk = &geom;
        room.eGTT = type;
        room.m_pRoomTreePtr = static_cast<char*>(m_collision->GetTreeDataPtr());
        room.m_lCurWorkRoom = 0;
        room.m_bWorkRoomsWrapAround = false;
        vcpy(room.vStart, position);
        vcpy(room.vVect, vector);

        geom.pChkFunc = CalcGeomLineCallBack;
        geom.GeomConMask = mask;
        geom.pStripLineChk = &strip;
        vcpy(geom.vStart, position);
        vcpy(geom.vVect, vector);
        strip.Init(impact, m_subStrips, bothSides, mask);

        float end[3];
        vadd(end, position, vector);
        hit = m_collision->CheckLinesegment(&room, position, end);
        unsigned int count = room.m_lCurWorkRoom;
        if (room.m_bWorkRoomsWrapAround)
            count = 16;
        for (unsigned int i = 0; i != count; ++i)
            room.m_pWorkRoomList[i]->SetRoomControl(0, ZROOM::InRoomQuery);
    }
    if (getDynamic && g_pSysInterface->m_engine->m_pRoot->IsDynamicContainer())
        hit |= CalcDynamicLineCollision(impact, g_pSysInterface->m_engine->m_pRoot,
            type, position, vector, bothSides, mask);

    if (!hit)
        return false;
    impact->pBaseGeom->GetRootPoint(impact->vPosition);
    return true;
}

bool ZCollisionBase::CheckLineColi(SExtendedImpactInfo* impact, eGlobalTreeType tree,
    float* position, float* direction, bool bothSides, unsigned int mask, bool first, bool second) const
{
    return CalcLineColi(impact, tree, position, direction, bothSides, mask, first, second);
}

unsigned int ZCollisionBase::GetGeomsInBoxLocal(ZBaseGeom** out, ZBaseGeom** end, ZTreeGroup* group,
    eGlobalTreeType type, const float* matrix, const float* center, const float* size,
    int mask, bool getStatic, bool getDynamic, bool filter) const
{
    unsigned int count = 0;
    if (getStatic)
        count = group->GetStaticGeomsInBound(out, end, type, matrix, center, size, mask, filter);
    if (getDynamic)
    {
        float m[9], p[3];
        vcpy(p, center);
        mcpy(m, matrix);
        group->GetRootMatPos(m, p);
        count += GetDynamicGeomsInBox(out + count, end, type, m, p, size, mask, filter);
    }
    return count;
}

unsigned int ZCollisionBase::GetGeomsInBox(ZBaseGeom** out, ZBaseGeom** end, eGlobalTreeType type,
    const float* matrix, const float* center, const float* size,
    int mask, bool getStatic, bool getDynamic, bool filter) const
{
    unsigned int count = 0;
    if (getStatic)
    {
        ZROOM* rooms[256];
        int roomCount = GetRoomsLst(rooms, rooms + 256, m_collision, matrix, center, size);
        for (int i = 0; i != roomCount; ++i)
        {
            ZROOM* room = rooms[i];
            float m[9], p[3];
            vcpy(p, center);
            mcpy(m, matrix);
            room->GetLocalMatPos(m, p);
            count += room->GetStaticGeomsInBound(out + count, end, type, m, p, size, mask, filter);
        }
    }
    if (getDynamic)
        count += GetDynamicGeomsInBox(out + count, end, type, matrix, center, size, mask, filter);
    return count;
}

unsigned int ZCollisionBase::GetDynamicGeomsInBox(ZBaseGeom** out, ZBaseGeom** end,
    eGlobalTreeType type, const float* matrix, const float* center, const float* size,
    unsigned int mask, bool filter) const
{
    CQuadtree* tree = g_pSysInterface->m_engine->m_pRoot->GetDynamicTreePtr();
    if (!tree)
        return 0;

    STreeGetDynamic query;
    query.Init(out, end, mask, type);
    V3 extent, low, high;
    TreeQueryBounds(extent, low, high, matrix, center, size);
    tree->CheckCube(&query, low, high);
    query.ClearMarks();
    return query.FilteredCount(out, matrix, center, size, filter);
}

unsigned int ZCollisionBase::GetDynamicGeomsInBoxInRooms(ZBaseGeom** out, ZBaseGeom** end,
    eGlobalTreeType type, ZROOM** rooms, unsigned int roomCount,
    const float* matrix, const float* center, const float* size,
    unsigned int mask, bool filter) const
{
    CQuadtree* tree = g_pSysInterface->m_engine->m_pRoot->GetDynamicTreePtr();
    if (!tree)
        return 0;

    STreeGetDynamic query;
    query.Init(out, end, mask, type);
    if (roomCount)
    {
        V3 extent, low, high;
        TreeQueryBounds(extent, low, high, matrix, center, size);
        for (unsigned int i = 0; i != roomCount; ++i)
        {
            query.room = rooms[i];
            tree->CheckCube(&query, low, high);
        }
        query.ClearMarks();
    }
    return query.FilteredCount(out, matrix, center, size, filter);
}

// SLUS zcollisionbase.cpp 0x33c330. Packed RMC and RMI bounds on both
// platforms agree with this test. No retail Windows caller is known.
void SRoomTreeBox::SetBox(ZBaseGeom* room, ZBaseGeom* bound, const float* matrix,
    const float* position, const float* center, const float* size)
{
    m_lMatIsAxisAligned = 0;
    mcpy(m_mMat, matrix);
    vcpy(m_vCen, center);
    vset(m_vPos, 0.0f, 0.0f, 0.0f);
    if (position)
        vcpy(m_vPos, position);
    vcpy(m_vSize, size);
    m_rRoom = g_pSysInterface->m_engine->GeomPtrToRef(room);
    m_rZBound = 0;

    // Matrix rows hold the Z, Y and X bases, in that order.
    V3 aligned;
    int row;
    for (row = 0; row < 3; ++row)
    {
        int axis;
        for (axis = 0; axis < 3; ++axis)
        {
            if (fast_fabs(matrix[3 * row + axis]) > 1.0f - REH2_MATH_EPSILON)
            {
                aligned[axis] = size[2 - row];
                break;
            }
        }
        if (axis == 3)
            break;
    }
    if (row == 3)
    {
        m_lMatIsAxisAligned = 1;
        vcpy(m_vSize, aligned);
    }

    if (!bound)
        return;

    // An axial box can omit the bound only if the first 50 vertices
    // include all eight local corners. The negative face wins ties.
    if (m_lMatIsAxisAligned)
    {
        V3 vertices[50];
        unsigned int count = g_pSysInterface->m_renderer->m_frame->GetVerticesXYZ(
            bound->Prim(), vertices[0], 50);
        unsigned int corners[2][2][2];
        memset(corners, 0, sizeof(corners));
        unsigned int found = 0;
        for (unsigned int i = 0; i != count; ++i)
        {
            V3 delta;
            vsub(delta, vertices[i], bound->Cen());
            LV3 side;
            for (int j = 0; j < 3; ++j)
            {
                float extent = bound->Size()[j];
                side[j] = -1;
                if (extent - 5.0f <= delta[j] && delta[j] <= extent + 5.0f)
                    side[j] = 1;
                if (-5.0f - extent <= delta[j] && delta[j] <= 5.0f - extent)
                    side[j] = 0;
            }
            if (side[0] == -1 || side[1] == -1 || side[2] == -1)
                continue;
            unsigned int& corner = corners[side[0]][side[1]][side[2]];
            if (!corner)
            {
                corner = 1;
                ++found;
            }
        }
        if (found == 8)
            return;
    }
    m_rZBound = g_pSysInterface->m_engine->GeomPtrToRef(bound);
}
