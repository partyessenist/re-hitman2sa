#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\camera\\hm2binocularcam.cpp"

#include "hitman2/camera/hm2binocularcam.h"
#include "engine/geomsbase/zroom.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/dblk_inline.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

#include "hitman2/camera/hm2overlay_inline.h"

__declspec(dllexport) ZGEOMCLASSINFO ZHM2BinocularCamera_ClassInfo("ZHM2BinocularCamera", sizeof(ZHM2BinocularCamera), "ZCAMERA",
    ZHM2BinocularCamera::TypeID, 0, 0, ZGEOMAllocator<ZHM2BinocularCamera>::AllocOne);

ZHM2BinocularCamera::ZHM2BinocularCamera(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCAMERA(info, name, base)
{
    float viewport[4];
    FullViewport(viewport);
    SetViewport(viewport);
    m_clearMode = ZCAMERA::PreserveColor;
    m_overlay = 0;
    m_compass = 0;
    m_zoomDisplay = 0;
    m_distanceDisplay = 0;
    m_shutterA = 0;
    m_shutterB = 0;
    m_shutterWave = 0;
    m_sound = 0;
    m_endShutterWave = 0;
    m_zoomInWave = 0;
    m_zoomOutWave = 0;
    m_activeA = m_activeB = false;
    m_soundRef = 0;
    m_endShutterSoundRef = 0;
    m_flags |= ZCAMERA::IgnoreGates | ZCAMERA::DisableFog | ZCAMERA::SkipPlaneCulling;
    m_setNumber = REH2_REGISTER_MESSAGE("MSG_SETNUMBER", 50);
}

void ZHM2BinocularCamera::HideOverlay(bool hide)
{
    HideCameraOverlay(this, m_overlay, hide);
}

void ZHM2BinocularCamera::CopyDataBlock(DBLK* block)
{
    m_classInfo = &ZHM2BinocularCamera_ClassInfo;
    ZCAMERA::CopyDataBlock(block);
    block->Get(&m_overlay, 1);
    block->Get(&m_compass, 1);
    block->Get(&m_zoomDisplay, 1);
    block->Get(&m_distanceDisplay, 1);
    block->Get(&m_shutterA, 1);
    block->Get(&m_shutterB, 1);
    block->Get(&m_shutterWave, 1);
    m_sound = 0;
    m_endShutterWave = 0;
    m_zoomInWave = 0;
    m_zoomOutWave = 0;
    ReadOptionalSoundRef(block, m_sound);
    ReadOptionalSoundRef(block, m_endShutterWave);
    ReadOptionalSoundRef(block, m_zoomInWave);
    ReadOptionalSoundRef(block, m_zoomOutWave);
    block->NextBlock();
}

void ZHM2BinocularCamera::InitDistToOverlay()
{
    m_distanceA = m_distanceB = 480.0f;
}

void ZHM2BinocularCamera::StartShutter()
{
    ZGEOM* shutter = g_pSysInterface->m_engine->GeomRefToPtr(m_shutterB);
    if (shutter)
    {
        m_activeA = true;
        shutter->MakeActive();
        shutter->SendCommand(REH2_REGISTER_MESSAGE("Activate", 100), 0, 0);
    }
    shutter = g_pSysInterface->m_engine->GeomRefToPtr(m_shutterA);
    if (shutter)
    {
        m_activeB = true;
        shutter->MakeActive();
        shutter->SendCommand(REH2_REGISTER_MESSAGE("Activate", 106), 0, 0);
    }
    PlaySound(m_shutterWave);
}

// Present on PS2 and in the earlier Windows build. No separate retail
// bodies have been identified for these seven methods.
inline void ZHM2BinocularCamera::EndShutter()
{
    if (!m_activeB && !m_activeA)
        m_endShutterSoundRef = PlaySound(m_endShutterWave);
}

inline void ZHM2BinocularCamera::StartZoomIn()
{
    StopZoomSounds();
    m_zoomSoundRef = PlaySound(m_zoomInWave);
}

inline void ZHM2BinocularCamera::StartZoomOut()
{
    StopZoomSounds();
    m_zoomSoundRef = PlaySound(m_zoomOutWave);
}

inline void ZHM2BinocularCamera::StopZoomSounds()
{
    StopSound(m_zoomSoundRef);
}

inline void ZHM2BinocularCamera::StopZoom()
{
    StopZoomSounds();
}

inline void ZHM2BinocularCamera::TurnOffCamera()
{
    StopZoom();
    StopSound(m_soundRef);
    StopSound(m_endShutterSoundRef);
}

inline void ZHM2BinocularCamera::StopSound(SREF& ref)
{
    StopOverlaySound(ref);
}

SREF ZHM2BinocularCamera::PlaySound(int wave)
{
    return PlayOverlaySound(wave);
}

void ZHM2BinocularCamera::SetCompass(float* matrix)
{
    ZGEOM* compass = g_pSysInterface->m_engine->GeomRefToPtr(m_compass);
    if (compass)
    {
        float target[9], current[9], result[9];
        target[6] = matrix[6];
        target[7] = -matrix[8];
        target[8] = 0.0f;
        target[3] = 0.0f;
        target[4] = 0.0f;
        target[5] = -1.0f;
        target[0] = matrix[8];
        target[1] = matrix[6];
        target[2] = 0.0f;
        compass->m_pBaseGeom->GetMat(current);
        mpul(result, current, target, g_pSysInterface->m_frameDelta * 5.0f);
        compass->SetMat(result);
    }
}

void ZHM2BinocularCamera::SetZoomLvl(float zoom)
{
    ZGEOM* display = g_pSysInterface->m_engine->GeomRefToPtr(m_zoomDisplay);
    if (display)
        SendCommand(display, m_setNumber, (void*)(int)(zoom * 100.0f));
}

void ZHM2BinocularCamera::SetDistance(float distance)
{
    int number = (int)(distance * 0.1f);
    if (number > 9999)
        number = 9999;
    ZGEOM* display = g_pSysInterface->m_engine->GeomRefToPtr(m_distanceDisplay);
    if (display)
        SendCommand(display, m_setNumber, (void*)number);
}

void ZHM2BinocularCamera::Update(ZRender* render, BlkMem* memory)
{
    PositionCameraOverlay(this, m_overlay, m_distanceA);
    ZCAMERA::Update(render, memory);
}

void ZHM2BinocularCamera::ClassFrameUpdate()
{
    ZGEOM::ClassFrameUpdate();
}

void ZHM2BinocularCamera::ClassInit()
{
}

void ZHM2BinocularCamera::ClassInit2()
{
    float viewport[4];
    FullViewport(viewport);
    SetViewport(viewport);
    m_clearMode = ZCAMERA::PreserveColor;
    SetCameraRoot(m_overlay);
    m_activeA = m_activeB = false;
    HideOverlay(true);
    ZGEOM* compass = g_pSysInterface->m_engine->GeomRefToPtr(m_compass);
    if (compass)
    {
        ZGEOM* parent = compass->Parent();
        mreset(m_compassMatrix);
        parent->GetRootMat(m_compassMatrix);
    }
}

bool ZHM2BinocularCamera::Save(ZSaveGame* save)
{
    if (!ZCAMERA::Save(save))
        return false;
    *save << m_activeA;
    *save << m_activeB;
    *save << m_zoomSoundRef;
    *save << m_soundRef << m_endShutterSoundRef;
    *save << m_compassMatrix;
    return true;
}

bool ZHM2BinocularCamera::Load(ZLoadGame* load)
{
    if (!ZCAMERA::Load(load))
        return false;
    *load >> m_activeA;
    *load >> m_activeB;
    *load >> m_zoomSoundRef;
    *load >> m_soundRef >> m_endShutterSoundRef;
    *load >> m_compassMatrix;
    InitDistToOverlay();
    return true;
}
