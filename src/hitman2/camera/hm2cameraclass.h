#ifndef REH2_HM2CAMERACLASS_H
#define REH2_HM2CAMERACLASS_H

#include "engine/geomsbase/zcamera.h"

class ZHITMAN2;
class ZHM2BaseCamera;

#pragma pack(push, 1)
class ZHM2CameraClass : public ZCAMERA
{
public:
    enum { TypeID = 0x400424 };
    ZHM2CameraClass(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZHM2CameraClass();
    virtual void CopyData(const ZGEOM* source);
    virtual void CopyDataBlock(DBLK* block);
    virtual void ClassInit2();
    virtual void Update(ZRender* render, BlkMem* memory);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);

    ZHM2BaseCamera* m_controller;
    REF m_contact;
    ZHITMAN2* m_hitman;
};
#pragma pack(pop)

#endif
