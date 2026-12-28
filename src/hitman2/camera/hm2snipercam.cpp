#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\camera\\hm2snipercam.cpp"

#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "hitman2/camera/hm2snipercam.h"
#include "hitman2/camera/hm2sniperscope.h"
#include "engine/geomsbase/zroom.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/zrunmatposanim_inline.h"
#include "hitman2/camera/hm2overlay_inline.h"

__declspec(dllexport) ZGEOMCLASSINFO ZHM2SniperCamera_ClassInfo("ZHM2SniperCamera", sizeof(ZHM2SniperCamera),
    "ZCAMERA", ZHM2SniperCamera::TypeID, 0, 0, ZGEOMAllocator<ZHM2SniperCamera>::AllocOne);

ZHM2SniperCamera::ZHM2SniperCamera(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCAMERA(info, name, base)
{
    m_classInfo = &ZHM2SniperCamera_ClassInfo;
    float viewport[4];
    FullViewport(viewport);
    SetViewport(viewport);
    m_flags |= ZCAMERA::IgnoreGates | ZCAMERA::DisableFog;
    m_overlay = 0;
    m_shutter = 0;
    m_indicator = 0;
    m_distanceDisplay = 0;
    m_zoomShutterActive = false;
    m_fovSent = false;
    m_clearMode = ZCAMERA::PreserveColor;
}

void ZHM2SniperCamera::HideOverlay(bool hide)
{
    HideOverlayGeom(m_overlay, hide);
}

void ZHM2SniperCamera::CopyDataBlock(DBLK* block)
{
    ZCAMERA::CopyDataBlock(block);
    block->Get(&m_zoomShutterWave, 1);
    block->NextBlock();
    float viewport[4];
    FullViewport(viewport);
    SetViewport(viewport);
    m_clearMode = ZCAMERA::PreserveColor;
    m_control |= Displayed | DisplayBounds;
    m_zoomShutterActive = false;
}

void ZHM2SniperCamera::InitDistToOverlay()
{
    m_overlayDistance = m_baseOverlayDistance = 495.0f;
}

void ZHM2SniperCamera::BumpOverlayDist(float scale)
{
    m_overlayDistance = scale * 495.0f;
    m_bumpTime = g_pSysInterface->m_frameTime + 0.05f;
}

void ZHM2SniperCamera::StartZoomShutter()
{
    ZGEOM* shutter = g_pSysInterface->m_engine->GeomRefToPtr(m_shutter);
    if (shutter)
    {
        m_animation.Create(m_keys, g_pSysInterface->m_frameTime, false, 40.0f);
        GetAnimLocalMatPos(shutter, m_matrixA, m_positionA);
        mreset(m_matrixA);
        vset(m_positionA, 0.0f, 0.0f, 0.0f);
        M33 matrix;
        V3 position;
        m_animation.Run(g_pSysInterface->m_frameTime, matrix, position, -1.0f);
        vadd(position, m_positionA);
        shutter->SetMatPos(matrix, position);
        m_zoomShutterActive = true;
        m_fovSent = false;
    }
    if (g_pSysInterface->m_engine->GeomRefToPtr(m_overlay) && m_zoomShutterWave)
        PlayOverlaySound(m_zoomShutterWave);
}

void ZHM2SniperCamera::EndZoomShutter()
{
    m_zoomShutterActive = false;
    SendCommand(m_scopeCamera, REH2_REGISTER_MESSAGE("coolioZOOMREADY", 117), 0);
}

void ZHM2SniperCamera::Update(ZRender* render, BlkMem* memory)
{
    float forward[3], origin[3], matrix[9];
    vset(forward, 0.0f, 0.0f, 1.0f);
    createmat(matrix, forward, 0);
    vset(origin, 0.0f, 0.0f, -m_overlayDistance);
    SetRootTM(matrix, origin);
    ZGEOM* overlay = g_pSysInterface->m_engine->GeomRefToPtr(m_overlay);
    if (overlay)
    {
        float position[3], overlayMatrix[9];
        vset(forward, 0.0f, 0.0f, 1.0f);
        createmat(overlayMatrix, forward, 0);
        vset(position, 0.0f, 0.0f, 0.0f);
        overlay->SetMatPos(overlayMatrix, position);
    }
    if (m_overlayDistance < 495.0f && m_bumpTime.secs <= g_pSysInterface->m_frameTime.secs)
    {
        m_bumpTime = g_pSysInterface->m_frameTime + 0.05f;
        m_overlayDistance += 30.0f;
        if (m_overlayDistance > 495.0f)
            m_overlayDistance = 495.0f;
    }

    if (m_zoomShutterActive)
    {
        V3 position;
        M33 animation, shutterMatrix;
        float frame = m_animation.Run(g_pSysInterface->m_frameTime, animation, position, -1.0f);
        if (!m_fovSent && frame >= 5.0f)
        {
            SendCommand(m_scopeCamera, REH2_REGISTER_MESSAGE("coolioFOV", 170), 0);
            m_fovSent = true;
        }
        vadd(position, m_positionA);
        ApplyAnimRotation(shutterMatrix, animation, m_matrixA);
        g_pSysInterface->m_engine->GeomRefToPtr(m_shutter)->SetMatPos(shutterMatrix, position);
        if (frame < 0.0f)
            EndZoomShutter();
    }

    ZGEOM* indicator = g_pSysInterface->m_engine->GeomRefToPtr(m_indicator);
    if (indicator)
    {
        float current[9], target[9];
        mreset(current);
        ZGEOM* parent = indicator->Parent();
        m_scopeCamera->GetRootMat(current);
        parent->GetRootMat(current);
        vset(target, 0.0f, 0.0f, 1.0f);
        target[6] = -current[6] * current[4];
        target[7] = current[8] / current[4];
        target[8] = 0.0f;
        vnorm(target + 6);
        vcross(target + 3, target, target + 6);
        parent->GetLocalMat(target);
        indicator->SetMat(target);
    }

    ZGEOM* display = g_pSysInterface->m_engine->GeomRefToPtr(m_distanceDisplay);
    if (display)
    {
        int distance = 9999;
        REF ref = ReadSceneCom("MainCamera");
        ZCAMERA* main = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        SScreenSelect select;
        if (main && main->GetScreenSelect(&select, false, GeomCollision::Sight, 0.0f))
        {
            float position[3];
            position[0] = position[1] = position[2] = 0.0f;
            main->GetRootPoint(position);
            vsub(select.p0, position);
            distance = (int)(vlen(select.p0) * 0.1f);
        }
        SendCommand(display, REH2_REGISTER_MESSAGE("MSG_SETNUMBER", 231), (void*)distance);
    }
    ZCAMERA::Update(render, memory);
}

void ZHM2SniperCamera::ClassInit()
{
    HideOverlay(true);
}

void ZHM2SniperCamera::Initialize(const HM2SniperScopeInfo* info, unsigned int ref)
{
    m_overlay = info->overlay;
    m_shutter = info->shutter;
    m_indicator = info->indicator;
    m_distanceDisplay = info->distanceDisplay;
    HideOverlay(false);
    SetCameraRoot(m_overlay);
    ZGEOM* shutter = g_pSysInterface->m_engine->GeomRefToPtr(m_shutter);
    if (shutter)
        m_keys = shutter->GetChunkData(ZRunMatPosAnim::ChunkName);
    if (ref)
        g_pSysInterface->m_engine->GeomRefToPtr(ref);
}

bool ZHM2SniperCamera::Save(ZSaveGame* save)
{
    if (!ZCAMERA::Save(save))
        return false;
    *save << m_unknown_0192 << m_unknown_019e;
    *save << m_unknown_01aa << m_unknown_01ae;
    *save << m_overlayDistance << m_baseOverlayDistance;
    *save << m_bumpTime;
    *save << m_time;
    *save << m_zoomShutterActive;
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_scopeCamera);
    *save << m_overlay;
    *save << m_shutter;
    m_animation.Save(save);
    *save << m_indicator;
    *save << m_distanceDisplay;
    *save << m_matrixA;
    *save << m_positionA;
    *save << m_fovSent;
    *save << m_matrixB;
    *save << m_positionB;
    return true;
}

bool ZHM2SniperCamera::Load(ZLoadGame* load)
{
    if (!ZCAMERA::Load(load))
        return false;
    *load >> m_unknown_0192 >> m_unknown_019e;
    *load >> m_unknown_01aa >> m_unknown_01ae;
    *load >> m_overlayDistance >> m_baseOverlayDistance;
    *load >> m_bumpTime;
    *load >> m_time;
    *load >> m_zoomShutterActive;
    unsigned int ref;
    *load >> ref;
    m_scopeCamera = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *load >> m_overlay;
    *load >> m_shutter;
    ZGEOM* shutter = g_pSysInterface->m_engine->GeomRefToPtr(m_shutter);
    if (shutter)
        m_keys = shutter->GetChunkData('KEYS');
    m_animation.SetChunkFile(m_keys);
    m_animation.Load(load);
    *load >> m_indicator;
    *load >> m_distanceDisplay;
    *load >> m_matrixA;
    *load >> m_positionA;
    *load >> m_fovSent;
    *load >> m_matrixB;
    *load >> m_positionB;
    return true;
}
