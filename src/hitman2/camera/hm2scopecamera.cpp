#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\camera\\hm2scopecamera.cpp"

#include "engine/ref.h"
#include "engine/timetype_math.inl"
#include "hitman2/camera/hm2binocularcam.h"
#include "hitman2/camera/hm2snipercam.h"
#include "hitman2/camera/hm2sniperscope.h"
#include "engine/system/sysinput.h"
#include "engine/system/cconfiguration.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/drawing/renderbase.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/baseevent.h"
#include "hitman2/characters/hitmanground.h"
#include "engine/camera/cameracontrol.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/actions.h"
#include "engine/geomsextend/zplayer.h"

#include "engine/geomsextend/zitem.h"
#include "engine/audio/soundset_inline.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/geomsbase/zroom.h"
#include "hitman2/background/peekkeyholerequest.h"
#include "hitman2/camera/hm2followroom_inline.h"

#pragma pack(push, 1)
class ZHM2ScopeCamera : public CBaseEvent<ZCAMERA>
{
public:
    virtual void Init(ZCAMERA* camera, DBREAD& input);
    virtual void Init2();
    virtual void FrameUpdate();
    virtual void End();
    virtual int Command(unsigned short message, void* data);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Load2();
    virtual void InitData();

    void ReadInput(ZCAMERA* camera, DBREAD& input);
    void UpdateFov();
    void handleBinocularFrameUpdate();
    bool GetMouseTarget(float* target, ZGEOM** object, float range);
    void handleSniperFrameUpdate();
    void CalcCameraRoomHint1stPerson();
    bool CanContinuePeeking(REF ref);
    void handleKeyHoleFrameUpdate();
    void handlePolaroidFrameUpdate();
    void EnterScopeMode();
    void ExitScopeMode();
    // Inferred helpers shared by the scope transitions.
    void SetFixedScopeLens();
    void EnterOverlay(const REF& ref, bool shutter);
    void ExitOverlay(const REF& ref);
    void EnterBinocularMode();
    void ExitBinocularMode();
    void EnterKeyHoleMode();
    void ExitKeyHoleMode();
    void EnterPolaroidMode();
    void ExitPolaroidMode();
    void EnterSniperMode();
    void ExitSniperMode();
    void SampleViewPosition(ZGEOM* geom);
    void PerturbSniper(float* position, float& x, float& y);
    void OrientViewer();
    void UpdateUserInterface(float* position);
    bool GetSniperTarget(float* target, ZBaseGeom** object);
    void HideRightHandItem(bool hide);
    void CalculateActionOffsets(float* position);
    void StopSound(SREF ref);
    // Local helper for the inlined range calculation.
    float BinocularDistance();

    CMAINCAMERACONTROL* m_control;
    REF m_binocular;
    REF m_sniper;
    REF m_keyHoleOverlay;
    REF m_polaroid;
    REF m_door;
    unsigned int m_soundSet;
    SREF m_zoomSound;
    SREF m_loopSound;
    unsigned short m_request;
    unsigned short m_send;
    unsigned short m_cameraPosition;
    unsigned short m_cameraUpdate;
    unsigned short m_activate;
    unsigned short m_deactivate;
    unsigned short m_in;
    unsigned short m_out;
    unsigned short m_start;
    unsigned short m_fire;
    unsigned short m_fov;
    unsigned short m_ready;
    unsigned short m_binoculars;
    unsigned short m_peek;
    unsigned short m_polaroidMessage;
    unsigned short m_sniperMessage;
    unsigned short m_reload;
    unsigned short m_fireAt;
    unsigned short m_binocularMessage;
    unsigned short m_keyhole;
    float m_quality;
    float m_matrixA[9];
    float m_positionA[3];
    float m_matrixB[9];
    float m_positionB[3];
    float m_vectorA[3];
    float m_vectorB[3];
    float m_x;
    float m_y;
    float m_sway;
    TIMETYPE m_swayTime;
    TIMETYPE m_zoomTime;
    float m_unknown_014e;
    float m_unknown_0152;
    float m_zoom;
    // Inferred from the enter/exit pairs and the binocular zoom actions.
    // These local modes are separate from HitmanControlMode.
    enum ScopeMode { ScopeOff, ScopeSniper, ScopeBinoculars, ScopeKeyHole, ScopePolaroid };
    enum ZoomMode { ZoomStopped, ZoomIn, ZoomOut };
    int m_mode;
    int m_zoomMode;
    float m_offset[3];
    float m_offsets[2][3];
    ZHITMAN2* m_hitman;
    int m_zoomIndex;
    float m_fovs[3];
    TIMETYPE m_fireTime;
    float m_fireDelay;
    float m_recoilScale;
    bool m_scopeControlActive;
    bool m_flagA;
    bool m_fireReady;
    bool m_active;
    bool m_firePressed;
    bool m_zoomReady;
    bool m_flagB;
    bool m_flagC;
    bool m_shutterPressed;
    bool m_closeKeyHole;
    bool m_restoring;
    bool m_exited;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_ZHM2ScopeCamera_ClassInfo(
    "ZCAMERA_ZHM2ScopeCamera", sizeof(ZHM2ScopeCamera), 0, "ZHM2ScopeCamera", "ZCAMERA",
    2, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZHM2ScopeCamera>::AllocOne);

#include "engine/system/actionmapdefinition.h"

SInputActionDefinition ZActionMapActionsScopeControl[] = {
    {"SniperZoomIn", ActionActivation::Tap, "M_WHEEL_UP", "0", 0, 0, 0},
    {"SniperZoomOut", ActionActivation::Tap, "M_WHEEL_DOWN", "0", 0, 0, 0},
    {"BinocularsZoomIn", ActionActivation::Tap, "M_WHEEL_UP", "0", 0, 0, 0},
    {"BinocularsZoomOut", ActionActivation::Tap, "M_WHEEL_DOWN", "0", 0, 0, 0},
    {"ScopeExit", ActionActivation::Release, "M_RBUTTON", "0", 0, 0, 0},
    {"ScopeUp", ActionActivation::Hold, "GC_AXIS2_UP", "0", 0, 0, 0},
    {"ScopeDown", ActionActivation::Hold, "GC_AXIS2_DOWN", "0", 0, 0, 0},
    {"ScopeLeft", ActionActivation::Hold, "GC_AXIS2_LEFT", "0", 0, 0, 0},
    {"ScopeRight", ActionActivation::Hold, "GC_AXIS2_RIGHT", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(ScopeControl, false)

SInputActionDefinition ZActionMapActionsLorteKeyHoles[] = {
    {"CloseKHole", ActionActivation::Hold, "K_E", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(LorteKeyHoles, false)

ZActionMapDefinition** GetCameraCtrlActionMaps()
{
    static ZActionMapDefinition* aMaps[] = { &ZActionMapScopeControlInstance, 0 };
    return aMaps;
}

static inline ZHITMAN2* ScopeHitman()
{
    return GetHitmanGround();
}

#define SCOPE_MIN(x, y) ((x) < (y) ? (x) : (y))
#define SCOPE_MAX(x, y) ((x) > (y) ? (x) : (y))

void ZHM2ScopeCamera::Init(ZCAMERA* camera, DBREAD& input)
{
    ReadInput(camera, input);
    m_active = false;
    m_quality = 0.0f;
    m_control = 0;
    m_firePressed = false;
    m_closeKeyHole = false;
    m_restoring = false;
    m_exited = false;
    m_soundSet = 0;
    m_zoomSound = 0;
    m_loopSound = 0;
    m_mode = ScopeOff;
    m_hitman = 0;
    InitData();

    float angle = REH2_DEGREES(RenderTan(m_geom->m_fieldOfView)) * 0.5f;
    m_zoomIndex = 0;
    m_fovs[0] = RenderTan(REH2_RADIANS(angle * 0.4f));
    m_fovs[1] = RenderTan(REH2_RADIANS(angle * 0.13333334f));
    m_fovs[2] = RenderTan(REH2_RADIANS(angle * 0.06666667f));
    m_geom->m_flags |= 0x100000;
    m_offset[0] = m_offset[1] = m_offset[2] = 0.0f;
    vset(m_offsets[0], 0.0f, -70.0f, 0.0f);
    vset(m_offsets[1], 0.0f, -120.0f, 0.0f);
}

void ZHM2ScopeCamera::ReadInput(ZCAMERA*, DBREAD& input)
{
    m_sniper = input;
    m_binocular = input;
    m_keyHoleOverlay = input;
    m_cameraPosition = input;
    m_cameraUpdate = input;
}

void ZHM2ScopeCamera::Init2()
{
    m_polaroid = ReadSceneCom("PolaroidCamera");
}

// Windows folds Load2 into Init2 before InitData. SLUS places it after Load.
void ZHM2ScopeCamera::Load2()
{
    m_polaroid = ReadSceneCom("PolaroidCamera");
}

void ZHM2ScopeCamera::InitData()
{
    m_request = REH2_REGISTER_MESSAGE("Camera_RequestQuality", 161);
    m_send = REH2_REGISTER_MESSAGE("Camera_SendQuality", 162);
    m_activate = REH2_REGISTER_MESSAGE("MainCameraControl_ActivateCamera", 163);
    m_deactivate = REH2_REGISTER_MESSAGE("MainCameraControl_DeactivateCamera", 164);
    m_in = REH2_REGISTER_MESSAGE("coolioIN", 166);
    m_out = REH2_REGISTER_MESSAGE("coolioOUT", 167);
    m_start = REH2_REGISTER_MESSAGE("coolioSTART", 168);
    m_fire = REH2_REGISTER_MESSAGE("coolioFIRE", 169);
    m_binoculars = REH2_REGISTER_MESSAGE("UseBinoculars", 170);
    m_peek = REH2_REGISTER_MESSAGE("PeekKeyHole", 171);
    m_polaroidMessage = REH2_REGISTER_MESSAGE("UsePolaroid", 172);
    m_fov = REH2_REGISTER_MESSAGE("coolioFOV", 173);
    m_ready = REH2_REGISTER_MESSAGE("coolioZOOMREADY", 174);
    m_sniperMessage = REH2_REGISTER_MESSAGE("MSG_SNIPERMODE", 175);
    m_reload = REH2_REGISTER_MESSAGE("MSG_RELOADWEAPON", 176);
    m_fireAt = REH2_REGISTER_MESSAGE("MSG_FIREWEAPONATPOS", 177);
    m_binocularMessage = REH2_REGISTER_MESSAGE("MSG_BINOCULARS", 178);
    m_keyhole = REH2_REGISTER_MESSAGE("msg_requestkeyholeactive", 179);

    g_pSysInterface->m_actions->AddActionMap(&ZActionMapScopeControlInstance, "ScopeControl", 0);
    g_pSysInterface->m_actions->DeActivateMap("ScopeControl");
    m_zoomReady = true;
    m_fireTime = TIMETYPE();
    m_scopeControlActive = false;
    m_fireDelay = 1.5f;
    m_recoilScale = 1.0f;
    m_polaroid = 0;
    m_shutterPressed = false;
}

void ZHM2ScopeCamera::UpdateFov()
{
    m_geom->m_fieldOfView = m_fovs[m_zoomIndex];
    m_geom->m_flags |= ZCAMERA::ClipPlanesDirty;
    m_geom->m_nearDistance = 50;
    m_zoomTime = g_pSysInterface->m_frameTime + 0.25f;
    float limit = m_fovs[2];
    m_hitman->m_scopeZoom = m_zoom =
        (m_fovs[0] - m_geom->m_fieldOfView) / (m_fovs[0] - limit);
}

inline float ZHM2ScopeCamera::BinocularDistance()
{
    float target[3];
    float position[3];
    ZGEOM* object;
    // The original caller uses the target without checking for a successful pick.
    GetMouseTarget(target, &object, 50.0f);
    position[0] = position[1] = position[2] = 0.0f;
    m_geom->GetRootPoint(position);
    vsub(target, position);
    return vlen(target);
}

void ZHM2ScopeCamera::handleBinocularFrameUpdate()
{
    ZHM2BinocularCamera* camera = static_cast<ZHM2BinocularCamera*>(
        g_pSysInterface->m_engine->GeomRefToPtr(m_binocular));
    if (!g_pSysInterface->m_useGameController)
    {
        if (m_zoomMode != ZoomIn && g_pSysInterface->m_actions->CheckAction("BinocularsZoomIn", 0))
        {
            if (m_zoomMode == ZoomStopped)
            {
                if (g_pSysInterface->m_sound)
                {
                    int wave = FindSoundSetMember(m_soundSet, "Zoom_In");
                    StopSound(m_zoomSound);
                    StopAndClearSound(this, &ZHM2ScopeCamera::m_zoomSound);
                    m_zoomSound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
                }
                m_zoomMode = ZoomIn;
            }
            else
            {
                m_zoomMode = ZoomStopped;
                StopAndClearSound(this, &ZHM2ScopeCamera::m_zoomSound);
            }
        }
        else if (m_zoomMode != ZoomOut && g_pSysInterface->m_actions->CheckAction("BinocularsZoomOut", 0))
        {
            if (m_zoomMode == ZoomStopped)
            {
                if (g_pSysInterface->m_sound)
                {
                    int wave = FindSoundSetMember(m_soundSet, "Zoom_Out");
                    StopAndClearSound(this, &ZHM2ScopeCamera::m_zoomSound);
                    m_zoomSound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
                }
                m_zoomMode = ZoomOut;
            }
            else
            {
                m_zoomMode = ZoomStopped;
                StopAndClearSound(this, &ZHM2ScopeCamera::m_zoomSound);
            }
        }
    }
    else if (g_pSysInterface->m_actions->CheckAction("BinocularsZoomIn", 0))
    {
        m_zoomMode = ZoomIn;
        if (g_pSysInterface->m_sound && !m_zoomSound)
            m_zoomSound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(
                FindSoundSetMember(m_soundSet, "Zoom_In"));
        m_zoomMode = ZoomIn;
    }
    else if (g_pSysInterface->m_actions->CheckAction("BinocularsZoomOut", 0))
    {
        m_zoomMode = ZoomOut;
        if (g_pSysInterface->m_sound && !m_zoomSound)
            m_zoomSound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(
                FindSoundSetMember(m_soundSet, "Zoom_Out"));
        m_zoomMode = ZoomOut;
    }
    else
    {
        m_zoomMode = ZoomStopped;
        StopAndClearSound(this, &ZHM2ScopeCamera::m_zoomSound);
    }

    if (m_zoomMode == ZoomIn)
    {
        if (m_fovs[2] * 0.25f < m_geom->m_fieldOfView)
            m_geom->m_fieldOfView *= 0.99f - fast_sin(REH2_RADIANS(45.0f)) * g_pSysInterface->m_frameDelta;
        else
        {
            m_geom->m_fieldOfView = m_fovs[2] * 0.25f;
            m_zoomMode = ZoomStopped;
            StopAndClearSound(this, &ZHM2ScopeCamera::m_zoomSound);
        }
    }
    else if (m_zoomMode == ZoomOut)
    {
        if (m_geom->m_fieldOfView < m_fovs[0])
            m_geom->m_fieldOfView *= 1.01f + fast_sin(REH2_RADIANS(45.0f)) * g_pSysInterface->m_frameDelta;
        else
        {
            m_geom->m_fieldOfView = m_fovs[0];
            m_zoomMode = ZoomStopped;
            StopAndClearSound(this, &ZHM2ScopeCamera::m_zoomSound);
        }
    }
    m_zoom = (m_fovs[0] - m_geom->m_fieldOfView) /
        (m_fovs[0] - m_fovs[2] * 0.25f);
    m_hitman->m_scopeZoom = m_zoom * 1.1f + 0.1f;
    if (camera)
    {
        float base = RenderTan(REH2_RADIANS(45.0f));
        float value = RenderTan(m_geom->m_fieldOfView);
        camera->SetZoomLvl(base / value);
        float matrix[9];
        mreset(matrix);
        m_geom->GetRootMat(matrix);
        camera->SetCompass(matrix);
        camera->SetDistance(BinocularDistance());
    }
    if (g_pSysInterface->m_actions->CheckAction("ScopeExit", 0))
        m_geom->SendCommand(m_geom, m_out, 0);
}

bool ZHM2ScopeCamera::GetMouseTarget(float* target, ZGEOM** object, float range)
{
    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(
        ReadSceneCom("MainCamera")));
    if (camera)
    {
        SScreenSelect select;
        if (camera->GetScreenSelect(&select, false, GeomCollision::Shot | GeomCollision::Sight, range))
        {
            vcpy(target, select.p0);
            *object = g_pSysInterface->m_engine->GeomRefToPtr(select.rGeom);
            if (*object)
                static_cast<char*>((*object)->CalcTotalName(true));
        }
        return true;
    }
    return false;
}

void ZHM2ScopeCamera::handleSniperFrameUpdate()
{
    ZHITMAN2* hitman = ScopeHitman();
    if (hitman)
    {
        ZItemWeapon* weapon = hitman->GetRHandWeapon();
        if (weapon)
        {
            ZHITMAN2* owner = ScopeHitman();
            if (!owner->CheckActionQueue(-1))
                m_geom->SendCommand(owner, m_reload, 0);
            bool pressed = m_firePressed;
            m_firePressed = g_pSysInterface->m_actions->CheckAction("FireWeapon", 0);
            if (m_firePressed && !pressed &&
                m_fireTime.secs < g_pSysInterface->m_frameTime.secs && m_fireReady)
            {
                float target[3];
                ZBaseGeom* object;
                vset(target, 0.0f, 0.0f, 0.0f);
                if (GetSniperTarget(target, &object))
                {
                    m_geom->SendCommand(owner, m_fireAt, target);
                    m_fireReady = false;
                    g_pSysInput->StartGCEffect(0, owner->m_sniperEffect);
                    HideRightHandItem(true);
                }
                TIMETYPE delay;
                delay.secs = static_cast<int>(m_fireDelay * -1024.0f);
                m_fireTime = g_pSysInterface->m_frameTime - delay;
            }
            if (m_fireTime.secs < g_pSysInterface->m_frameTime.secs)
            {
                owner->SetRHandItemState(IS_NORMAL);
                m_fireReady = true;
            }
        }
        if (g_pSysInterface->m_actions->CheckAction("ScopeExit", 0))
        {
            m_geom->SendCommand(m_geom, m_out, 0);
            if (weapon)
            {
                ScopeHitman()->SetRHandItemState(IS_NORMAL);
                m_fireReady = true;
            }
        }
    }
    if (m_zoomReady)
    {
        if (g_pSysInterface->m_actions->CheckAction("SniperZoomIn", 0))
        {
            if (m_zoomIndex < 2)
            {
                ++m_zoomIndex;
                ZHM2SniperCamera* camera = static_cast<ZHM2SniperCamera*>(
                    g_pSysInterface->m_engine->GeomRefToPtr(m_sniper));
                if (camera)
                    camera->StartZoomShutter();
                m_zoomReady = false;
            }
        }
        else if (g_pSysInterface->m_actions->CheckAction("SniperZoomOut", 0))
        {
            if (m_zoomIndex > 0)
            {
                --m_zoomIndex;
                ZHM2SniperCamera* camera = static_cast<ZHM2SniperCamera*>(
                    g_pSysInterface->m_engine->GeomRefToPtr(m_sniper));
                if (camera)
                {
                    camera->StartZoomShutter();
                    m_zoomReady = false;
                }
            }
        }
    }
}

void ZHM2ScopeCamera::CalcCameraRoomHint1stPerson()
{
    ZROOM* room = 0;
    ZGEOM* follow = ScopeHitman();
    if (follow->IsDerivedFrom(ZPlayer::TypeID))
        FollowRoom(follow, room);
    m_geom->SetCurrentRoomHint(room);
}

void ZHM2ScopeCamera::FrameUpdate()
{
    if (m_closeKeyHole && !g_pSysInterface->m_actions->CheckAction("CloseKHole", 0))
    {
        g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("CloseKHole", false);
        m_closeKeyHole = false;
        g_pSysInterface->m_actions->DeActivateMap("LorteKeyHoles");
        g_pSysInterface->m_actions->RemoveActionMap("LorteKeyHoles");
    }
    m_exited = false;
    if (m_active)
    {
        if (m_mode == ScopeSniper)
        {
            handleSniperFrameUpdate();
            OrientViewer();
            CalcCameraRoomHint1stPerson();
        }
        else if (m_mode == ScopeKeyHole)
            handleKeyHoleFrameUpdate();
        else if (m_mode == ScopePolaroid)
        {
            handlePolaroidFrameUpdate();
            OrientViewer();
            CalcCameraRoomHint1stPerson();
        }
        else
        {
            handleBinocularFrameUpdate();
            OrientViewer();
            CalcCameraRoomHint1stPerson();
        }
    }
}

bool ZHM2ScopeCamera::CanContinuePeeking(REF ref)
{
    if (!g_pSysInterface->m_engine->GeomRefToPtr(m_door))
        return false;
    if (g_pSysInterface->m_actions->CheckAction("ScopeExit", 0))
        return false;
    if (g_pSysInterface->m_actions->CheckAction("CloseKHole", 0))
    {
        g_pSysInterface->m_actions->CheckAction("CloseKHole", 0);
        g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("CloseKHole", true);
        m_closeKeyHole = true;
        return false;
    }
    SPeekKeyHoleRequest request;
    request.unavailable = true;
    request.viewerRef = 0;
    m_geom->SendCommand(ref, REH2_REGISTER_MESSAGE("MSG_PEEKHOLEREQUEST", 637), &request);
    return !request.unavailable;
}

void ZHM2ScopeCamera::handleKeyHoleFrameUpdate()
{
    if (g_pSysInterface->m_useGameController)
    {
        float forward[3], angle[3], matrix[9];
        vset(forward, 0.0f, 0.0f, 1.0f);
        const SGameController* input = g_pSysInput->GetGameControllerInput(g_pSysInput->m_controller);
        float x = -input->m_fX[1];
        float y = -input->m_fY[1];
        angle[0] = y * -0.224399477f;
        angle[1] = x * -0.224399477f;
        angle[2] = 0.0f;
        vrot(forward, angle);
        vmmul(forward, m_matrixB);
        createmat(matrix, forward, 0);
        m_geom->SetRootTM(matrix, m_positionB);
    }
    if (!CanContinuePeeking(m_door))
        m_geom->SendCommand(m_geom, m_out, 0);
}

void ZHM2ScopeCamera::handlePolaroidFrameUpdate()
{
    if (g_pSysInterface->m_actions->CheckAction("FireWeapon", 0))
    {
        if (!m_shutterPressed)
        {
            CComRead level = ReadSceneCom("LevelControl");
            m_geom->SendCommand(static_cast<unsigned int>(level), REH2_REGISTER_MESSAGE("PictureTaken", 689), 0);
            m_shutterPressed = true;
        }
    }
    else
    {
        m_shutterPressed = false;
        if (g_pSysInterface->m_actions->CheckAction("ScopeExit", 0))
            m_geom->SendCommand(m_geom, m_out, 0);
    }
}

void ZHM2ScopeCamera::End()
{
    StopAndClearSound(this, &ZHM2ScopeCamera::m_loopSound);
    if (m_zoomSound)
    {
        // Windows passes the first reference again.
        StopSound(m_loopSound);
        m_zoomSound = 0;
    }
    g_pSysInterface->m_actions->RemoveActionMap("Binos");
}

void ZHM2ScopeCamera::EnterScopeMode()
{
    ZHITMAN2* hitman = ScopeHitman();
    hitman->DisableControls();
    hitman->m_drawInScene = false;
    hitman->m_scopeMode = true;
    hitman->RemoveAimTarget(0.0f, 0);
    hitman->SetCrosshairEnable(false);
    if (m_mode != ScopeKeyHole)
    {
        SampleViewPosition(hitman);
        UpdateFov();
    }
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("ScopeExit", true);
}

void ZHM2ScopeCamera::ExitScopeMode()
{
    ZHITMAN2* hitman = ScopeHitman();
    hitman->EnableControls();
    hitman->m_drawInScene = true;
    hitman->m_scopeMode = false;
    hitman->SetCrosshairEnable(true);
    if (hitman->m_modes[1] != ZHITMAN2::FirstPerson)
        hitman->RemoveAimTarget(0.0f, 0);
    if (m_mode != ScopeKeyHole)
    {
        float target[3];
        ZBaseGeom* object;
        GetSniperTarget(target, &object);
        vcpy(hitman->m_aimCopy, target);
    }
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("ScopeExit", false);
}

inline void ZHM2ScopeCamera::SetFixedScopeLens()
{
    m_geom->m_fieldOfView = REH2_RADIANS(50.0f);
    m_geom->m_flags |= ZCAMERA::ClipPlanesDirty;
    m_geom->m_nearDistance = 10.0f;
}

inline void ZHM2ScopeCamera::EnterOverlay(const REF& ref, bool shutter)
{
    ZHM2BinocularCamera* camera = static_cast<ZHM2BinocularCamera*>(
        g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (camera)
    {
        camera->InitDistToOverlay();
        g_pSysInterface->m_currentRender->AddCamera(camera, 1200.0f);
        camera->ActivateCam();
        camera->HideOverlay(false);
        if (shutter)
            camera->StartShutter();
        m_zoomReady = true;
    }
}

inline void ZHM2ScopeCamera::ExitOverlay(const REF& ref)
{
    ZHM2BinocularCamera* camera = static_cast<ZHM2BinocularCamera*>(
        g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (camera)
    {
        g_pSysInterface->m_currentRender->RemoveCamera(camera);
        camera->DeactivateCam();
        camera->HideOverlay(true);
        m_zoomReady = true;
    }
}

void ZHM2ScopeCamera::EnterBinocularMode()
{
    m_zoomIndex = 0;
    UpdateFov();
    float viewport[4] = {0.075f, 0.17f, 0.85f, 0.66f};
    m_geom->SetViewport(viewport);
    m_zoomMode = ZoomStopped;
    EnterOverlay(m_binocular, true);

    int sound = m_hitman->GetSoundSet();
    if (sound && g_pSysInterface->m_sound)
        m_soundSet = FindSoundSetMember(sound, "Binocular");
    if (m_soundSet)
    {
        if (g_pSysInterface->m_sound)
        {
            m_loopSound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(
                FindSoundSetMember(m_soundSet, "Binoc_Loop"));
            g_pSysInterface->m_engine->m_pRoot->AddSound2d(
                FindSoundSetMember(m_soundSet, "Binoc_TurnOn"));
        }
        else
            m_loopSound = 0;
    }
    m_hitman->m_binocularMode = true;
}

void ZHM2ScopeCamera::ExitBinocularMode()
{
    ExitOverlay(m_binocular);
    StopAndClearSound(this, &ZHM2ScopeCamera::m_loopSound);
    StopAndClearSound(this, &ZHM2ScopeCamera::m_zoomSound);
    m_hitman->m_binocularMode = false;
}

void ZHM2ScopeCamera::EnterKeyHoleMode()
{
    SetFixedScopeLens();
    float viewport[4] = {0.35f, 0.0f, 0.3f, 0.85f};
    m_geom->SetViewport(viewport);
    EnterOverlay(m_keyHoleOverlay, false);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapLorteKeyHolesInstance, "LorteKeyHoles", 0);
    g_pSysInterface->m_actions->ActivateMap("LorteKeyHoles");
    ZHITMAN2* hitman = ScopeHitman();
    if (!hitman->IsSneaking())
        hitman->m_forceCrouch = true;
}

void ZHM2ScopeCamera::ExitKeyHoleMode()
{
    ExitOverlay(m_keyHoleOverlay);
    if (!m_closeKeyHole)
    {
        g_pSysInterface->m_actions->DeActivateMap("LorteKeyHoles");
        g_pSysInterface->m_actions->RemoveActionMap("LorteKeyHoles");
    }
    m_door = 0;
    ZHITMAN2* hitman = ScopeHitman();
    if (!hitman->IsSneaking())
        hitman->m_forceCrouch = false;
}

void ZHM2ScopeCamera::EnterPolaroidMode()
{
    SetFixedScopeLens();
    float viewport[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    m_geom->SetViewport(viewport);
    EnterOverlay(m_polaroid, false);
}

void ZHM2ScopeCamera::ExitPolaroidMode()
{
    ExitOverlay(m_polaroid);
    m_door = 0;
}

void ZHM2ScopeCamera::EnterSniperMode()
{
    m_zoomIndex = 0;
    UpdateFov();
    m_flagA = true;
    float viewport[4] = {0.11f, 0.0f, 0.78f, 1.0f};
    m_geom->SetViewport(viewport);
    ZHM2SniperCamera* camera = static_cast<ZHM2SniperCamera*>(
        g_pSysInterface->m_engine->GeomRefToPtr(m_sniper));
    if (camera)
    {
        camera->InitDistToOverlay();
        camera->m_scopeCamera = m_geom;
        g_pSysInterface->m_currentRender->AddCamera(camera, 1200.0f);
        camera->ActivateCam();
        camera->MakeActive();
    }
    CComRead ref = ReadSceneCom("SniperScopeList");
    REFTAB* list = static_cast<REFTAB*>(ResolveReference(static_cast<unsigned int>(ref)));
    ZHITMAN2* hitman = ScopeHitman();
    ZItem* item = hitman->GetRHandItem();
    // Both builds only write this reference when the item and template exist.
    unsigned int owner;
    if (item)
    {
        ZItemTemplate* itemTemplate = item->GetItemTemplate();
        if (itemTemplate)
            owner = g_pSysInterface->m_engine->GeomPtrToRef(itemTemplate);
    }
    if (list && owner)
    {
        RefRun run;
        list->RunInitNxtRef(&run);
        for (;;)
        {
            HM2SniperScopeInfo* info = reinterpret_cast<HM2SniperScopeInfo*>(list->RunNxtRef(&run));
            if (!run._RunPtr)
                break;
            if (owner == info->owner)
            {
                camera->Initialize(info, m_control->GetOldCam());
                m_recoilScale = info->recoilScale;
                break;
            }
        }
    }
    if (item)
        hitman->SetRHandItemState(IS_NORMAL);
    if (m_hitman->m_cameraPose == ZHITMAN2::CameraCrouch)
        vcpy(m_offset, m_offsets[0]);
    else
        m_offset[0] = m_offset[1] = m_offset[2] = 0.0f;
    HideRightHandItem(true);
    m_fireReady = true;
}

void ZHM2ScopeCamera::ExitSniperMode()
{
    ZHM2SniperCamera* camera = static_cast<ZHM2SniperCamera*>(
        g_pSysInterface->m_engine->GeomRefToPtr(m_sniper));
    if (camera)
    {
        g_pSysInterface->m_currentRender->RemoveCamera(camera);
        camera->DeactivateCam();
        camera->HideOverlay(true);
        camera->MakeInactive();
    }
    HideRightHandItem(false);
}

int ZHM2ScopeCamera::Command(unsigned short message, void* data)
{
    if (message == m_in)
    {
        if (!m_exited)
            m_quality = 6666.666f;
    }
    else if (message == m_out)
    {
        m_quality = 0.0f;
        m_active = false;
        m_scopeControlActive = false;
        m_exited = true;
    }
    else if (message == m_binoculars)
    {
        if (!m_exited && m_mode == ScopeOff)
        {
            m_mode = ScopeBinoculars;
            m_quality = 6666.666f;
        }
    }
    else if (message == m_polaroidMessage)
    {
        if (!m_exited && m_mode == ScopeOff)
        {
            m_mode = ScopePolaroid;
            m_quality = 6666.666f;
        }
    }
    else if (message == m_peek)
    {
        if (!m_exited && m_mode == ScopeOff)
        {
            SPeekKeyHoleRequest* request = static_cast<SPeekKeyHoleRequest*>(data);
            m_geom->SetRootTM(request->matrix, request->position);
            mcpy(m_matrixB, request->matrix);
            vcpy(m_positionB, request->position);
            m_mode = ScopeKeyHole;
            m_quality = 6666.666f;
            m_door = request->doorRef;
        }
    }
    else if (message == m_start)
    {
        if (!m_exited && !m_scopeControlActive)
        {
            m_quality = 6666.666f;
            *static_cast<bool*>(data) = false;
            m_mode = ScopeSniper;
            m_firePressed = true;
        }
    }
    else if (message == m_fire)
    {
        if (!m_exited)
        {
            if (!m_scopeControlActive)
            {
                m_quality = 6666.666f;
                *static_cast<bool*>(data) = false;
                m_mode = ScopeSniper;
                m_firePressed = true;
            }
            else
            {
                ZHM2SniperCamera* camera = static_cast<ZHM2SniperCamera*>(
                    g_pSysInterface->m_engine->GeomRefToPtr(m_sniper));
                if (camera)
                {
                    camera->BumpOverlayDist(0.9f);
                    m_sway += 2.0f;
                    m_y += fast_sqr(g_pSysInterface->FRand1(
                        REH2_SOURCE_FILE, 1124) + 2.0f) * m_recoilScale;
                    if (g_pSysInterface->FRand1(REH2_SOURCE_FILE, 1125) < 0.0f)
                        m_x += fast_sqr(g_pSysInterface->FRand1(
                            REH2_SOURCE_FILE, 1127) + 2.0f) * m_recoilScale * 0.5f;
                    else
                        m_x -= fast_sqr(g_pSysInterface->FRand1(
                            REH2_SOURCE_FILE, 1129) + 2.0f) * m_recoilScale * 0.5f;
                }
            }
        }
    }
    else if (message == m_fov)
        UpdateFov();
    else if (message == m_ready)
        m_zoomReady = true;
    else if (message == m_binocularMessage)
    {
        if (!m_exited)
        {
            if (m_mode == ScopeOff)
            {
                m_mode = ScopeBinoculars;
                m_quality = 6666.666f;
            }
            else
            {
                m_quality = 0.0f;
                m_active = false;
                m_scopeControlActive = false;
            }
        }
    }
    else if (message == m_request)
        *static_cast<float*>(data) = m_quality;
    else if (message == m_activate)
    {
        g_pSysInterface->m_currentRender->m_overlayView = true;
        m_hitman = ScopeHitman();
        g_pSysInterface->m_actions->ActivateMap("ScopeControl");
        m_active = true;
        m_scopeControlActive = true;
        m_control = static_cast<CMAINCAMERACONTROL*>(data);
        if (!m_control)
        {
            ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(
                g_pSysInterface->m_currentRender->GetCamera(0));
            ZEventBase* control = camera ? camera->FindEvent("MainCameraControl") : 0;
            if (control)
                m_control = static_cast<CMAINCAMERACONTROL*>(control);
        }
        EnterScopeMode();
        int mode = 0;
        float breath = 1.5f;
        switch (m_mode)
        {
        case ScopeSniper:
            m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("SetBreathTime", 1203), &breath);
            EnterSniperMode();
            mode = ZHITMAN2::Scoped;
            break;
        case ScopeBinoculars:
            EnterBinocularMode();
            mode = ZHITMAN2::Scoped;
            break;
        case ScopeKeyHole:
            m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("SetBreathTime", 1214), &breath);
            EnterKeyHoleMode();
            mode = 0;
            break;
        case ScopePolaroid:
            EnterPolaroidMode();
            mode = ZHITMAN2::Scoped;
            break;
        }
        if (!m_restoring)
        {
            unsigned int cui = ReadSceneCom("CUI");
            m_geom->SendCommand(cui, m_sniperMessage, reinterpret_cast<void*>(1));
        }
        else
            m_restoring = false;
        m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("HitmanControlMode", 1238),
            reinterpret_cast<void*>(mode));
    }
    else if (message == m_deactivate)
    {
        g_pSysInterface->m_currentRender->m_overlayView = false;
        g_pSysInterface->m_actions->DeActivateMap("ScopeControl");
        float breath = 0.0f;
        switch (m_mode)
        {
        case ScopeSniper:
            m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("SetBreathTime", 1252), &breath);
            ExitSniperMode();
            break;
        case ScopeBinoculars:
            ExitBinocularMode();
            break;
        case ScopeKeyHole:
            m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("SetBreathTime", 1261), &breath);
            ExitKeyHoleMode();
            break;
        case ScopePolaroid:
            ExitPolaroidMode();
            break;
        }
        ExitScopeMode();
        if (!m_active)
            m_mode = ScopeOff;
        else
        {
            m_active = false;
            m_scopeControlActive = false;
        }
        unsigned int cui = ReadSceneCom("CUI");
        m_geom->SendCommand(cui, m_sniperMessage, 0);
        m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("HitmanControlModePrevious", 1285), 0);
    }
    else if (message == m_keyhole)
    {
        if (m_mode == ScopeKeyHole && m_active)
            *static_cast<int*>(data) = 1;
        else
            *static_cast<int*>(data) = 0;
    }
    return 0;
}

void ZHM2ScopeCamera::SampleViewPosition(ZGEOM* geom)
{
    float target[3], direction[3], local[3];
    if (geom->IsDerivedFrom(ZHITMAN2::TypeID))
        vcpy(target, static_cast<ZHITMAN2*>(geom)->m_aimCopy);
    else
        target[0] = target[1] = target[2] = 0.0f;

    static_cast<ZIKLNKOBJ*>(geom)->GetFocalPoint(m_positionA);
    geom->GetLocalPoint(m_positionA);
    vset(direction, 0.0f, 10.0f, 40.0f);
    vadd(m_positionA, direction);
    geom->GetRootPoint(m_positionA);
    vsub(direction, target, m_positionA);
    vnorm(direction);
    createmat(m_matrixA, direction, 0);
    m_geom->SetRootTM(m_matrixA, m_positionA);

    vcpy(m_vectorB, g_pSysInterface->m_mousePosition);
    m_x = m_y = 0.0f;
    m_sway = 2.0f;
    m_swayTime = g_pSysInterface->m_frameTime + 0.7f;
    m_zoomTime = g_pSysInterface->m_frameTime;
    vcpy(local, direction);
    geom->GetLocalVect(local);
    m_y = ASIN(local[1]) * 180.0f * 0.318309873f;
}

void ZHM2ScopeCamera::PerturbSniper(float* position, float& x, float& y)
{
    float minimum = 0.0f;
    float maximum, frequency;
    if (m_hitman->IsWalking() || m_hitman->IsRunning())
    {
        frequency = 6.28318548f;
        minimum = 4.0f;
        maximum = 42.0f;
    }
    else if (m_hitman->m_cameraPose == ZHITMAN2::CameraCrouch)
    {
        frequency = 3.14159265f;
        maximum = 10.0f;
    }
    else
    {
        frequency = 4.71238899f;
        maximum = 17.0f;
    }
    m_sway += SCOPE_MAX(position[0] * 0.02f, position[1] * 0.026666667f);
    m_sway = SCOPE_MAX(SCOPE_MIN(m_sway, maximum), minimum);
    float t = MultiplyTime(MultiplyTime(TIMETYPE::FromSeconds(frequency),
        g_pSysInterface->m_frameTime), TIMETYPE(1)).secs * (1.0f / 1024.0f);
    x = m_x + REH2_DEGREES((float)(fast_sin(fast_sin(t * 1.13f)) * 0.000153846151f)) * (m_sway + 0.5f);
    y = m_y + REH2_DEGREES((float)(fast_sin(fast_sin(t)) * 0.002f)) * (m_sway + 0.5f);
}

void ZHM2ScopeCamera::OrientViewer()
{
    if (!m_hitman)
        return;
    float input[3];
    UpdateUserInterface(input);
    input[2] = 0.0f;
    if (g_pSysInterface->GetConfiguration()->GetInvertMouse())
        input[1] *= -1.0f;
    m_x = 0.0f;
    m_y -= input[1] * 0.026666667f;
    m_y = SCOPE_MAX(SCOPE_MIN(m_y, 88.0f), -88.0f);
    float x = m_x, y = m_y;
    if (m_mode == ScopeSniper)
        PerturbSniper(input, x, y);

    float root[9], center[3], horizontal[9], vertical[9], direction[3], matrix[9];
    m_hitman->GetRootTM(root, center);
    mrotaxis(x, root[3], root[4], root[5], horizontal);
    mrotaxis(y, root[6], root[7], root[8], vertical);
    vcpy(direction, root);
    vneg(direction);
    vmtmul(direction, vertical);
    vmtmul(direction, horizontal);
    createmat(matrix, direction, 0);

    float focus[9], offset[3], position[3];
    m_hitman->GetFocusMatPos(focus, m_positionA);
    m_positionA[1] += 12.0f;
    m_hitman->GetFocalPoint(m_positionA);
    m_hitman->GetLocalPoint(m_positionA);
    vset(offset, 0.0f, -25.0f, 20.0f);
    vadd(m_positionA, offset);
    m_hitman->GetRootPoint(m_positionA);
    vcpy(position, m_positionA);
    if (m_mode == ScopeSniper)
    {
        ZHM2SniperCamera* camera = static_cast<ZHM2SniperCamera*>(
            g_pSysInterface->m_engine->GeomRefToPtr(m_sniper));
        if (camera)
            vaddscalar(position, matrix,
                (camera->m_baseOverlayDistance - camera->m_overlayDistance) /
                    camera->m_baseOverlayDistance * -1000.0f);
        if (m_swayTime.secs < g_pSysInterface->m_frameTime.secs)
        {
            m_sway *= 0.9f;
            m_swayTime = g_pSysInterface->m_frameTime + 0.7f;
        }
    }
    CalculateActionOffsets(position);
    m_geom->SetRootTM(matrix, position);
}

void ZHM2ScopeCamera::UpdateUserInterface(float* position)
{
    if (g_pSysInterface->m_enableP5 && m_hitman->m_useP5)
    {
        vset(position, 0.0f, 0.0f, 0.0f);
        P5InputData* glove = g_pSysInput->GetP5Input();
        if (!glove->clutch)
        {
            float y = 2.0f * glove->delta[1];
            if (fast_fabs(y) > 0.0001220703125f)
            {
                if (g_pSysInterface->GetConfiguration()->GetInvertMouse())
                    position[1] = -y;
                else
                    position[1] = y;
            }
            vscalar(position, g_pSysInterface->GetConfiguration()->GetMouseSpeed());
        }
    }
    else if (g_pSysInterface->m_useGameController)
    {
        vset(position, 0.0f, 0.0f, 0.0f);
        if (g_pSysInterface->m_actions->CheckAction("ScopeUp", 0))
            position[1] = (float)(g_pSysInterface->m_actions->GetActionValue("ScopeUp") / 127.0f) * -50.0f;
        else if (g_pSysInterface->m_actions->CheckAction("ScopeDown", 0))
            position[1] = (float)(g_pSysInterface->m_actions->GetActionValue("ScopeDown") / 127.0f) * 50.0f;
        vscalar(position, g_pSysInterface->GetConfiguration()->GetMouseSpeed());
    }
    else
    {
        vcpy(m_vectorA, m_vectorB);
        vcpy(m_vectorB, g_pSysInterface->m_mousePosition);
        vsub(position, m_vectorB, m_vectorA);
        vscalar(position, 1.0f);
    }
    if (g_pSysInterface->m_actions->CheckAction("AimSpeed", 0))
        vscalar(position, 0.2f);
    if (g_pSysInterface->m_useGameController || m_mode == ScopeBinoculars)
        vscalar(position, 1.0f - m_zoom * 0.8f);
}

bool ZHM2ScopeCamera::GetSniperTarget(float* target, ZBaseGeom** object)
{
    COLI hit;
    vset(hit.lp, 0.0f, 0.0f, 0.0f);
    m_geom->GetRootPoint(hit.lp);
    vset(hit.ln, 0.0f, 0.0f, m_geom->m_viewDistance);
    m_geom->GetRootVect(hit.ln);
    m_hitman->m_pBaseGeom->SetControl(0, GeomCollision::Shot);
    hit.m_bBothSides = false;
    bool found = g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Shot, GeomType::StdObj, true, true);
    m_hitman->m_pBaseGeom->SetControl(GeomCollision::Shot, 0);
    if (found)
    {
        vcpy(target, hit.cp);
        *object = g_pSysInterface->m_engine->GeomRefToBasePtr(hit.ColiRef);
    }
    else
    {
        vadd(target, hit.lp, hit.ln);
        *object = 0;
    }
    return true;
}

void ZHM2ScopeCamera::HideRightHandItem(bool hide)
{
    ZHITMAN2* hitman = ScopeHitman();
    if (hitman)
    {
        ZItem* item = hitman->GetRHandItem();
        if (item)
        {
            item->Hide(hide);
            ZItemTemplate* itemTemplate = item->GetItemTemplate();
            if (itemTemplate)
                itemTemplate->Hide(hide);
        }
    }
}

void ZHM2ScopeCamera::CalculateActionOffsets(float* position)
{
    if (m_hitman->m_cameraPose == ZHITMAN2::CameraCrouch)
        vpul(m_offset, m_offset, m_offsets[0], 0.04f);
    else if (vlen2(m_offset) != 0.0f)
    {
        float zero[3];
        vset(zero, 0.0f, 0.0f, 0.0f);
        vpul(m_offset, m_offset, zero, 0.025f);
    }

    float matrix[9], offset[3];
    m_hitman->GetRootTM(matrix, offset);
    vcpy(offset, m_offset);
    vmmul(offset, matrix);
    vadd(position, offset);
}

void ZHM2ScopeCamera::StopSound(SREF ref)
{
    if (ref)
        DeleteSoundObject(ref);
}

bool ZHM2ScopeCamera::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *save << m_door;
    *save << m_soundSet;
    *save << m_zoomSound;
    *save << m_loopSound;
    *save << m_quality;
    *save << m_matrixA;
    *save << m_positionA;
    *save << m_matrixB << m_positionB;
    *save << m_vectorA << m_vectorB;
    *save << m_x << m_y;
    *save << m_sway;
    *save << m_swayTime;
    *save << m_zoomTime;
    *save << m_unknown_014e << m_unknown_0152;
    *save << m_zoom;
    *save << m_mode;
    *save << m_zoomMode;
    *save << m_offset;
    *save << m_offsets[0];
    *save << m_offsets[1];
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_hitman);
    *save << m_zoomIndex;
    *save << m_fovs[0] << m_fovs[1] << m_fovs[2];
    *save << m_fireTime;
    *save << m_fireDelay;
    *save << m_recoilScale;
    *save << m_scopeControlActive;
    *save << m_flagA;
    *save << m_fireReady;
    *save << m_active;
    *save << m_firePressed;
    *save << m_zoomReady;
    *save << m_flagB;
    *save << m_flagC;
    *save << m_shutterPressed;
    *save << m_closeKeyHole;
    return true;
}

bool ZHM2ScopeCamera::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ZHM2ScopeCamera::InitData();
    ReadInput(m_geom, *GetInput());
    *load >> m_door;
    *load >> m_soundSet;
    *load >> m_zoomSound;
    *load >> m_loopSound;
    *load >> m_quality;
    *load >> m_matrixA;
    *load >> m_positionA;
    *load >> m_matrixB >> m_positionB;
    *load >> m_vectorA >> m_vectorB;
    *load >> m_x >> m_y;
    *load >> m_sway;
    *load >> m_swayTime;
    *load >> m_zoomTime;
    *load >> m_unknown_014e >> m_unknown_0152;
    *load >> m_zoom;
    int value;
    *load >> value;
    m_mode = value;
    *load >> value;
    m_zoomMode = value;
    *load >> m_offset;
    *load >> m_offsets[0];
    *load >> m_offsets[1];
    unsigned int ref;
    *load >> ref;
    m_hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> m_zoomIndex;
    *load >> m_fovs[0] >> m_fovs[1] >> m_fovs[2];
    *load >> m_fireTime;
    *load >> m_fireDelay;
    *load >> m_recoilScale;
    *load >> m_scopeControlActive;
    *load >> m_flagA;
    *load >> m_fireReady;
    *load >> m_active;
    *load >> m_firePressed;
    *load >> m_zoomReady;
    *load >> m_flagB;
    *load >> m_flagC;
    *load >> m_shutterPressed;
    *load >> m_closeKeyHole;

    if (m_scopeControlActive)
        g_pSysInterface->m_actions->ActivateMap("ScopeControl");
    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(g_pSysInterface->m_currentRender->GetCamera(0));
    ZEventBase* control = camera ? camera->FindEvent("MainCameraControl") : 0;
    if (control)
        m_control = static_cast<CMAINCAMERACONTROL*>(control);
    if (m_active)
    {
        ScopeHitman()->EnableControls();
        m_restoring = true;
        m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("HitmanControlModePrevious", 1802), 0);
    }
    else
        m_restoring = false;
    return true;
}

#undef SCOPE_MIN
#undef SCOPE_MAX
