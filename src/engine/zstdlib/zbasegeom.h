#ifndef REH2_ZBASEGEOM_H
#define REH2_ZBASEGEOM_H

#include "engine/ref.h"
#include "zmath_types.h"

class ZSaveGame;
class ZLoadGame;
class ZGEOM;
class ZGROUP;
class ZTreeGroup;
class MYSTR;
class ZRender;
class ZCAMERA;
struct CQuadtreeObj;
class ZROOM;

struct SBaseGeomExtraData
{
    REF m_lGeomRef;
};

struct SBaseGeomRoomList
{
    enum { MaxRooms = 6, MaxRoomPcts = 3 };

protected:
    ZROOM* m_pRooms[MaxRooms];
    ZROOM* m_pMainRoom;
    unsigned char m_cNrRooms;
    unsigned char m_cRoomPcts[MaxRoomPcts];

public:
    void Init();
    bool IsFull() { return m_cNrRooms >= MaxRooms; }
    unsigned int SpaceLeft() { return MaxRooms - m_cNrRooms; }
    bool Add(ZROOM* pRoom, float fPct);
    bool Set(unsigned int lRoomNr, ZROOM* pRoom, float fPct);
    void Remove(ZROOM* pRoom);
    bool Exists(ZROOM* pRoom);
    unsigned int Count() { return m_cNrRooms; }
    __forceinline ZROOM* GetRoomNr(unsigned int index)
    {
        return index < m_cNrRooms ? m_pRooms[index] : 0;
    }
    unsigned char GetRoomPct(unsigned int index)
    {
        if (index >= MaxRoomPcts)
            return 0;
        return m_cRoomPcts[index];
    }
    ZROOM** GetRoomList() { return m_pRooms; }
    void SetMainRoom(ZROOM* pRoom) { m_pMainRoom = pRoom; }
    ZROOM* GetMainRoom() { return m_pMainRoom; }
};

// Provisional low-byte masks from ZStdObjParameters, ZGroupParameters
// and the line and strip queries. Coli3 also permits shot penetration.
struct GeomCollision
{
    enum
    {
        Background = 1,
        Shot = 2,
        Coli3 = 4,
        Sight = 0x10,
        Hero = 0x20,
        Camera = 0x40
    };
};

// Provisional ZBaseGeom::Control names from the corresponding SLUS
// setters and Windows consumers. ZGROUP::GroupControl is independent.
namespace BaseGeomControl
{
    enum
    {
        CollisionMask = 0xff,
        Stairs = 0x100,
        NearGate = 0x200,
        Inactive = 0x400,
        Hidden = 0x800,
        InDrawSet = 0x1000,
        Invisible = 0x2000,
        AutoRoomAssign = 0x4000,
        RealtimeLight = 0x8000,
        CastShadows = 0x10000,
        ReceiveShadows = 0x20000,
        Dynamic = 0x40000,
        ExpandTreeBounds = 0x80000,
        SaveGeometry = 0x100000,
        OwnerDraw = 0x200000,
        HasGate = 0x400000,
        EventsInitialized = 0x800000,
        LightingDirty = 0x1000000,
        LightListDirty = 0x2000000,
        FreeSlot = 0x4000000,
        StaticStorage = 0x8000000,
        TraversalMarker = 0x10000000,
        MoveQueued = 0x20000000,
        HasDynamicParent = 0x40000000,
        Deleting = 0x80000000,

        InactiveOrHidden = Inactive | Hidden,
        NotVisible = InactiveOrHidden | Invisible,
        ExcludedFromRoomLists = InactiveOrHidden | OwnerDraw,
        InactiveOrInvisible = Inactive | Invisible,
        ShadowReceiverMask = InDrawSet | ReceiveShadows,
        LightChanges = LightingDirty | LightListDirty,
        DynamicMask = Dynamic | HasDynamicParent,
        DynamicOrOwnerDraw = DynamicMask | OwnerDraw
    };
}

// Provisional category masks for GetType(), independent of Control().
// GetBaseGeomListType additionally excludes three exact class IDs.
namespace GeomType
{
    enum
    {
        Group = 0x100000,
        StdObj = 0x200000,
        Camera = 0x400000,
        Light = 0x800000,
        StdObjOrLight = StdObj | Light
    };
}

enum eBaseGeomListTypes
{
    BGLT_Group, BGLT_StdObj, BGLT_Light, BGLT_Other,
    BGLT_Dummy5, BGLT_Dummy6, BGLT_Dummy7, BGLT_Dummy8, BGLT_SIZE
};

// PS2 0x3ce640 takes both arguments and classifies by type alone.
eBaseGeomListTypes __fastcall GetBaseGeomListType(unsigned int lGeomType, unsigned int lControl);

enum eGlobalTreeType
{
    GT_None = -1, GT_StdObjs, GT_Lights, GT_Gates, GT_Groups, GT_TreeGroups, GT_SIZE
};

// PS2 zbasegeom.cpp FDR 1761, type 659. Windows uses the same offsets
// for the transform, control word, bounds and two geometry pointers.
class ZBaseGeom
{
public:
    ZBaseGeom();
    ~ZBaseGeom();
    void SaveCleanup(bool bBeforeSave);
    bool Save(ZSaveGame* pSaveGame);
    bool Load(ZLoadGame* pLoadGame);
    void Load2();
    void Load3();

    void AttachToRoomsDrawLists(ZROOM*);
    void DetachFromRoomsDrawLists(ZROOM*);
    bool RequestCustomDraw();
    void* operator new(unsigned int);
    void operator delete(void* Ptr);
    void operator delete[](void*);
    // ConstructorCall uses caller-owned storage. The Windows unwind is empty.
    void* operator new(unsigned int, void*);
    void operator delete(void*, void*) {}

    void ClassInit();
    void ClassInit2();
    void AttachToDynamicContainer();
    void DetachFromDynamicContainer(ZGROUP* pOldParent);
    void SetMainRoom(ZROOM* pRoom);
    void ClearMainRoom();
    void DynamicPosChanged();
    void SetParent(ZBaseGeom* pParent);
    ZBaseGeom* Parent() const { return m_pParent; }
    ZGROUP* ParentGroup() const;
    ZROOM* GetOwnerRoom();
    ZGROUP* GetOwner(bool bCheckWorldGroups) const;

    void MakeInactive();
    void MakeActive();
    bool Active() const { return !(m_lControl & BaseGeomControl::Inactive); }

    unsigned int GetType() const;
    M33p Mat() const { return const_cast<M33p>(m_mMat); }
    V3p Pos() const { return const_cast<V3p>(m_vPos); }
    V3p Cen() const { return const_cast<V3p>(m_vCen); }
    V3p Size() const { return const_cast<V3p>(m_vSize); }
    unsigned int Prim() const { return m_lPrim; }
    void SetPrim(unsigned int lPrim);
    unsigned short DrawId() const { return m_lDrawId; }
    enum { ListOwnerDraw = 0x80000000 };
    unsigned int ListId() const { return m_uListID; }
    void SetListId(unsigned int id) { m_uListID = id; }
    void SetListOwnerDraw(bool enabled)
    {
        if (enabled)
            m_uListID |= ListOwnerDraw;
        else
            m_uListID &= ~ListOwnerDraw;
    }

    bool GetParentBox(float* Cen1, float* Size1);
    void GetRootBox(float* vCen, float* vSize);
    void AdjustMinMax(ZBaseGeom* pChildBaseGeom);
    void CalcCenSize(bool bCalledByZGEOM);
    bool ChkUpdateMinMax();
    void CalcMaxMin();
    void ForceCalcMaxMin();
    bool DisableParentBoundAdjust();

    void Hide(bool bHide);
    void Invisible(bool bInvisible);
    void HideRecursive(bool bHide);
    void Freeze(bool OnOff);
    void Display(bool OnOff);
    void Select(bool OnOff);
    void DispBound(bool OnOff);

    void SetRndMat();
    void SetMat(const float* m0);
    void SetMatSimple(const float* m0);
    void SetPos(const float* p0);
    void SetPosSimple(const float* p0);
    void SetMatPos(const float* m0, const float* p0);
    void SetMatPosSimple(const float* m0, const float* p0);
    void SetRootPos(const float* RTPos);
    void SetRootTM(const float* RTMat, const float* RTPos);
    void CopyMatPos(const ZBaseGeom* pSource);
    void CopyCenSizeRadius(const ZBaseGeom* pSource);
    void CopyData(const ZBaseGeom* Source);
    void CopyGeometry(const ZBaseGeom* source);

    void SetSize(float t1, float t2, float t3);
    void SetCen(float t1, float t2, float t3);
    void SetCenSimple(const float* p0);
    void SetRadius(float t1);
    void SetRadiusSimple(float t1);
    void SetCen(const float* p0);
    void SetSize(const float* s0) { SetSizeSimple(s0); }
    void SetSizeSimple(const float* s0);

    void SetControlDirect(unsigned int lAddBits, unsigned int lRemBits)
    {
        m_lControl = (m_lControl & ~lRemBits) | lAddBits;
    }
    void SetControl(unsigned int lAddBits, unsigned int lRemBits);
    void ChangeColiBits(unsigned int lAddBits, unsigned int lRemBits);
    void ModifyControl(int AddBits, int RemoveBits) { SetControl(AddBits, RemoveBits); }
    unsigned int Control() const { return m_lControl; }
    unsigned int GeomControl() const;
    void SetGeomControl(unsigned int lAddBits, unsigned int lRemBits);
    void MakeDynamic(bool bDynamic);
    void SetAutoRoomAssign(bool bAssign);
    void SetOwnerDraw(bool bOwnerDraw);
    void SetUpdateLight(bool enabled)
    {
        SetControlDirect(enabled ? BaseGeomControl::LightingDirty : 0, BaseGeomControl::LightingDirty);
    }
    bool UpdateLight() const { return (m_lControl & BaseGeomControl::LightingDirty) != 0; }
    void SetDynamicParent(ZBaseGeom* pDynamicParent);
    void RemoveDynamicParent();

    V1 GetRadius() const { return m_fRadius; }
    void GetSize(float* s0) const;
    void GetCen(float* p0) const;
    void GetPos(float* p0) const;
    void GetMat(float* m0) const;
    void GetMatPos(float* m0, float* p0) const;
    void GetLocalMatPos(float* m0, float* p0) const;
    void GetRootMatPos(float* m0, float* p0) const;
    void GetRootTM(float* RTMat, float* RTPos) const;
    void GetLocalPoint(float* v0) const;
    void GetLocalVect(float* v0) const;
    void GetLocalPointVect(float* p0, float* v0) const;
    void GetLocalMat(float* m0) const;
    void GetRootPoint(float* v0) const;
    void GetRootVect(float* v0) const;
    void GetRootPointVect(float* p0, float* v0) const;
    void GetRootMat(float* m0) const;
    void Zvmtmul(float* v0) const;
    void Zvmmul(float* v0) const;

    void DrawHelpers(ZRender* pDrawBuffer, ZCAMERA* pZCamera, const float* m0,
        const float* p0, bool bCalledByZGEOM);
    void Draw(ZRender* pDrawBuffer, ZCAMERA* pZCamera, const float* m0,
        const float* p0, bool bCalledByZGEOM);
    void CreateUniquePrim();
    bool CheckPointInside(const float* p0, float fDotDist);
    bool IsDerivedFrom(unsigned int Type) const;
    bool CheckIfParent(ZGROUP* pGroup);
    ZTreeGroup* GetTreeGroup() const;
    ZTreeGroup* GetStaticTreeGroup() const;
    ZTreeGroup* GetDynamicTreeGroup() const;
    bool ChkEvents() const;
    bool WantCameraMsg() const;
    int CallEvents(int Type, void* Param1, int Param2, ZGEOM* pCaller);
    MYSTR CalcTotalName(bool bRoot) const;
    const char* Name() const;
    ZGEOM* GetGeom() const { return m_pExtraGeom; }
    void SendCommand(unsigned short, void*, ZGEOM*);
    void SendCommandRecursive(unsigned short, void*, ZGEOM*);
    eGlobalTreeType GetBoundTreeType();
    ZROOM* GetDynamicOwner();

    void FreeRoomList();
    void AssignToRooms();
    ZBaseGeom* GetDynamicParent();
    unsigned int SpaceLeftInRoomList();
    void AddToRoomList(ZROOM* pRoom, float fPct);
    void RemoveFromRoomList(ZROOM* pRoom);
    void LightNotifyPotentialDetachment(bool bIncrease);
    void FixLightList();
    void UpdateLightListForLight();
    void UpdateLightListForGeom();

    ZBaseGeom* GetPrev();
    void SetPrev(ZBaseGeom* pBaseGeom);
    __forceinline ZBaseGeom* GetDynamicParentPtr();
    void SetDynamicParentPtr(ZBaseGeom* pBaseGeom);
    SBaseGeomRoomList* GetRoomList() const;
    SBaseGeomRoomList* GetRoomListPtr() const;
    void SetRoomList(SBaseGeomRoomList* pRoomList);
    unsigned int GetEnvironmentLights(ZBaseGeom** pEnvironmentLightList,
        unsigned char* pPcts, unsigned int lMaxNrLights, bool bCharacter);

private:
    void AutoAssignToRooms();
    void AdjustRoomList(float* pRoomPcts, ZROOM** InnerRoomList, unsigned int lNrInnerRooms);

protected:
    M33 m_mMat;
    V3 m_vPos;
    V3 m_vCen;
    unsigned int m_lControl;
    V3 m_vSize;
    // Provisional Windows access. Both draw paths pass this field directly.
    friend class ZRender;
    V1 m_fRadius;
    ZBaseGeom* m_pParent;

public:
    ZGEOM* m_pExtraGeom;
    unsigned char m_lPotentialLightListChange;
    unsigned char m_bGeomResourceNr;
    unsigned short m_lDrawId;
    union
    {
        unsigned short m_iRoomListNr;
        unsigned short m_iDynamicParentNr;
    };
    unsigned short m_iPrev;
    ZBaseGeom* Next;
    CQuadtreeObj* m_pDynId;

protected:
    unsigned int m_lPrim;

public:
    unsigned int m_uListID;
};

#endif
