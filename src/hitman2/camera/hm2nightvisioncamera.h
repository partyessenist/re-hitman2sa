#ifndef REH2_HM2NIGHTVISIONCAMERA_H
#define REH2_HM2NIGHTVISIONCAMERA_H

#include "engine/geomsbase/zcamera.h"

#pragma pack(push, 1)
class ZHM2NightvisionCamera : public ZCAMERA
{
public:
    enum { TypeID = 0x40041f };
    ZHM2NightvisionCamera(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void CopyDataBlock(DBLK* block);
    virtual void Update(ZRender* render, BlkMem* memory);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void ClassFrameUpdate();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);

    void HideOverlay(bool hide);
    void InitDistToOverlay();
    void TurnOffCamera();
    void StopSound(SREF& ref);
    SREF PlaySound(unsigned int wave);

    bool m_disabled;
    float m_distance;
    ZCAMERA* m_camera;
    unsigned int m_overlay;
    unsigned int m_soundA;
    unsigned int m_soundB;
    SREF m_soundRefA;
    SREF m_soundRefB;
    unsigned short m_setNumber;
};
#pragma pack(pop)

#endif
