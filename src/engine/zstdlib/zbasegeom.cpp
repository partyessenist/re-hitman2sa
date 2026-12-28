#include "engine/geomsbase/exgeomflags.h"
#include "zbasegeom.h"
#include "engine/geomsbase/zgate.h"
#include "engine/geomsbase/zbound.h"
#include "engine/geomsbase/zsndobj.h"
#include "zmath.h"
#include "zmath_types.h"
#include "zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "zbasegeom_inline.h"

#include "engine/enginedata/enginedatabase.h"
#include "zbasegeom_prim.h"
#include "zstring.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zenvironment.h"
#include "engine/enginedata/geombuffer.h"
#include "engine/enginedata/ListUser.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/system/module_debug.h"
#include "engine/system/uprintf.h"
#include "engine/drawing/renderbase.h"
#include "extpolymath.h"
#include "engine/geomsbase/geomcenter.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include <string.h>

// Reconstruct the observed levels of VC6 room-list inlining.
enum RoomRemoval { WholeList, InlineRemoval, CallRemoval, ClearRoomIndex, FinalRemoval };
static __forceinline void FreeRooms(ZBaseGeom* geom, RoomRemoval mode);

static inline ZEngineDataBase* Engine()
{
    return g_pSysInterface->m_engine;
}

static inline ZCollisionBase* Collision()
{
    return g_pSysInterface->m_renderer->m_collision;
}

static __forceinline void UpdateList(unsigned int& pListId, ZBaseGeom* node, bool remove)
{
    if (remove)
    {
        if (Engine()->m_pGeomBuffer->Exists(pListId, node))
            pListId = Engine()->m_pGeomBuffer->RemoveGeoms(pListId, node, node);
    }
    else if (!Engine()->m_pGeomBuffer->Exists(pListId, node))
    {
        pListId = Engine()->m_pGeomBuffer->AddGeoms(pListId, node, node);
    }
}

// PS2 GetDynamicParentPtr, with a one-based Windows index into the 112-byte array.
__forceinline ZBaseGeom* ZBaseGeom::GetDynamicParentPtr()
{
    return m_iDynamicParentNr ?
        Engine()->m_pGeomBuffer->BaseGeomBufferPtr() + m_iDynamicParentNr - 1 : 0;
}

ZBaseGeom::ZBaseGeom()
{
    memset(this, 0, sizeof(*this));
    Engine()->m_pGeomBuffer->InitBaseGeomExtraData(this);
    mreset(m_mMat);
    m_uListID = 0;
    m_lPotentialLightListChange = 0;
    SetUpdateLight(true);
    m_pExtraGeom = 0;
}

inline void ZBaseGeom::SetDynamicParentPtr(ZBaseGeom* pBaseGeom)
{
    if (pBaseGeom)
        m_iDynamicParentNr = pBaseGeom - Engine()->m_pGeomBuffer->BaseGeomBufferPtr() + 1;
    else
        m_iDynamicParentNr = 0;
}

static __forceinline void DetachFromParentTree(ZBaseGeom* geom, bool inlineTree);

ZBaseGeom::~ZBaseGeom()
{
    if (m_uListID && Engine()->GetListUser())
        Engine()->GetListUser()->DisconnectFromAllMembers(this);
    SetControl(0, BaseGeomControl::RealtimeLight);
    for (ZRender* Window = g_pSysInterface->m_currentRender; Window; Window = Window->m_previous)
        Window->RemoveBaseGeom(this);

    unsigned int lGeomType = ZSTDOBJ::TypeID;
    if (m_pExtraGeom)
    {
        lGeomType = m_pExtraGeom->m_classInfo->Type();
        if (!(m_lControl & BaseGeomControl::Deleting))
        {
            SetControl(BaseGeomControl::Deleting, 0);
            delete m_pExtraGeom;
        }
    }
    else
    {
        if (m_lControl & BaseGeomControl::Dynamic)
        {
            DetachFromParentTree(this, false);
            FreeRooms(this, InlineRemoval);
        }
        ZGROUP* pParent = ParentGroup();
        if (pParent)
            pParent->DetachGeom(this, true);
    }
    if (m_lControl & BaseGeomControl::Dynamic)
        FreeRooms(this, FinalRemoval);
    m_pExtraGeom = 0;
    Engine()->m_pGeomBuffer->SetDeleteGeomType(lGeomType);
    SetControl(BaseGeomControl::FreeSlot, 0);
}

void ZBaseGeom::SetMatSimple(const float* m0)
{
    mcpy(m_mMat, m0);
    SetControlDirect(BaseGeomControl::SaveGeometry, 0);
}

void ZBaseGeom::SetPosSimple(const float* p0)
{
    vcpy(m_vPos, p0);
    SetControlDirect(BaseGeomControl::SaveGeometry, 0);
}

inline void ZBaseGeom::SetCenSimple(const float* p0)
{
    vcpy(m_vCen, p0);
    SetControlDirect(BaseGeomControl::SaveGeometry, 0);
}

void ZBaseGeom::SetSizeSimple(const float* s0)
{
    vcpy(m_vSize, s0);
    REH2_CLAMP_EXTENTS(m_vSize);
    SetControlDirect(BaseGeomControl::SaveGeometry, 0);
}

inline void ZBaseGeom::SetRadiusSimple(float t1)
{
    m_fRadius = t1;
    SetControlDirect(BaseGeomControl::SaveGeometry, 0);
}

void ZBaseGeom::SetPrim(unsigned int lPrim)
{
    unsigned int lOldPrim = m_lPrim;
    m_lPrim = lPrim;
    if (lOldPrim && m_lDrawId && !(GetType() & GeomType::Light))
        geomSystem()->m_currentRender->ChangePrim(this, lOldPrim);
    if (m_lPrim != lOldPrim)
        SetControlDirect(BaseGeomControl::SaveGeometry, 0);
}

#pragma auto_inline(off)
inline bool ZBaseGeom::RequestCustomDraw()
{
    return m_pExtraGeom ? m_pExtraGeom->RequestCustomDraw() : false;
}

static inline void ChangeRoomMembership(ZBaseGeom* geom, ZROOM* pOnlyRoom, bool remove)
{
    if (!remove && (geom->Control() & (BaseGeomControl::NotVisible | BaseGeomControl::OwnerDraw)))
        return;
    eBaseGeomListTypes Type = GetBaseGeomListType(geom->GetType(), geom->Control());
    if (Type == BGLT_StdObj)
    {
        if (geom->Control() & BaseGeomControl::DynamicMask)
        {
            if (pOnlyRoom)
            {
                UpdateList(pOnlyRoom->m_dynamicDrawList, geom, remove);
            }
            else
            {
                ZBaseGeom* pDynBaseGeom = geom;
                if (geom->Control() & BaseGeomControl::HasDynamicParent)
                    pDynBaseGeom = geom->GetDynamicParent();
                // The draw-list walk widens the index before testing the low word.
                unsigned int index = pDynBaseGeom->m_iRoomListNr;
                SBaseGeomRoomList* pRoomList = static_cast<unsigned short>(index) ?
                    Engine()->m_pGeomBuffer->GetRoomList(index) : 0;
                if (pRoomList)
                {
                    const unsigned char& roomCount = pRoomList->Count();
                    unsigned int lNrRooms = roomCount;
                    for (unsigned int a = 0; a != lNrRooms; ++a)
                    {
                        ZROOM* item = pRoomList->GetRoomNr(a);
                        UpdateList(item->m_dynamicDrawList, geom, remove);
                    }
                }
            }
        }
        else
        {
            ZBaseGeom* pParent = geom->Parent();
            while (pParent && !pParent->IsDerivedFrom(ZROOM::TypeID))
                pParent = pParent->Parent();
            if (pParent)
            {
                ZROOM* owner = static_cast<ZROOM*>(pParent->GetGeom());
                if (owner != Engine()->m_pRoot)
                {
                    unsigned int* pListId = &owner->m_staticPrimDrawList;
                    if (geom->RequestCustomDraw())
                        pListId = &owner->m_staticCustomDrawList;
                    UpdateList(*pListId, geom, remove);
                }
            }
        }
    }
    else if (Type == BGLT_Group)
    {
        for (ZBaseGeom* pBaseGeom = static_cast<ZGROUP*>(geom->GetGeom())->m_first; pBaseGeom; pBaseGeom = pBaseGeom->Next)
        {
            if (pBaseGeom->IsDerivedFrom(ZROOM::TypeID))
                continue;
            if (pBaseGeom->IsDerivedFrom(ZTreeGroup::TypeID) && static_cast<ZTreeGroup*>(pBaseGeom->GetGeom())->IsPrivate())
                continue;
            if (remove)
                pBaseGeom->DetachFromRoomsDrawLists(pOnlyRoom);
            else
                pBaseGeom->AttachToRoomsDrawLists(pOnlyRoom);
        }
    }
}

void ZBaseGeom::AttachToRoomsDrawLists(ZROOM* pOnlyRoom)
{
    ChangeRoomMembership(this, pOnlyRoom, false);
}

void ZBaseGeom::DetachFromRoomsDrawLists(ZROOM* pOnlyRoom)
{
    ChangeRoomMembership(this, pOnlyRoom, true);
}

ZBaseGeom* ZBaseGeom::GetPrev()
{
    if (m_iPrev)
        return Engine()->m_pGeomBuffer->BaseGeomBufferPtr() + m_iPrev - 1;
    return 0;
}

void ZBaseGeom::SetPrev(ZBaseGeom* pBaseGeom)
{
    if (pBaseGeom)
        m_iPrev = pBaseGeom - Engine()->m_pGeomBuffer->BaseGeomBufferPtr() + 1;
    else
        m_iPrev = 0;
}

#pragma auto_inline(on)
SBaseGeomRoomList* ZBaseGeom::GetRoomList() const
{
    return GetRoomListPtr();
}

SBaseGeomRoomList* ZBaseGeom::GetRoomListPtr() const
{
    if (m_iRoomListNr)
        return Engine()->m_pGeomBuffer->GetRoomList(m_iRoomListNr);
    return 0;
}

void ZBaseGeom::SetRoomList(SBaseGeomRoomList* pRoomList)
{
    if (pRoomList)
        m_iRoomListNr = Engine()->m_pGeomBuffer->GetRoomListNr(pRoomList);
    else
        m_iRoomListNr = 0;
}
#pragma auto_inline(off)

inline bool SBaseGeomRoomList::Set(unsigned int lRoomNr, ZROOM* pRoom, float fPct)
{
    if (lRoomNr < MaxRooms)
    {
        if (lRoomNr < MaxRoomPcts)
            m_cRoomPcts[lRoomNr] = (unsigned char)(fPct * 255.5f);
        m_pRooms[lRoomNr] = pRoom;
        return true;
    }
    return false;
}

inline unsigned int ZBaseGeom::SpaceLeftInRoomList()
{
    return !GetRoomListPtr() ? SBaseGeomRoomList::MaxRooms : GetRoomListPtr()->SpaceLeft();
}

static inline SBaseGeomRoomList* EnsureRoomList(ZBaseGeom* geom)
{
    if (!geom->GetRoomListPtr())
        geom->SetRoomList(g_pSysInterface->m_engine->m_pGeomBuffer->AllocRoomList());
    return geom->GetRoomListPtr();
}

inline void ZBaseGeom::AddToRoomList(ZROOM* pRoom, float fPct)
{
    if (!(m_lControl & BaseGeomControl::ExcludedFromRoomLists))
    {
        if (EnsureRoomList(this)->Add(pRoom, fPct))
        {
            pRoom->AddDynamicGeomToRoom(this);
            AttachToRoomsDrawLists(pRoom);
        }
    }
}

static __forceinline void RemoveAndDetach(ZBaseGeom* geom, ZROOM* pRoom, bool found)
{
    if (found)
    {
        geom->GetRoomListPtr()->Remove(pRoom);
        pRoom->RemoveDynamicGeomFromRoom(geom);
    }
    geom->DetachFromRoomsDrawLists(pRoom);
}

// The dynamic paths always call Exists. Naming the second lookup lets
// VC6 expand it in AdjustRoomList and during final removal.
static __forceinline void RemoveAndDetachDynamic(ZBaseGeom* geom, ZROOM* pRoom, bool expand)
{
    bool found = false;
    if (expand)
    {
        if (geom->GetRoomListPtr())
        {
            SBaseGeomRoomList* rooms = geom->GetRoomListPtr();
            found = rooms->Exists(pRoom);
        }
    }
    else if (geom->GetRoomListPtr())
        found = geom->GetRoomListPtr()->Exists(pRoom);
    RemoveAndDetach(geom, pRoom, found);
}

static __forceinline void FreeRooms(ZBaseGeom* geom, RoomRemoval mode)
{
    SBaseGeomRoomList* p;
    if (mode == WholeList || mode == FinalRemoval)
        p = geom->GetRoomList();
    else
    {
#pragma inline_depth(0)
        p = geom->GetRoomListPtr();
#pragma inline_depth()
    }
    if (p)
    {
        while (p->Count())
        {
            ZROOM* pRoom = p->GetRoomNr(0);
            if (mode == InlineRemoval || mode == FinalRemoval)
            {
                RemoveAndDetachDynamic(geom, pRoom, mode == FinalRemoval);
            }
            else if (mode == WholeList)
                geom->RemoveFromRoomList(pRoom);
            else
            {
#pragma inline_depth(0)
                geom->RemoveFromRoomList(pRoom);
#pragma inline_depth()
            }
        }
        // The release uses the engine field directly in SetAutoRoomAssign.
        g_pSysInterface->m_engine->m_pGeomBuffer->FreeRoomList(p);
        if (mode == WholeList || mode == ClearRoomIndex || mode == FinalRemoval)
            geom->m_iRoomListNr = 0;
        else
        {
#pragma inline_depth(0)
            geom->SetRoomList(0);
#pragma inline_depth()
        }
    }
}

// Hide and MakeInactive expand the tree walk on one path each.
// Preserve the out-of-line call on the other attachment and removal paths.
static inline ZTreeGroup* ParentTreeLookup(ZGROUP* parent)
{
#pragma inline_depth(0)
    return parent->m_pBaseGeom->GetDynamicTreeGroup();
#pragma inline_depth()
}

static inline void AttachToParentTree(ZBaseGeom* geom, bool inlineTree)
{
    if (geom->Control() & BaseGeomControl::CollisionMask)
    {
        ZGROUP* parent = geom->ParentGroup();
        ZTreeGroup* tree;
        if (inlineTree)
            tree = parent->m_pBaseGeom->GetDynamicTreeGroup();
        else
            tree = ParentTreeLookup(parent);
        if (tree)
            geom->m_pDynId = tree->AddDynamicGeom(geom);
    }
}

static inline void RemoveFromDynamicTree(ZBaseGeom* geom, ZTreeGroup* tree)
{
    if (tree)
    {
        tree->RemoveDynamicGeom(geom);
        geom->m_pDynId = 0;
    }
}

static __forceinline void DetachFromParentTree(ZBaseGeom* geom, bool inlineTree)
{
    if (geom->m_pDynId && (geom->Control() & BaseGeomControl::CollisionMask))
    {
        ZGROUP* pOldParent = geom->ParentGroup();
        ZTreeGroup* tree;
        if (inlineTree)
            tree = pOldParent->m_pBaseGeom->GetDynamicTreeGroup();
        else
            tree = ParentTreeLookup(pOldParent);
        RemoveFromDynamicTree(geom, tree);
    }
}

void ZBaseGeom::MakeInactive()
{
    if (Active())
    {
        DetachFromRoomsDrawLists(0);
        SetControl(BaseGeomControl::Inactive, 0);
        if (m_pExtraGeom)
            m_pExtraGeom->Activate(false);
        if (m_lControl & BaseGeomControl::Dynamic)
        {
            DetachFromParentTree(this, true);
            FreeRooms(this, InlineRemoval);
        }
        if (GetType() & GeomType::Group)
        {
            for (ZBaseGeom* pBaseGeom = static_cast<ZGROUP*>(m_pExtraGeom)->m_first;
                 pBaseGeom; pBaseGeom = pBaseGeom->Next)
                pBaseGeom->MakeInactive();
        }
    }
}

void ZBaseGeom::MakeActive()
{
    if (!Active())
    {
        if (m_pParent->m_lControl & BaseGeomControl::Inactive)
        {
            if (Name())
                REH2_UPRINTF("ERROR: Can not activate geom %s when parent %s is inactive",
                    Name(), m_pParent->Name());
            return;
        }
        SetControl(0, BaseGeomControl::Inactive);
        if (!(m_lControl & BaseGeomControl::ExcludedFromRoomLists) && (m_lControl & BaseGeomControl::Dynamic))
        {
            if (!m_pDynId)
                AttachToParentTree(this, false);
            AssignToRooms();
        }
        if (m_pExtraGeom)
            m_pExtraGeom->Activate(true);
        if (GetType() & GeomType::Group)
        {
            ZBaseGeom* pBaseGeom = static_cast<ZGROUP*>(m_pExtraGeom)->m_first;
            while (pBaseGeom)
            {
                ZBaseGeom* pBaseGeomNext = pBaseGeom->Next;
                pBaseGeom->MakeActive();
                pBaseGeom = pBaseGeomNext;
            }
        }
        if (!(m_lControl & BaseGeomControl::ExcludedFromRoomLists))
            AttachToRoomsDrawLists(0);
    }
}

void ZBaseGeom::SetDynamicParent(ZBaseGeom* pDynamicParent)
{
    if (this != pDynamicParent)
    {
        if (m_lControl & BaseGeomControl::Dynamic)
        {
            REH2_UPRINTF("%s is a dynamic object inside dynamic group %s - this must not happen",
                static_cast<char*>(CalcTotalName(true)), pDynamicParent->Name());
            ModuleDebugBreak();
        }
        m_lControl |= BaseGeomControl::HasDynamicParent;
        SetDynamicParentPtr(pDynamicParent);
    }
    if (GetType() & GeomType::Group)
    {
        for (ZBaseGeom* p = static_cast<ZGROUP*>(m_pExtraGeom)->m_first;
             p; p = p->Next)
            p->SetDynamicParent(pDynamicParent);
    }
}

// MakeDynamic expands this first level of the recursive walk.
#pragma auto_inline(on)
void ZBaseGeom::RemoveDynamicParent()
{
    m_lControl &= ~BaseGeomControl::HasDynamicParent;
    SetDynamicParentPtr(0);
    if (GetType() & GeomType::Group)
    {
        for (ZBaseGeom* p = static_cast<ZGROUP*>(m_pExtraGeom)->m_first;
             p; p = p->Next)
            p->RemoveDynamicParent();
    }
}

bool ZBaseGeom::GetParentBox(float* Cen1, float* Size1)
{
    // Expand this guard here and retain the child call inside AdjustMinMax.
#pragma inline_depth(1)
    if (!ChkUpdateMinMax())
        return false;
#pragma inline_depth()
    if (GetRadius() == 0.0f || !Parent())
        return false;
    if (!Cen1)
        return true;
    GetCen(Cen1);
    GetSize(Size1);
    REH2_TRANSFORM_PARENT_BOX(this, Cen1, Size1);
    return true;
}

inline void ZBaseGeom::GetRootBox(float* vCen, float* vSize)
{
    M33 m;
    GetCen(vCen);
    mreset(m);
    GetRootMatPos(m, vCen);
    GetSize(vSize);
    TransformBox(m, vSize);
}

#pragma auto_inline(off)

static inline void SetBounds(ZBaseGeom* geom, const float* Min, const float* Max)
{
    V3 vCen, vSize;
    vadd(vCen, Max, Min);
    vscalar(vCen, 0.5f);
    // Expand the SetCen forwarding step to keep vcpy out of line in AdjustMinMax.
    geom->SetCenSimple(vCen);
    vsub(vSize, Max, vCen);
    geom->SetSize(vSize);
    // VC6 leaves vlen out of line through BoundsRadius in AdjustMinMax.
    geom->SetRadius(vlen(vSize) + BoundsRadiusPadding);
    vcpy(static_cast<ZGROUP*>(geom->GetGeom())->m_size, geom->Size());
    vcpy(static_cast<ZGROUP*>(geom->GetGeom())->m_center, geom->Cen());
}

void ZBaseGeom::AdjustMinMax(ZBaseGeom* pChildBaseGeom)
{
    bool bNewMinMax = false;
    if (pChildBaseGeom)
    {
        if (pChildBaseGeom->DisableParentBoundAdjust())
            return;

        V3 vChildCen, vChildSize;
        if (pChildBaseGeom->GetParentBox(vChildCen, vChildSize))
        {
            V3 Max, Min;
            if (m_fRadius == 0.0f)
            {
                REH2_BOUNDS_FROM_CENTER(Min, Max, vChildCen, vChildSize);
                bNewMinMax = true;
            }
            else
            {
                V3 Max1, Min1;
                vadd(Max, m_vCen, m_vSize);
                vsub(Min, m_vCen, m_vSize);
                REH2_BOUNDS_FROM_CENTER(Min1, Max1, vChildCen, vChildSize);
                if (Max[0] < Max1[0])
                {
                    Max[0] = Max1[0];
                    bNewMinMax = true;
                }
                if (Max[1] < Max1[1])
                {
                    Max[1] = Max1[1];
                    bNewMinMax = true;
                }
                if (Max[2] < Max1[2])
                {
                    Max[2] = Max1[2];
                    bNewMinMax = true;
                }
                if (Min[0] > Min1[0])
                {
                    Min[0] = Min1[0];
                    bNewMinMax = true;
                }
                if (Min[1] > Min1[1])
                {
                    Min[1] = Min1[1];
                    bNewMinMax = true;
                }
                if (Min[2] > Min1[2])
                {
                    Min[2] = Min1[2];
                    bNewMinMax = true;
                }
            }
            if (bNewMinMax)
            {
                SetBounds(this, Min, Max);
            }
        }
    }
    if ((!pChildBaseGeom || bNewMinMax) && ChkUpdateMinMax() && m_pParent)
        m_pParent->AdjustMinMax(this);
}

void ZBaseGeom::CalcCenSize(bool bCalledByZGEOM)
{
    if (!bCalledByZGEOM && m_pExtraGeom)
    {
        m_pExtraGeom->CalcCenSize();
        return;
    }
    if (geomSystem()->m_renderer->m_frame->CalcPrimCenSize(m_lPrim, m_vCen, m_vSize))
        SetRadius(BoundsRadius(m_vSize));
    else
    {
        SetRadius(0);
        float zero[3] = { 0, 0, 0 };
        SetCen(zero);
        SetSize(zero);
    }
}

// Expand the bounds setters, ChangeColiBits in SetControl and the transform setters.
#pragma auto_inline(on)
bool ZBaseGeom::ChkUpdateMinMax()
{
    if (!Engine()->MinMaxLocked() && !(m_lControl & BaseGeomControl::Dynamic))
        return true;
    return false;
}

// PS2 0x3ca580 returns immediately. Windows folds this with other
// argument-free methods at 0x404c80.
void ZBaseGeom::CalcMaxMin()
{
}

void ZBaseGeom::ForceCalcMaxMin()
{
    CalcCenSize(false);
    AdjustMinMax(0);
}

bool ZBaseGeom::DisableParentBoundAdjust()
{
    if (m_lControl & BaseGeomControl::Dynamic)
        return true;
    if (m_pExtraGeom)
        return m_pExtraGeom->DisableParentBoundAdjust();
    return false;
}

inline void ZBaseGeom::SetSize(float t1, float t2, float t3)
{
    V3 v = { t1, t2, t3 };
    SetSize(v);
}

void ZBaseGeom::SetRadius(float t1)
{
    SetRadiusSimple(t1);
}

void ZBaseGeom::SetCen(float t1, float t2, float t3)
{
    V3 v = { t1, t2, t3 };
    SetCenSimple(v);
}

void ZBaseGeom::SetCen(const float* p0)
{
    SetCenSimple(p0);
}

inline unsigned int ZBaseGeom::GeomControl() const
{
    if (!m_pExtraGeom)
        return 0;
    return m_pExtraGeom->m_control;
}

inline void ZBaseGeom::SetGeomControl(unsigned int lAddBits, unsigned int lRemBits)
{
    if (!m_pExtraGeom)
        ModuleDebugBreak();
    m_pExtraGeom->m_control = (m_pExtraGeom->m_control & ~lRemBits) | lAddBits;
}

void ZBaseGeom::MakeDynamic(bool bDynamic)
{
    if (bDynamic == static_cast<bool>(m_lControl & BaseGeomControl::Dynamic))
        return;
    if (bDynamic)
    {
        DetachFromRoomsDrawLists(0);
        SetControl(BaseGeomControl::Dynamic, 0);
        SetDynamicParent(this);
        ZGROUP* pParent = ParentGroup();
        if (pParent)
            pParent->InvalidateBounds();
        if (!(m_lControl & BaseGeomControl::ExcludedFromRoomLists))
        {
            if (!m_pDynId)
                AttachToParentTree(this, false);
            AssignToRooms();
        }
    }
    else
    {
        if (!(m_lControl & BaseGeomControl::ExcludedFromRoomLists))
            DetachFromParentTree(this, false);
        m_pDynId = 0;
        // Disabling automatic assignment can add the parent room again.
        FreeRooms(this, InlineRemoval);
        SetAutoRoomAssign(false);
        FreeRooms(this, CallRemoval);
        SetControl(0, BaseGeomControl::Dynamic);
        RemoveDynamicParent();
        if (!(m_lControl & BaseGeomControl::ExcludedFromRoomLists))
            AttachToRoomsDrawLists(0);
    }
}

void ZBaseGeom::ChangeColiBits(unsigned int lAddBits, unsigned int lRemBits)
{
    unsigned int lOldColiBits = m_lControl;
    unsigned int lNewColiBits = (lOldColiBits & ~lRemBits) | lAddBits;
    m_lControl &= ~BaseGeomControl::CollisionMask;
    m_lControl |= lNewColiBits & BaseGeomControl::CollisionMask;
    if (lAddBits & BaseGeomControl::CollisionMask)
    {
        for (ZBaseGeom* pBaseGeom = m_pParent; pBaseGeom; pBaseGeom = pBaseGeom->m_pParent)
            pBaseGeom->ChangeColiBits(lAddBits, 0);
    }
}

void ZBaseGeom::SetControl(unsigned int lAddBits, unsigned int lRemBits)
{
    if ((lRemBits & BaseGeomControl::Invisible) &&
        !(lAddBits & BaseGeomControl::Invisible) &&
        (m_lControl & BaseGeomControl::Invisible))
    {
        m_lControl &= ~BaseGeomControl::Invisible;
        AttachToRoomsDrawLists(0);
        lRemBits &= ~BaseGeomControl::Invisible;
    }
    if ((lAddBits & BaseGeomControl::Invisible) && !(m_lControl & BaseGeomControl::Invisible))
    {
        DetachFromRoomsDrawLists(0);
        m_lControl |= BaseGeomControl::Invisible;
        lAddBits &= ~BaseGeomControl::Invisible;
    }
    if ((lAddBits | lRemBits) & BaseGeomControl::CollisionMask)
        ChangeColiBits(lAddBits & BaseGeomControl::CollisionMask, lRemBits);
    lAddBits &= ~BaseGeomControl::CollisionMask;
    lRemBits &= ~BaseGeomControl::CollisionMask;
    if (((lAddBits | lRemBits) & BaseGeomControl::RealtimeLight) &&
        !Engine()->IsPureWorldFile() && Engine()->RunTime())
    {
        if (lAddBits & BaseGeomControl::RealtimeLight)
        {
            if (!(m_lControl & (BaseGeomControl::StaticStorage | BaseGeomControl::RealtimeLight)) &&
                m_lPrim && (GetType() & GeomType::StdObjOrLight))
            {
                CListUser* pListUser = Engine()->GetListUser();
                if (pListUser)
                {
                    m_uListID = pListUser->AddRuntimeMember(this);
                    SetUpdateLight(true);
                }
            }
        }
        else if ((lRemBits & BaseGeomControl::RealtimeLight) && (m_lControl & BaseGeomControl::RealtimeLight) &&
                 !(m_lControl & BaseGeomControl::StaticStorage) && m_lPrim)
        {
            unsigned int flags = GetType();
            if (flags & GeomType::StdObjOrLight)
            {
                CListUser* pListUser = Engine()->GetListUser();
                if (pListUser)
                {
                    if (flags & GeomType::Light)
                        LightNotifyPotentialDetachment(false);
                    pListUser->RemoveRuntimeMember(this);
                    m_uListID = 0;
                    SetUpdateLight(true);
                }
            }
        }
    }
    SetControlDirect(lAddBits, lRemBits);
}

void ZBaseGeom::HideRecursive(bool bHide)
{
    if (GetType() & GeomType::Group)
    {
        ZGEOM* group = m_pExtraGeom;
        const ZBaseGeom* p = group->m_pBaseGeom;
        while (p)
        {
            const_cast<ZBaseGeom*>(p)->Hide(bHide);
            group->RecurGetNext(&p);
        }
    }
    else
        Hide(bHide);
}

void ZBaseGeom::Invisible(bool bInvisible)
{
    if (bInvisible)
        SetControl(BaseGeomControl::Invisible, 0);
    else
        SetControl(0, BaseGeomControl::Invisible);
}

void ZBaseGeom::Hide(bool bHide)
{
    if (bHide)
    {
        if (!(m_lControl & BaseGeomControl::Hidden))
        {
            DetachFromRoomsDrawLists(0);
            if (m_lControl & BaseGeomControl::Dynamic)
            {
                DetachFromParentTree(this, false);
                FreeRooms(this, InlineRemoval);
            }
            SetControl(BaseGeomControl::Hidden, 0);
        }
    }
    else if (m_lControl & BaseGeomControl::Hidden)
    {
        SetControl(0, BaseGeomControl::Hidden);
        if (!(m_lControl & BaseGeomControl::ExcludedFromRoomLists))
        {
            if (m_lControl & BaseGeomControl::Dynamic)
            {
                if (!m_pDynId)
                    AttachToParentTree(this, true);
                AssignToRooms();
            }
            AttachToRoomsDrawLists(0);
        }
    }
}

void ZBaseGeom::Freeze(bool OnOff)
{
    if (OnOff)
    {
        if (!m_pExtraGeom)
            ModuleDebugBreak();
        m_pExtraGeom->Freeze(true);
    }
    else if (m_pExtraGeom)
        m_pExtraGeom->Freeze(false);
}

void ZBaseGeom::Display(bool OnOff)
{
    if (OnOff)
    {
        if (!m_pExtraGeom)
            ModuleDebugBreak();
        m_pExtraGeom->Display(true);
    }
    else if (m_pExtraGeom)
        m_pExtraGeom->Display(false);
}

// Both wrappers occur between Display and SetRndMat on SLUS and in the
// three earlier Windows images. Neither survives in the retail links.
inline void ZBaseGeom::Select(bool OnOff)
{
    if (OnOff)
    {
        if (!m_pExtraGeom)
            ModuleDebugBreak();
        m_pExtraGeom->Select(true);
    }
    else if (m_pExtraGeom)
        m_pExtraGeom->Select(false);
}

inline void ZBaseGeom::DispBound(bool OnOff)
{
    if (OnOff)
    {
        if (!m_pExtraGeom)
            ModuleDebugBreak();
        m_pExtraGeom->DispBound(true);
    }
    else if (m_pExtraGeom)
        m_pExtraGeom->DispBound(false);
}

// The earlier Windows images check the new basis before SetMat.
// VerifyMat is retained only in the extended polygon math control.
bool __fastcall VerifyMat(const float* Mat);

inline void ZBaseGeom::SetRndMat()
{
    M33 m0;
    do
    {
        vrand(m0 + 6);
        vrand(m0);
        vcross(m0 + 3, m0 + 6, m0);
    }
    // All three earlier Windows images use 1e-5 here. SLUS uses 1/8192.
    while (vnorm(m0 + 3) < 1.0e-5f);
    vcross(m0 + 6, m0 + 3, m0);
    VerifyMat(m0);
    SetMat(m0);
}

// Both platforms compare only the first six components, then copy all nine.
void ZBaseGeom::SetMat(const float* m0)
{
    if (memcmp(m_mMat, m0, 6 * sizeof(float)))
    {
        SetMatSimple(m0);
        notifyMoved(this);
    }
}

void ZBaseGeom::SetPos(const float* p0)
{
    if (memcmp(m_vPos, p0, sizeof(m_vPos)))
    {
        SetPosSimple(p0);
        notifyMoved(this);
    }
}

void ZBaseGeom::SetMatPos(const float* m0, const float* p0)
{
    if (memcmp(m_vPos, p0, sizeof(m_vPos)) || memcmp(m_mMat, m0, 6 * sizeof(float)))
    {
        SetMatPosSimple(m0, p0);
        notifyMoved(this);
    }
}

inline void ZBaseGeom::SetMatPosSimple(const float* m0, const float* p0)
{
    SetPosSimple(p0);
    SetMatSimple(m0);
}

inline void ZBaseGeom::CopyMatPos(const ZBaseGeom* pSource)
{
    SetMatPosSimple(pSource->m_mMat, pSource->m_vPos);
    notifyMoved(this);
}

inline void ZBaseGeom::CopyCenSizeRadius(const ZBaseGeom* pSource)
{
    SetCen(pSource->m_vCen);
    SetSize(pSource->m_vSize);
    SetRadiusSimple(pSource->m_fRadius);
}

void ZBaseGeom::CopyData(const ZBaseGeom* Source)
{
    // CreateUniquePrim and SetOwnerDraw expand SetPrim. CopyData calls it.
#pragma inline_depth(0)
    SetPrim(Source->m_lPrim);
#pragma inline_depth()
    const unsigned int retain = BaseGeomControl::StaticStorage | BaseGeomControl::HasGate;
    const unsigned int exclude = retain | BaseGeomControl::InactiveOrHidden | BaseGeomControl::AutoRoomAssign |
                                 BaseGeomControl::DynamicMask | BaseGeomControl::EventsInitialized;
    unsigned int lControl = (m_lControl & retain) | (Source->m_lControl & ~exclude);
    ModifyControl(lControl, ~lControl & ~BaseGeomControl::HasDynamicParent);
    if (!Engine()->IsPureWorldFile())
    {
        if (m_uListID)
            SetUpdateLight(true);
        else if (((lControl & BaseGeomControl::RealtimeLight) || (GetType() & GeomType::Light)) &&
                 m_lPrim && (GetType() & GeomType::StdObjOrLight))
        {
            CListUser* provider = Engine()->GetListUser();
            if (provider)
            {
                m_uListID = provider->AddRuntimeMember(this);
                m_lControl |= BaseGeomControl::RealtimeLight | BaseGeomControl::LightingDirty;
            }
        }
    }

    CopyMatPos(Source);
    CopyCenSizeRadius(Source);
    CalcMaxMin();
    if (Source->m_lControl & BaseGeomControl::Inactive)
        MakeInactive();
    if (Source->m_lControl & BaseGeomControl::Hidden)
        Hide(true);
    if (Source->m_lControl & BaseGeomControl::Dynamic)
        MakeDynamic(true);
    if (m_pParent->m_lControl & BaseGeomControl::DynamicMask)
    {
        SetControl(BaseGeomControl::HasDynamicParent, 0);
        if (m_pParent->m_lControl & BaseGeomControl::Dynamic)
            SetDynamicParentPtr(m_pParent);
        else
            SetDynamicParentPtr(m_pParent->GetDynamicParent());
    }
    if (Source->m_lControl & BaseGeomControl::AutoRoomAssign)
        SetAutoRoomAssign(true);
    if (m_pExtraGeom && Source->m_pExtraGeom)
        m_pExtraGeom->CopyData(Source->m_pExtraGeom);
}

void ZBaseGeom::SetRootPos(const float* RTPos)
{
    if (m_pParent)
    {
        V3 p0;
        vcpy(p0, RTPos);
        m_pParent->GetLocalPoint(p0);
        SetPos(p0);
    }
}

void ZBaseGeom::SetRootTM(const float* RTMat, const float* RTPos)
{
    if (m_pParent)
    {
        M33 m0;
        V3 p0;
        mcpy(m0, RTMat);
        vcpy(p0, RTPos);
        m_pParent->GetLocalMatPos(m0, p0);
        SetMatPos(m0, p0);
    }
}

void ZBaseGeom::GetSize(float* s0) const
{
    vcpy(s0, m_vSize);
}

void ZBaseGeom::GetCen(float* p0) const
{
    vcpy(p0, m_vCen);
}

void ZBaseGeom::GetPos(float* p0) const
{
    vcpy(p0, m_vPos);
}

void ZBaseGeom::GetMat(float* m0) const
{
    mcpy(m0, m_mMat);
}

void ZBaseGeom::GetMatPos(float* m0, float* p0) const
{
    GetMat(m0);
    GetPos(p0);
}

void ZBaseGeom::GetLocalMatPos(float* m0, float* p0) const
{
    if (m_pParent)
    {
        GetLocalPoint(p0);
        GetLocalMat(m0);
    }
}

void ZBaseGeom::GetRootMatPos(float* m0, float* p0) const
{
    if (m_pParent)
    {
        GetRootPoint(p0);
        GetRootMat(m0);
    }
}

void ZBaseGeom::GetRootTM(float* RTMat, float* RTPos) const
{
    identityMatrix(RTMat);
    GetRootMat(RTMat);
    vset(RTPos, 0.0f, 0.0f, 0.0f);
    GetRootPoint(RTPos);
}

void ZBaseGeom::GetLocalMat(float* m0) const
{
    GetLocalVect(m0 + 6);
    GetLocalVect(m0 + 3);
    GetLocalVect(m0);
}

void ZBaseGeom::GetRootMat(float* m0) const
{
    GetRootVect(m0 + 6);
    GetRootVect(m0 + 3);
    GetRootVect(m0);
}

void ZBaseGeom::GetLocalPoint(float* v0) const
{
    if (m_pParent)
    {
        m_pParent->GetLocalPoint(v0);
        vsub(v0, m_vPos);
        vmtmul(v0, m_mMat);
    }
}

void ZBaseGeom::GetLocalVect(float* v0) const
{
    if (m_pParent)
    {
        m_pParent->GetLocalVect(v0);
        vmtmul(v0, m_mMat);
    }
}

void ZBaseGeom::GetLocalPointVect(float* p0, float* v0) const
{
    GetLocalPoint(p0);
    GetLocalVect(v0);
}

void ZBaseGeom::GetRootPoint(float* v0) const
{
    vmmul(v0, m_mMat);
    vadd(v0, m_vPos);
    if (m_pParent)
        m_pParent->GetRootPoint(v0);
}

void ZBaseGeom::GetRootVect(float* v0) const
{
    vmmul(v0, m_mMat);
    if (m_pParent)
        m_pParent->GetRootVect(v0);
}

void ZBaseGeom::GetRootPointVect(float* p0, float* v0) const
{
    GetRootPoint(p0);
    GetRootVect(v0);
}

void ZBaseGeom::Zvmtmul(float* v0) const
{
    vmtmul(v0, m_mMat);
}

void ZBaseGeom::Zvmmul(float* v0) const
{
    vmmul(v0, m_mMat);
}

void ZBaseGeom::SetParent(ZBaseGeom* pParent)
{
    m_pParent = pParent;
}

ZGROUP* ZBaseGeom::ParentGroup() const
{
    if (!m_pParent)
        return 0;
    return static_cast<ZGROUP*>(m_pParent->GetGeom());
}

inline void* ZBaseGeom::operator new(unsigned int)
{
    return Engine()->m_pGeomBuffer->AllocBaseGeom();
}

void ZBaseGeom::operator delete(void* Ptr)
{
    ZBaseGeom* pBaseGeom = static_cast<ZBaseGeom*>(Ptr);
    if (pBaseGeom->m_bGeomResourceNr)
        Engine()->m_pGeomBuffer->FreeResourceGeom(pBaseGeom);
    else
        Engine()->m_pGeomBuffer->FreeGeom(pBaseGeom);
}

inline void ZBaseGeom::operator delete[](void*)
{
    ModuleDebugBreak();
}

bool ZBaseGeom::CheckPointInside(const float* p0, float fDotDist)
{
    return false;
}

bool ZBaseGeom::CheckIfParent(ZGROUP* pGroup)
{
    ZGROUP* p = ParentGroup();
    while (p)
    {
        if (p == pGroup)
            return true;
        p = static_cast<ZGROUP*>(p->Parent());
    }
    return false;
}

ZTreeGroup* ZBaseGeom::GetTreeGroup() const
{
    ZGROUP* pGroup;
    if (!(GetType() & GeomType::Group))
        pGroup = ParentGroup();
    else
        pGroup = static_cast<ZGROUP*>(m_pExtraGeom);
    while (pGroup)
    {
        if (pGroup->IsDerivedFrom(ZTreeGroup::TypeID))
            return static_cast<ZTreeGroup*>(pGroup);
        pGroup = static_cast<ZGROUP*>(pGroup->Parent());
    }
    return 0;
}

inline ZTreeGroup* ZBaseGeom::GetStaticTreeGroup() const
{
    ZGROUP* pGroup;
    if (GetType() & GeomType::Group)
        pGroup = static_cast<ZGROUP*>(GetGeom());
    else
        pGroup = ParentGroup();
    while (pGroup)
    {
        if (pGroup->IsDerivedFrom(ZTreeGroup::TypeID))
        {
            ZTreeGroup* tree = static_cast<ZTreeGroup*>(pGroup);
            if (tree->IsStaticContainer())
                return tree;
            if (tree->IsPrivate())
                break;
        }
        pGroup = static_cast<ZGROUP*>(pGroup->Parent());
    }
    return 0;
}

ZTreeGroup* ZBaseGeom::GetDynamicTreeGroup() const
{
    bool found = false;
    ZGROUP* pGroup;
    if (GetType() & GeomType::Group)
        pGroup = static_cast<ZGROUP*>(GetGeom());
    else
        pGroup = ParentGroup();
    while (pGroup)
    {
        if (pGroup->IsDerivedFrom(ZTreeGroup::TypeID))
        {
            ZTreeGroup* tree = static_cast<ZTreeGroup*>(pGroup);
            if (tree->IsDynamicContainer())
                found = true;
            if (found || tree->IsPrivate())
                break;
        }
        pGroup = static_cast<ZGROUP*>(pGroup->Parent());
    }
    if (found)
        return static_cast<ZTreeGroup*>(pGroup);
    return 0;
}

bool ZBaseGeom::IsDerivedFrom(unsigned int Type) const
{
    // Keeping one result lets VC6 fold the absent-geometry case for fixed room types.
    bool result;
    if (!m_pExtraGeom)
        result = Type == ZSTDOBJ::TypeID;
    else
        result = ZGEOMCLASSINFO::IsDerivedFrom(m_pExtraGeom->m_classInfo, Type);
    return result;
}

#pragma auto_inline(off)
int ZBaseGeom::CallEvents(int Type, void* Param1, int Param2, ZGEOM* pCaller)
{
    if (m_pExtraGeom)
        return m_pExtraGeom->CallEvents(Type, Param1, Param2, pCaller);
    return 0;
}

bool ZBaseGeom::ChkEvents() const
{
    return HasEventList(this);
}

bool ZBaseGeom::WantCameraMsg() const
{
    return m_pExtraGeom && m_pExtraGeom->m_events &&
        (m_pExtraGeom->m_events->m_flags & ExGeomFlag::CameraMessages);
}

eGlobalTreeType ZBaseGeom::GetBoundTreeType()
{
    if (m_pExtraGeom)
        return m_pExtraGeom->GetBoundTreeType();
    return GT_StdObjs;
}

void ZBaseGeom::CreateUniquePrim()
{
    if (m_lPrim && (geomSystem()->m_renderPasses <= 100 ||
        !geomSystem()->m_renderer->m_frame->IsPrimUnique(m_lPrim)))
    {
        unsigned int lPrim = geomSystem()->m_renderer->m_frame->CopyPrim(m_lPrim, 0);
        SetPrim(lPrim);
    }
}

// The renderer still declares the PS2 float pointers as vector pointers.
void ZBaseGeom::DrawHelpers(ZRender* pDrawBuffer, ZCAMERA* pZCamera, const float* m0,
    const float* p0, bool bCalledByZGEOM)
{
    if (!bCalledByZGEOM && m_pExtraGeom)
    {
        m_pExtraGeom->DrawHelpers(pDrawBuffer, pZCamera, m0, p0);
        return;
    }
    unsigned int flags = GeomControl();
    if (flags & ZGEOM::Displayed)
    {
        V3 p1;
        vmmul(p1, m_vCen, m0);
        vadd(p1, p0);
        if (flags & (ZGEOM::Selected | ZGEOM::DisplayBounds))
        {
            float size[3] = {1.0f, 1.0f, 1.0f};
            vadd(size, m_vSize);
            pDrawBuffer->DrawSelectGeomPrim(m0, p1, size);
        }
        if (flags & ZGEOM::DisplayMatrix)
            pDrawBuffer->DrawMatPrim(m0, p1, pZCamera);
    }
}

void ZBaseGeom::Draw(ZRender* pDrawBuffer, ZCAMERA* pZCamera, const float* m0,
    const float* p0, bool bCalledByZGEOM)
{
    if (!bCalledByZGEOM && m_pExtraGeom)
        m_pExtraGeom->Draw(pDrawBuffer, pZCamera, m0, p0);
    else if (m_lPrim || (GeomControl() & ZGEOM::Displayed))
    {
        if (m_lPrim)
            pDrawBuffer->DrawBaseGeom(this, m0, p0);
        DrawHelpers(pDrawBuffer, pZCamera, m0, p0, false);
    }
}

MYSTR ZBaseGeom::CalcTotalName(bool bRoot) const
{
    if (m_pExtraGeom)
        return m_pExtraGeom->CalcTotalName(bRoot);
    return MYSTR("<NONAME>");
}

// Name expands in SetDynamicParent. Load expands SetMainRoom.
#pragma auto_inline(on)
const char* ZBaseGeom::Name() const
{
    if (!m_pExtraGeom || !m_pExtraGeom->m_name)
        return "<NONAME>";
    return m_pExtraGeom->m_name;
}

void ZBaseGeom::FreeRoomList()
{
    FreeRooms(this, WholeList);
}

void ZBaseGeom::AttachToDynamicContainer()
{
    AttachToParentTree(this, true);
}

void ZBaseGeom::DetachFromDynamicContainer(ZGROUP* pOldParent)
{
    if (m_pDynId && (m_lControl & BaseGeomControl::CollisionMask))
    {
        if (!pOldParent)
            pOldParent = ParentGroup();
        RemoveFromDynamicTree(this, pOldParent->m_pBaseGeom->GetDynamicTreeGroup());
    }
}

void ZBaseGeom::SetMainRoom(ZROOM* pRoom)
{
    if ((m_lControl & BaseGeomControl::Dynamic) &&
        (m_lControl & BaseGeomControl::AutoRoomAssign) &&
        !(m_lControl & BaseGeomControl::ExcludedFromRoomLists))
    {
        EnsureRoomList(this)->SetMainRoom(pRoom);
    }
}
#pragma auto_inline(off)

// SLUS also clears the room count here. DynamicPosChanged keeps it.
inline void ZBaseGeom::ClearMainRoom()
{
    if (GetRoomListPtr())
        GetRoomListPtr()->Init();
}

void ZBaseGeom::DynamicPosChanged()
{
    if (m_lControl & BaseGeomControl::CollisionMask)
    {
        ZGROUP* parent = ParentGroup();
        ZTreeGroup* tree = parent->m_pBaseGeom->GetDynamicTreeGroup();
        if (tree)
            tree->MoveDynamicGeom(this);
    }
    if (m_lControl & BaseGeomControl::AutoRoomAssign)
    {
        AutoAssignToRooms();
        SBaseGeomRoomList* p = GetRoomList();
        if (p)
            p->SetMainRoom(0);
    }
}

void ZBaseGeom::SetOwnerDraw(bool bOwnerDraw)
{
    if (bOwnerDraw)
    {
        if (m_lControl & BaseGeomControl::OwnerDraw)
            return;
        DetachFromRoomsDrawLists(0);
        if (m_lControl & BaseGeomControl::Dynamic)
        {
            DetachFromParentTree(this, false);
            FreeRooms(this, CallRemoval);
        }
        SetControl(BaseGeomControl::OwnerDraw, 0);
    }
    else
    {
        if (!(m_lControl & BaseGeomControl::OwnerDraw))
            return;
        SetControl(0, BaseGeomControl::OwnerDraw);
        if (m_lControl & BaseGeomControl::ExcludedFromRoomLists)
            return;
        if (m_lControl & BaseGeomControl::Dynamic)
        {
            if (!m_pDynId)
                AttachToParentTree(this, false);
            AssignToRooms();
        }
        AttachToRoomsDrawLists(0);
    }
    if (GetType() & GeomType::Group)
    {
        for (ZBaseGeom* pBaseGeom = static_cast<ZGROUP*>(m_pExtraGeom)->m_first;
             pBaseGeom; pBaseGeom = pBaseGeom->Next)
            pBaseGeom->SetOwnerDraw(bOwnerDraw);
    }
    SetPrim(m_lPrim);
}

// The result reports finding a room, even if insertion was suppressed.
static inline bool AssignParentRoom(ZBaseGeom* geom)
{
    ZBaseGeom* pParent = geom->Parent();
    while (pParent)
    {
        if (pParent->IsDerivedFrom(ZROOM::TypeID))
        {
            ZROOM* room = static_cast<ZROOM*>(pParent->GetGeom());
            geom->AddToRoomList(room, 0.0f);
            return true;
        }
        pParent = pParent->Parent();
    }
    return false;
}

void ZBaseGeom::AssignToRooms()
{
    if (m_lControl & BaseGeomControl::AutoRoomAssign)
        AutoAssignToRooms();
    else if (!AssignParentRoom(this))
        REH2_UPRINTF("WARNING: Geom %s will never be drawn as it is not attached under a room!",
            static_cast<char*>(CalcTotalName(true)));
}

void ZBaseGeom::AdjustRoomList(float* pRoomPcts, ZROOM** InnerRoomList, unsigned int lNrInnerRooms)
{
    unsigned int b = lNrInnerRooms;
    if (b > 3)
        b = 3;
    float fTotal = 0.0f;
    unsigned int a;
    for (a = 0; a != b; ++a)
    {
        float fPct = pRoomPcts[a];
        if (fPct == 0.0f)
            break;
        fTotal += fPct;
    }
    if (fTotal < 0.0001220703125f)
        fTotal = 0.0001220703125f;

    unsigned int lNrInMainList = 0;
    SBaseGeomRoomList* pMainRoomList = GetRoomList();
    if (pMainRoomList)
        lNrInMainList = pMainRoomList->Count();
    for (a = 0; a != lNrInMainList; ++a)
    {
        ZROOM* pRoom = pMainRoomList->GetRoomNr(a);
        unsigned int b;
        for (b = 0; b != lNrInnerRooms; ++b)
            if (InnerRoomList[b] == pRoom)
                break;
        if (b == lNrInnerRooms)
        {
            RemoveAndDetachDynamic(this, pRoom, true);
            --a;
            --lNrInMainList;
        }
    }

    unsigned int lMaxAdd = SpaceLeftInRoomList();
    for (a = 0; a != lNrInnerRooms && lMaxAdd; ++a)
    {
        ZROOM* pRoom = InnerRoomList[a];
        unsigned int b;
        for (b = 0; b != lNrInMainList; ++b)
            if (pMainRoomList->GetRoomNr(b) == pRoom)
                break;
        if (b == lNrInMainList)
        {
            AddToRoomList(pRoom, 0.0f);
            --lMaxAdd;
        }
    }

    SBaseGeomRoomList* pRooms = GetRoomList();
    if (pRooms)
        lNrInMainList = pRooms->Count();
    bool bNoMorePcts = false;
    for (a = 0; a != lNrInMainList; ++a)
    {
        float fPct = 0.0f;
        if (!bNoMorePcts && a < 3)
        {
            fPct = pRoomPcts[a];
            if (fPct == 0.0f)
                bNoMorePcts = true;
            else
                fPct /= fTotal;
        }
        pRooms->Set(a, InnerRoomList[a], fPct);
    }
}

inline void SBaseGeomRoomList::Remove(ZROOM* pRoom)
{
    for (unsigned int a = 0; a != m_cNrRooms; ++a)
    {
        if (m_pRooms[a] == pRoom)
        {
            --m_cNrRooms;
            for (; a < m_cNrRooms; ++a)
            {
                m_pRooms[a] = m_pRooms[a + 1];
                if (a < MaxRoomPcts)
                {
                    if (a == MaxRoomPcts - 1)
                        m_cRoomPcts[a] = 0;
                    else
                        m_cRoomPcts[a] = m_cRoomPcts[a + 1];
                }
            }
            return;
        }
    }
}

// Keep the Windows Remove, Exists and Add section order.
#include "zbasegeom_roomlist.h"

inline bool SBaseGeomRoomList::Add(ZROOM* pRoom, float fPct)
{
    if (IsFull())
        return false;
    if (m_cNrRooms < MaxRoomPcts)
        m_cRoomPcts[m_cNrRooms] = (unsigned char)(fPct * 255.5f);
    m_pRooms[m_cNrRooms] = pRoom;
    ++m_cNrRooms;
    return true;
}

void ZBaseGeom::AutoAssignToRooms()
{
    if (m_lControl & BaseGeomControl::ExcludedFromRoomLists)
    {
        FreeRooms(this, ClearRoomIndex);
        return;
    }

    ZROOM* pFirstRoom = 0;
    ZROOM* pMainRoom = 0;
    SBaseGeomRoomList* p = GetRoomList();
    if (p)
    {
        pFirstRoom = pMainRoom = p->GetMainRoom();
        if (!pFirstRoom && p->Count())
            pFirstRoom = p->GetRoomNr(0);
    }
    V3 v, s;
    M33 m;
    mreset(m);
    GetCen(v);
    GetSize(s);
    if (m_pParent)
    {
        GetRootPoint(v);
        GetRootVect(m + 6);
        GetRootVect(m + 3);
        GetRootVect(m);
    }
    ZROOM* InnerRoomList[128];
    unsigned int lNrInnerRooms;
    if (pMainRoom)
    {
        InnerRoomList[0] = pMainRoom;
        lNrInnerRooms = 1;
    }
    else
        lNrInnerRooms = Collision()->GetInnerRoomsLst(InnerRoomList, InnerRoomList + 128, m, v, s);

    if (pFirstRoom)
        for (unsigned int a = 0; a != lNrInnerRooms; ++a)
        {
            if (InnerRoomList[a] == pFirstRoom)
            {
                if (a)
                {
                    InnerRoomList[a] = InnerRoomList[0];
                    InnerRoomList[0] = pFirstRoom;
                    pFirstRoom = 0;
                }
                break;
            }
        }

    unsigned int GateListsOffsets[1024];
    ZBaseGeom* GateList[1024];
    bool bCloseToGates = false;
    lNrInnerRooms = Collision()->ExpandThroughGates(bCloseToGates, InnerRoomList, InnerRoomList + 128,
        lNrInnerRooms, GateList, GateList + 1024, GateListsOffsets, m, v, s);
    if (pFirstRoom)
        for (unsigned int a = 0; a != lNrInnerRooms; ++a)
        {
            if (InnerRoomList[a] == pFirstRoom)
            {
                if (a)
                {
                    InnerRoomList[a] = InnerRoomList[0];
                    InnerRoomList[0] = pFirstRoom;
                    unsigned int rem = GateListsOffsets[a];
                    GateListsOffsets[a] = GateListsOffsets[0];
                    GateListsOffsets[0] = rem;
                }
                break;
            }
        }
    float fRoomPcts[128];
    Collision()->CalcRoomPcts(fRoomPcts, InnerRoomList, InnerRoomList + 128, lNrInnerRooms,
        GateList, GateList + 1024, GateListsOffsets, v);
    AdjustRoomList(fRoomPcts, InnerRoomList, lNrInnerRooms);
}

unsigned int ZBaseGeom::GetEnvironmentLights(ZBaseGeom** pEnvironmentLightList,
    unsigned char* pPcts, unsigned int lMaxNrLights, bool bCharacter)
{
    SBaseGeomRoomList* pRoomList = GetRoomList();
    if (!pRoomList)
        return 0;
    unsigned int lNrRooms = pRoomList->Count();
    if (!lNrRooms)
        return 0;
    unsigned int lNrEnvironmentLights = 0;
    if (!pRoomList->GetRoomPct(0))
    {
        ZBaseGeom* pLightBase = pRoomList->GetRoomNr(0)->GetEnvironment();
        if (pLightBase && lMaxNrLights)
        {
            if (bCharacter)
                pLightBase = static_cast<ZENVIRONMENT*>(pLightBase->GetGeom())->m_characterLight->m_pBaseGeom;
            pPcts[0] = 255;
            pEnvironmentLightList[0] = pLightBase;
            ++lNrEnvironmentLights;
        }
    }
    else
    {
        for (unsigned int a = 0; a != lNrRooms && lMaxNrLights > lNrEnvironmentLights; ++a)
        {
            unsigned char weight = pRoomList->GetRoomPct(a);
            ZBaseGeom* pLightBase = pRoomList->GetRoomNr(a)->GetEnvironment();
            if (pLightBase)
            {
                if (bCharacter)
                    pLightBase = static_cast<ZENVIRONMENT*>(pLightBase->GetGeom())->m_characterLight->m_pBaseGeom;
                pPcts[lNrEnvironmentLights] = weight;
                pEnvironmentLightList[lNrEnvironmentLights++] = pLightBase;
            }
        }
    }
    return lNrEnvironmentLights;
}

void ZBaseGeom::SetAutoRoomAssign(bool bAssign)
{
    if (bAssign)
    {
        if (m_lControl & BaseGeomControl::AutoRoomAssign)
            return;
        SetControl(BaseGeomControl::AutoRoomAssign, 0);
    }
    else
    {
        if (!(m_lControl & BaseGeomControl::AutoRoomAssign))
            return;
        SetControl(0, BaseGeomControl::AutoRoomAssign);
    }

    if (m_lControl & BaseGeomControl::AutoRoomAssign)
    {
        if (!(m_lControl & BaseGeomControl::ExcludedFromRoomLists))
            AutoAssignToRooms();
    }
    else
    {
        FreeRooms(this, ClearRoomIndex);
        if (!AssignParentRoom(this))
            REH2_UPRINTF("WARNING: Geom %s will never be drawn as it is not attached under a room!",
                static_cast<char*>(CalcTotalName(true)));
    }
}

ZGROUP* ZBaseGeom::GetOwner(bool bCheckWorldGroups) const
{
    if (m_lControl & BaseGeomControl::Dynamic)
        return Engine()->m_pRoot;
    if (!m_pParent)
        return (GetType() & GeomType::Group) ? reinterpret_cast<ZGROUP*>(const_cast<ZBaseGeom*>(this)) : 0;
    ZGROUP* pZOwner = ParentGroup();
    while (pZOwner)
    {
        if (pZOwner->m_classInfo->Type() == ZROOM::TypeID ||
            (bCheckWorldGroups && (pZOwner->m_groupControl & ZGROUP::WorldGroup)))
            return pZOwner;
        pZOwner = pZOwner->m_pBaseGeom->ParentGroup();
    }
    return 0;
}

inline ZROOM* ZBaseGeom::GetDynamicOwner()
{
    ZBaseGeom* pDynGeom = (m_lControl & BaseGeomControl::HasDynamicParent) ? GetDynamicParent() : this;
    SBaseGeomRoomList* p = pDynGeom->GetRoomListPtr();
    ZROOM* owner;
    if (p && p->Count())
        owner = p->GetRoomNr(0);
    else
        owner = Engine()->m_pRoot;
    return owner;
}

ZROOM* ZBaseGeom::GetOwnerRoom()
{
    if (m_lControl & BaseGeomControl::DynamicMask)
        return GetDynamicOwner();
    ZBaseGeom* p = this;
    do
    {
        if (p->GetType() == ZROOM::TypeID)
            return static_cast<ZROOM*>(p->m_pExtraGeom);
        p = p->m_pParent;
    } while (p);
    return 0;
}
#pragma auto_inline(on)

// VC6 expands this lookup in the room, light and copy paths.
ZBaseGeom* ZBaseGeom::GetDynamicParent()
{
    if (m_lControl & BaseGeomControl::HasDynamicParent)
        return GetDynamicParentPtr();
    return 0;
}

void ZBaseGeom::RemoveFromRoomList(ZROOM* pRoom)
{
    RemoveAndDetach(this, pRoom, GetRoomListPtr() && GetRoomListPtr()->Exists(pRoom));
}

void ZBaseGeom::SaveCleanup(bool bBeforeSave)
{
    if (m_pExtraGeom)
        m_pExtraGeom->SaveCleanup(bBeforeSave);
}

bool ZBaseGeom::Save(ZSaveGame* pSaveGame)
{
    pSaveGame->Add(&m_bGeomResourceNr, 1);
    unsigned int lControl = m_lControl;
    if ((GetType() & GeomType::Group) && IsDerivedFrom(0x100bbd))
        lControl &= ~BaseGeomControl::MoveQueued;
    lControl &= ~BaseGeomControl::HasDynamicParent;
    pSaveGame->Add(&lControl, 4);
    if (lControl & BaseGeomControl::SaveGeometry)
    {
        pSaveGame->Add(m_mMat, sizeof(m_mMat));
        pSaveGame->Add(m_vPos, sizeof(m_vPos));
        pSaveGame->Add(m_vCen, sizeof(m_vCen));
        pSaveGame->Add(m_vSize, sizeof(m_vSize));
        pSaveGame->Add(&m_fRadius, sizeof(m_fRadius));
        pSaveGame->Add(&m_lPrim, sizeof(m_lPrim));
    }
    if (lControl & BaseGeomControl::Dynamic)
    {
        SBaseGeomRoomList* pRoomList = GetRoomListPtr();
        unsigned short lFirstRoomNr = 0xffff;
        if (pRoomList && pRoomList->GetRoomNr(0))
        {
            ZBaseGeom* pFirstRoomBase = pRoomList->GetRoomNr(0)->m_pBaseGeom;
            lFirstRoomNr = pFirstRoomBase - Engine()->m_pGeomBuffer->BaseGeomBufferPtr();
        }
        pSaveGame->Add(&lFirstRoomNr, 2);
    }
    if (m_pExtraGeom && !m_pExtraGeom->Save(pSaveGame))
        return false;
    return true;
}

bool ZBaseGeom::Load(ZLoadGame* pLoadGame)
{
    pLoadGame->Get(&m_bGeomResourceNr, 1);
    unsigned int lControl;
    pLoadGame->Get(&lControl, 4);
    lControl &= ~BaseGeomControl::HasDynamicParent;
    if (lControl & BaseGeomControl::SaveGeometry)
    {
        pLoadGame->Get(m_mMat, sizeof(m_mMat));
        pLoadGame->Get(m_vPos, sizeof(m_vPos));
        pLoadGame->Get(m_vCen, sizeof(m_vCen));
        pLoadGame->Get(m_vSize, sizeof(m_vSize));
        pLoadGame->Get(&m_fRadius, sizeof(m_fRadius));
        pLoadGame->Get(&m_lPrim, sizeof(m_lPrim));
    }
    if (lControl & BaseGeomControl::Dynamic)
    {
        // Both platforms perform the lookup even though the result is unused.
        GetRoomListPtr();
        unsigned short lFirstRoomNr;
        pLoadGame->Get(&lFirstRoomNr, 2);
        if (lFirstRoomNr != 0xffff)
        {
            ZBaseGeom* pFirstRoomBase = Engine()->m_pGeomBuffer->BaseGeomBufferPtr() + lFirstRoomNr;
            SetMainRoom(static_cast<ZROOM*>(pFirstRoomBase->m_pExtraGeom));
        }
    }
    if (m_pExtraGeom && !m_pExtraGeom->Load(pLoadGame))
        return false;
    lControl |= BaseGeomControl::LightingDirty;
    SetControl(lControl, ~lControl);
    return true;
}

void ZBaseGeom::Load2()
{
    if (m_pExtraGeom)
        m_pExtraGeom->Load2();
}

void ZBaseGeom::Load3()
{
    if (m_pExtraGeom)
        m_pExtraGeom->Load3();
}
#pragma auto_inline(off)

void ZBaseGeom::LightNotifyPotentialDetachment(bool bIncrease)
{
    if (bIncrease)
    {
        if (m_lPotentialLightListChange)
            return;
        CListUser* provider = Engine()->GetListUser();
        if (provider)
        {
            unsigned int lNumGeoms;
            unsigned int* pGeoms = provider->UnfoldList(&lNumGeoms, m_uListID);
            for (unsigned int lGeom = 0; lGeom < lNumGeoms; ++lGeom)
            {
                ++CListUser::Member(pGeoms[lGeom])->m_lPotentialLightListChange;
                CListUser::Member(pGeoms[lGeom])->SetUpdateLight(true);
            }
        }
        m_lPotentialLightListChange = 1;
    }
    else if (m_lPotentialLightListChange)
    {
        CListUser* provider = Engine()->GetListUser();
        if (provider)
        {
            unsigned int lNumGeoms;
            unsigned int* pGeoms = provider->UnfoldList(&lNumGeoms, m_uListID);
            for (unsigned int lGeom = 0; lGeom < lNumGeoms; ++lGeom)
            {
                ZBaseGeom* geom = CListUser::Member(pGeoms[lGeom]);
                if (geom->m_lPotentialLightListChange > 0)
                    --geom->m_lPotentialLightListChange;
            }
        }
        m_lPotentialLightListChange = 0;
    }
}

void ZBaseGeom::FixLightList()
{
    CListUser* provider = Engine()->GetListUser();
    if (provider)
    {
        unsigned int lNumLights;
        ZBaseGeom* aLights[512];
        unsigned int* pLights = provider->UnfoldList(&lNumLights, m_uListID);
        memcpy(aLights, pLights, lNumLights * sizeof(*aLights));
        for (unsigned int lLight = 0; lLight < lNumLights; ++lLight)
        {
            ZBaseGeom* node = aLights[lLight];
            if (node->m_lControl & BaseGeomControl::LightListDirty)
            {
                node->LightNotifyPotentialDetachment(false);
                node->UpdateLightListForLight();
            }
        }
        m_lPotentialLightListChange = 0;
    }
}

// Shared capacities inferred from the three aGroups arrays, four
// collision query ranges and the direct light-list update.
enum { LightGroupCapacity = 128, LightHitCapacity = 1024, MaxLightsPerGeom = 12 };

int __fastcall FindLightTopGroups(const ZBaseGeom* pBaseGeom, ZGROUP** paGroups);
bool __fastcall IsObjectAffectedByLight(const ZBaseGeom* pObject, int lNumGroups, ZGROUP** pGroups);
int __fastcall GetLightsRecur(int iLights, unsigned int* pCatch,
    const ZBaseGeom* pObject, ZBaseGeom* pBaseGeom);

static inline void AddLightHits(ZBaseGeom** aHits, unsigned int lNumHits,
    unsigned int* pCatch, unsigned int& iObjects, int lNumGroups, ZGROUP** aGroups)
{
    for (unsigned int iHit = 0; iHit < lNumHits; ++iHit)
    {
        ZBaseGeom* pBaseGeom = aHits[iHit];
        if (!(pBaseGeom->GetType() & GeomType::Light) && pBaseGeom->ListId() && pBaseGeom->Prim() &&
            IsObjectAffectedByLight(pBaseGeom, lNumGroups, aGroups))
            pCatch[iObjects++] = CListUser::MemberWord(pBaseGeom);
    }
}

void ZBaseGeom::UpdateLightListForLight()
{
    ZGROUP* aGroups[LightGroupCapacity];
    SBaseGeomRoomList* pRoomList = 0;
    ZROOM* pRoom;
    unsigned int* pCatch;
    unsigned int iObjects = 0;
    unsigned int iMaxElems;
    int lNumGroups;
    int lNumRooms;
    CListUser* pListUser = Engine()->GetListUser();
    if (!pListUser)
    {
        SetControl(0, BaseGeomControl::LightListDirty);
        return;
    }
    if (!m_uListID)
    {
        REH2_UPRINTF_ONCE("ERROR! Trying to update lightlist for a light that doesn't have one! (jr)");
        return;
    }

    ZBaseGeom* aHits[LightHitCapacity];
    pCatch = pListUser->GetCatchBuffer(&iMaxElems);
    if (m_lControl & BaseGeomControl::DynamicMask)
    {
        ZBaseGeom* geom = (m_lControl & BaseGeomControl::HasDynamicParent) ? GetDynamicParent() : this;
        pRoomList = geom->GetRoomList();
        if (pRoomList && pRoomList->Count())
            lNumRooms = pRoomList->Count();
        else
        {
            pRoom = Engine()->m_pRoot;
            pRoomList = 0;
            lNumRooms = 1;
        }
    }
    else
    {
        pRoom = static_cast<ZROOM*>(m_pExtraGeom->m_pBaseGeom->GetOwner(true));
        lNumRooms = 1;
    }
    if (!(m_lControl & BaseGeomControl::AutoRoomAssign))
        lNumGroups = FindLightTopGroups(this, aGroups);

    {
        unsigned int lNumHits;
        V3 vCen;
        M33 m;
        mreset(m);
        vcpy(vCen, m_vCen);
        GetRootMatPos(m, vCen);
        if (pRoomList)
        {
            lNumHits = Collision()->GetDynamicGeomsInBoxInRooms(aHits, aHits + LightHitCapacity,
                GT_StdObjs, pRoomList->GetRoomList(), pRoomList->Count(), m, vCen, m_vSize, -1, true);
            // Keep the destination alias so VC6 reloads the room count after each store.
            ZGROUP** const& groups = aGroups;
            for (unsigned int iRoom = 0; iRoom < pRoomList->Count(); ++iRoom)
                groups[iRoom] = pRoomList->GetRoomNr(iRoom);
            lNumGroups = pRoomList->Count();
        }
        else
        {
            lNumHits = Collision()->GetDynamicGeomsInBoxInRooms(aHits, aHits + LightHitCapacity,
                GT_StdObjs, &pRoom, 1, m, vCen, m_vSize, -1, true);
            lNumGroups = 1;
            aGroups[0] = pRoom;
        }
        AddLightHits(aHits, lNumHits, pCatch, iObjects, lNumGroups, aGroups);
    }
    for (int iRoom = 0; iRoom < lNumRooms; ++iRoom)
    {
        if (pRoomList)
        {
            pRoom = pRoomList->GetRoomNr(iRoom);
            lNumGroups = 1;
            aGroups[0] = pRoom;
        }
        M33 m;
        V3 vCen;
        mreset(m);
        vcpy(vCen, m_vCen);
        GetRootMatPos(m, vCen);
        pRoom->GetLocalMatPos(m, vCen);
        unsigned int lNumHits = Collision()->GetGeomsInBoxLocal(aHits, aHits + LightHitCapacity, pRoom,
            GT_StdObjs, m, vCen, m_vSize, -1, true, false, true);
        AddLightHits(aHits, lNumHits, pCatch, iObjects, lNumGroups, aGroups);
    }
    pListUser->AnalyzeCatch(iObjects, this);
    SetControl(0, BaseGeomControl::LightListDirty);
}

// Record a group that blocks incoming light and continue upward.
// A group blocking outgoing light occupies the last slot. Both
// FindLightTopGroups paths include that slot on early return.
static inline bool StopAtLightGroup(const ZBaseGeom* pCurBaseGeom, ZGROUP** paGroups, int& lCount)
{
    ZGROUP* pGroup = static_cast<ZGROUP*>(pCurBaseGeom->GetGeom());
    unsigned int lControl = pGroup->GroupControl();
    if (!(lControl & ZGROUP::LightShinesOut))
    {
        paGroups[lCount] = pGroup;
        return true;
    }
    if (!(lControl & ZGROUP::LightShinesIn))
        paGroups[lCount++] = pGroup;
    return false;
}

// The dynamic room path reloads GetRoomNr inside its comparison loop.
static inline bool InLightGroups(ZGROUP* group, int lNumGroups, ZGROUP** pGroups)
{
    for (int iGroup = 0; iGroup < lNumGroups; ++iGroup)
        if (pGroups[iGroup] == group)
            return true;
    return false;
}

int __fastcall FindLightTopGroups(const ZBaseGeom* pBaseGeom, ZGROUP** paGroups)
{
    int lCount = 0;
    if (pBaseGeom->Control() & BaseGeomControl::DynamicMask)
    {
        const ZBaseGeom* pCurBaseGeom = pBaseGeom;
        do
        {
            if (pCurBaseGeom->Control() & BaseGeomControl::Dynamic)
            {
                SBaseGeomRoomList* pRoomList = pCurBaseGeom->GetRoomList();
                if (pRoomList && pRoomList->Count())
                    paGroups[lCount++] = pRoomList->GetRoomNr(0);
                break;
            }
            pCurBaseGeom = pCurBaseGeom->Parent();
            if (StopAtLightGroup(pCurBaseGeom, paGroups, lCount))
                return lCount + 1;
        } while (pCurBaseGeom);
    }
    else
    {
        const ZBaseGeom* pCurBaseGeom = pBaseGeom->Parent();
        do
        {
            if (StopAtLightGroup(pCurBaseGeom, paGroups, lCount))
                return lCount + 1;
            pCurBaseGeom = pCurBaseGeom->Parent();
        } while (pCurBaseGeom);
    }
    return lCount;
}

bool __fastcall IsObjectAffectedByLight(const ZBaseGeom* pObject, int lNumGroups, ZGROUP** pGroups)
{
    if (lNumGroups)
    {
        if (pObject->Control() & BaseGeomControl::DynamicMask)
        {
            const ZBaseGeom* pCurBaseGeom = pObject;
            ZGROUP* group;
            do
            {
                if (pCurBaseGeom->Control() & BaseGeomControl::Dynamic)
                {
                    SBaseGeomRoomList* pRoomList = pCurBaseGeom->GetRoomList();
                    if (pRoomList && pRoomList->Count())
                    {
                        for (int iGroup = 0; iGroup < lNumGroups; ++iGroup)
                            if (pGroups[iGroup] == pRoomList->GetRoomNr(0))
                                return true;
                    }
                    break;
                }
                pCurBaseGeom = pCurBaseGeom->Parent();
                group = static_cast<ZGROUP*>(pCurBaseGeom->GetGeom());
                if (InLightGroups(group, lNumGroups, pGroups))
                    return true;
            } while (group->GroupControl() & ZGROUP::LightShinesIn);
            return false;
        }
        else
        {
            pObject = pObject->Parent();
            do
            {
                ZGROUP* group = static_cast<ZGROUP*>(pObject->GetGeom());
                if (InLightGroups(group, lNumGroups, pGroups))
                    return true;
                if (!(group->GroupControl() & ZGROUP::LightShinesIn))
                    break;
                pObject = pObject->Parent();
            } while (pObject);
            return false;
        }
    }
    return false;
}

// GetLightsRecur uses a signed count and the direct walk uses an unsigned count.
template<class Count>
static inline void AddLightForObject(unsigned int* pCatch, Count& iLights,
    const ZBaseGeom* pObject, ZBaseGeom* pBaseGeom)
{
    ZGROUP* aGroups[LightGroupCapacity];
    int lNumGroups = FindLightTopGroups(pBaseGeom, aGroups);
    if (IsObjectAffectedByLight(pObject, lNumGroups, aGroups))
        pCatch[iLights++] = CListUser::MemberWord(pBaseGeom);
}

void ZBaseGeom::UpdateLightListForGeom()
{
    CListUser* pListUser = Engine()->GetListUser();
    if (!pListUser)
    {
        SetControl(0, BaseGeomControl::LightListDirty);
        return;
    }
    if (m_lControl & BaseGeomControl::OwnerDraw)
    {
        SetControl(0, BaseGeomControl::LightListDirty);
        return;
    }

    unsigned int iMaxElems;
    unsigned int* pCatch = pListUser->GetCatchBuffer(&iMaxElems);
    ZROOM* pRoom = (m_lControl & BaseGeomControl::DynamicMask)
        ? GetDynamicOwner() : static_cast<ZROOM*>(m_pExtraGeom->m_pBaseGeom->GetOwner(true));

    M33 m;
    V3 vCen;
    mreset(m);
    vcpy(vCen, m_vCen);
    GetRootMatPos(m, vCen);
    pRoom->m_pBaseGeom->GetLocalMatPos(m, vCen);

    ZBaseGeom* aHits[LightHitCapacity];
    unsigned int lNumHits = Collision()->GetGeomsInBoxLocal(aHits, aHits + LightHitCapacity,
        pRoom, GT_Lights, m, vCen, m_vSize, -1, true, true, true);
    unsigned int iLights = 0;
    for (unsigned int iHit = 0; iHit < lNumHits; ++iHit)
    {
        ZBaseGeom* pLightBaseGeom = aHits[iHit];
        unsigned int lightControl = pLightBaseGeom->m_lControl;
        if (lightControl & BaseGeomControl::Inactive)
            continue;
        unsigned int lType = pLightBaseGeom->GetType();
        if (lType & GeomType::Light)
        {
            if (pLightBaseGeom->m_uListID)
                AddLightForObject(pCatch, iLights, this, pLightBaseGeom);
        }
        else if ((lightControl & BaseGeomControl::Dynamic) && (lType & GeomType::Group) &&
                 (static_cast<ZGROUP*>(pLightBaseGeom->GetGeom())->GroupControl() & ZGROUP::ContainsLight))
            iLights = GetLightsRecur(iLights, pCatch, this, pLightBaseGeom);
    }
    if (iLights > MaxLightsPerGeom)
    {
        REH2_UPRINTF_ONCE("WARNING: Geom '%s' is hit by %d lights! Truncating list to %d lights!",
            Name(), iLights, MaxLightsPerGeom);
        iLights = MaxLightsPerGeom;
    }
    pListUser->AnalyzeCatch(iLights, this);
    SetControl(0, BaseGeomControl::LightListDirty);
}

int __fastcall GetLightsRecur(int iLights, unsigned int* pCatch,
    const ZBaseGeom* pObject, ZBaseGeom* pBaseGeom)
{
    unsigned int lType = pBaseGeom->GetType();
    if (lType & GeomType::Group)
    {
        ZBaseGeom* pBaseGeom2 = static_cast<ZGROUP*>(pBaseGeom->GetGeom())->m_first;
        while (pBaseGeom2)
        {
            if (!(pBaseGeom2->Control() & BaseGeomControl::NotVisible))
                iLights = GetLightsRecur(iLights, pCatch, pObject, pBaseGeom2);
            pBaseGeom2 = pBaseGeom2->Next;
        }
    }
    else if ((lType & GeomType::Light) && pBaseGeom->ListId())
    {
        AddLightForObject(pCatch, iLights, pObject, pBaseGeom);
    }
    return iLights;
}
#pragma auto_inline(on)

// VC6 inlines this classifier in the room walk and emits a standalone copy.
eBaseGeomListTypes __fastcall GetBaseGeomListType(unsigned int lGeomType, unsigned int lControl)
{
    if (lGeomType & GeomType::StdObj)
    {
        if (lGeomType == ZGATE::TypeID)
            return BGLT_Other;
        if (lGeomType == ZBOUND::TypeID)
            return BGLT_Other;
        if (lGeomType == ZSNDOBJ::TypeID)
            return BGLT_Other;
        return BGLT_StdObj;
    }
    if (lGeomType & GeomType::Group)
        return BGLT_Group;
    if (lGeomType & GeomType::Light)
        return BGLT_Light;
    return BGLT_Other;
}

// SLUS zero word. Its Windows presence, type and position are inferred.
int Link_BaseGeom = 0;
