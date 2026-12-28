#ifndef REH2_HM2SNIPERCAM_H
#define REH2_HM2SNIPERCAM_H

#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/zrunmatposanim.h"

struct HM2SniperScopeInfo;

#pragma pack(push, 1)
class ZHM2SniperCamera : public ZCAMERA
{
public:
    enum { TypeID = 0x40041c };
    ZHM2SniperCamera(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void CopyDataBlock(DBLK* block);
    virtual void Update(ZRender* render, BlkMem* memory);
    virtual void ClassInit();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);

    void HideOverlay(bool hide);
    void InitDistToOverlay();
    void BumpOverlayDist(float scale);
    void StartZoomShutter();
    void EndZoomShutter();
    void Initialize(const HM2SniperScopeInfo* info, unsigned int ref);

    float m_unknown_0192[3];
    float m_unknown_019e[3];
    float m_unknown_01aa;
    float m_unknown_01ae;
    // Inferred from BumpOverlayDist, OrientViewer and the zoom shutter commands.
    float m_overlayDistance;
    float m_baseOverlayDistance;
    TIMETYPE m_bumpTime;
    TIMETYPE m_time;
    bool m_zoomShutterActive;
    ZGEOM* m_scopeCamera;
    ZRunMatPosAnim m_animation;
    CHUNKFILE* m_keys;
    unsigned int m_overlay;
    unsigned int m_shutter;
    unsigned int m_indicator;
    unsigned int m_zoomShutterWave;
    unsigned int m_distanceDisplay;
    M33 m_matrixA;
    V3 m_positionA;
    bool m_fovSent;
    float m_matrixB[9];
    float m_positionB[3];
};
#pragma pack(pop)

#endif
