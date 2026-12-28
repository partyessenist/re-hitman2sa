#ifndef REH2_ZLIST_H
#define REH2_ZLIST_H

#include "zgeom.h"

class REFTAB;
struct MeshNrs;

class ZLIST : public ZGEOM
{
public:
    enum { TypeID = 0x800001a };

    ZLIST(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZLIST();
    virtual void ClassInit();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CalcCenSize();
    virtual bool DisableParentBoundAdjust();
    virtual bool CheckPointInside(const float* point, float margin) const;

    virtual void SendCommandRecursive(unsigned short command, void* data, ZGEOM* sender);

    virtual void AddGeom(unsigned int ref);
    virtual void AddGeom(ZGEOM* geom);
    virtual void RemoveGeom(unsigned int ref);
    virtual void RemoveGeom(ZGEOM* geom);
    virtual void AddNotifyGeom(unsigned int ref, unsigned short onAdd, unsigned short onRemove);
    virtual void RemoveNotifyGeom(unsigned int ref);
    virtual void NotifyList(unsigned int ref, bool added);
    virtual bool AddMeshNrs(MeshNrs* meshes);
    virtual void GetMembers(REFTAB* members, long mask);
    virtual unsigned int Script_GetRefNr(int index);
    virtual unsigned int Script_GetCount();

    REFTAB* m_refs;
    REFTAB* m_notify;
};

#endif
