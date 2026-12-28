#ifndef REH2_HM2BINOCULARCAM_H
#define REH2_HM2BINOCULARCAM_H

#include "engine/geomsbase/zcamera.h"

#pragma pack(push, 1)
class ZHM2BinocularCamera : public ZCAMERA
{
public:
    enum { TypeID = 0x40041b };
    ZHM2BinocularCamera(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void CopyDataBlock(DBLK* block);
    virtual void Update(ZRender* render, BlkMem* memory);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void ClassFrameUpdate();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);

    void HideOverlay(bool hide);
    void InitDistToOverlay();
    void StartShutter();
    void EndShutter();
    void StartZoomIn();
    void StartZoomOut();
    void StopZoomSounds();
    void StopZoom();
    void TurnOffCamera();
    void StopSound(SREF& ref);
    SREF PlaySound(int wave);
    void SetCompass(float* matrix);
    void SetZoomLvl(float zoom);
    void SetDistance(float distance);

    float m_distanceA;
    float m_distanceB;
    unsigned int m_overlay;
    unsigned int m_compass;
    unsigned int m_zoomDisplay;
    unsigned int m_distanceDisplay;
    unsigned int m_shutterA;
    unsigned int m_shutterB;
    unsigned int m_shutterWave;
    unsigned int m_sound;
    // Inferred from SLUS EndShutter, StartZoomIn and StartZoomOut.
    unsigned int m_endShutterWave;
    unsigned int m_zoomInWave;
    unsigned int m_zoomOutWave;
    bool m_activeA;
    bool m_activeB;
    SREF m_zoomSoundRef;
    SREF m_soundRef;
    SREF m_endShutterSoundRef;
    float m_compassMatrix[9];
    unsigned short m_setNumber;
};
#pragma pack(pop)

#endif
