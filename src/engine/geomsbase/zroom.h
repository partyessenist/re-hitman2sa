#ifndef REH2_ZROOM_H
#define REH2_ZROOM_H

#include "ztreegroup.h"

// Partial Windows layout. Unidentified slots retain their byte offsets.
#pragma pack(push, 1)
struct SDrawRoom;
class ZROOM : public ZTreeGroup
{
public:
    enum { TypeID = 0x100021 };
    // Temporary query bits are independent of bNotInRoomTree.
    enum
    {
        InRoomQuery = 1,
        GateOrdered = 2,
        ExcludedFromRoomTree = 4,
        QueryFlags = InRoomQuery | GateOrdered
    };
    ZROOM(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZROOM();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void ClassInit();
    void FreeGeomsLists();
    void FreeDynamicGeomList();
    virtual void AttachGeom(ZBaseGeom* geom, bool update, bool adjust);
    virtual void AttachGeom(ZGEOM* geom, bool update, bool adjust);
    virtual void DetachGeom(ZBaseGeom* geom, bool update);

    void SetFogColor(unsigned int color);
    void SetAttachedDrawBaseGeom(ZBaseGeom* geom);
    virtual unsigned int GetEnv();
    virtual void SetEnvironment(ZBaseGeom* pEnvironment);
    virtual ZBaseGeom* GetEnvironment();
    virtual void RemoveGate(unsigned int gate);
    virtual void LinkGate(unsigned int gate);
    virtual ZROOM* CalcBestRoom(unsigned int parent, const float* matrix, const float* position, const float* size);
    virtual bool AddDynamicGeomToRoom(ZBaseGeom* geom);
    virtual void RemoveDynamicGeomFromRoom(ZBaseGeom* geom);

    virtual ZBaseGeom** GetDynamicDrawGeomsLists(ZBaseGeom** out, ZBaseGeom** end) const;
    virtual ZBaseGeom** GetDynamicDrawGeomsListsNoRoomAssignGeoms(ZBaseGeom** out, ZBaseGeom** end) const;
    virtual void SetRoomControl(unsigned int add, unsigned int remove);
    virtual unsigned int RoomControl();
    virtual ZBaseGeom** GetDynamicLightsInRoom(ZBaseGeom** out, ZBaseGeom** end);
    virtual ZBaseGeom** GetStaticPrimDrawGeomsListsRecur(ZBaseGeom** out, ZBaseGeom** end);
    virtual ZBaseGeom** GetStaticCustomDrawGeomsListsRecur(ZBaseGeom** out, ZBaseGeom** end);
    virtual ZBaseGeom** GetStaticLightsRecur(ZBaseGeom** out, ZBaseGeom** end);
    virtual bool NotInRoomTree();

    SDrawRoom* m_drawRoom;
    unsigned int m_soundGraphId;
    unsigned int m_roomRef;  // Sound environment used by GetEnv(), separate from GetEnvironment().
    unsigned int m_unknown_008f;
    unsigned int m_fogColor;
    REFTAB* m_gates;
    REFTAB* m_dynamic;
    unsigned int m_roomControl;
    ZBaseGeom* m_environment;
    unsigned int m_staticCustomDrawList;
    unsigned int m_staticPrimDrawList;
    unsigned int m_dynamicDrawList;
    unsigned int m_attachedDrawRef;
};
#pragma pack(pop)

#endif
