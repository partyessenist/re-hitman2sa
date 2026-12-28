#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\camera\\hm2nightvisioncamera.cpp"

#include "hitman2/camera/hm2nightvisioncamera.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/zstdlib/dblk_inline.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "hitman2/camera/hm2overlay_inline.h"

__declspec(dllexport) ZGEOMCLASSINFO ZHM2NightvisionCamera_ClassInfo("ZHM2NightvisionCamera", sizeof(ZHM2NightvisionCamera),
    "ZCAMERA", ZHM2NightvisionCamera::TypeID, 0, 0, ZGEOMAllocator<ZHM2NightvisionCamera>::AllocOne);

ZHM2NightvisionCamera::ZHM2NightvisionCamera(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCAMERA(info, name, base)
{
    float viewport[4];
    FullViewport(viewport);
    SetViewport(viewport);
    m_clearMode = ZCAMERA::PreserveColor;
    m_overlay = 0;
    m_soundA = 0;
    m_soundB = 0;
    m_soundRefA = 0;
    m_soundRefB = 0;
    m_flags |= ZCAMERA::IgnoreGates | ZCAMERA::SkipPlaneCulling;
    m_disabled = false;
    m_setNumber = REH2_REGISTER_MESSAGE("MSG_SETNUMBER", 46);
}

void ZHM2NightvisionCamera::HideOverlay(bool hide)
{
    HideCameraOverlay(this, m_overlay, hide);
}

void ZHM2NightvisionCamera::CopyDataBlock(DBLK* block)
{
    m_classInfo = &ZHM2NightvisionCamera_ClassInfo;
    ZCAMERA::CopyDataBlock(block);
    block->Get(&m_overlay, 1);
    m_soundA = 0;
    m_soundB = 0;
    ReadOptionalSoundRef(block, m_soundA);
    ReadOptionalSoundRef(block, m_soundB);
    block->NextBlock();
}

void ZHM2NightvisionCamera::InitDistToOverlay()
{
    m_distance = 820.0f;
}

// SLUS and the earlier EXE retain these three definitions.
inline void ZHM2NightvisionCamera::TurnOffCamera()
{
    StopSound(m_soundRefA);
    StopSound(m_soundRefB);
}

inline void ZHM2NightvisionCamera::StopSound(SREF& ref)
{
    StopOverlaySound(ref);
}

inline SREF ZHM2NightvisionCamera::PlaySound(unsigned int wave)
{
    return PlayOverlaySound(wave);
}

void ZHM2NightvisionCamera::Update(ZRender* render, BlkMem* memory)
{
    if (!m_disabled)
    {
        PositionCameraOverlay(this, m_overlay, m_distance);
        ZCAMERA::Update(render, memory);
    }
}

static inline void RegisterNightVision(ZBaseGeom* base)
{
    SetSceneGeomRef("rNightVisionCamera", base);
}

void ZHM2NightvisionCamera::ClassFrameUpdate()
{
    ZGEOM::ClassFrameUpdate();
}

void ZHM2NightvisionCamera::ClassInit()
{
    RegisterNightVision(m_pBaseGeom);
}

void ZHM2NightvisionCamera::ClassInit2()
{
    float viewport[4];
    FullViewport(viewport);
    SetViewport(viewport);
    m_clearMode = ZCAMERA::PreserveColor;
    SetCameraRoot(m_overlay);
    HideOverlay(true);
}

bool ZHM2NightvisionCamera::Save(ZSaveGame* save)
{
    if (!ZCAMERA::Save(save))
        return false;
    save->Add(&m_overlay, 4);
    save->Add(&m_soundA, 4);
    save->Add(&m_soundB, 4);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_camera);
    return true;
}

bool ZHM2NightvisionCamera::Load(ZLoadGame* load)
{
    RegisterNightVision(m_pBaseGeom);
    if (!ZCAMERA::Load(load))
        return false;
    load->Get(&m_overlay, 4);
    load->Get(&m_soundA, 4);
    load->Get(&m_soundB, 4);
    unsigned int ref;
    *load >> ref;
    m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    InitDistToOverlay();
    return true;
}
