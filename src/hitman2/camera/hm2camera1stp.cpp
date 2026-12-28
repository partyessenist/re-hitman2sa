#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\camera\\hm2camera1stp.cpp"

#include "hitman2/camera/hm2nightvisioncamera.h"
#include "engine/drawing/renderbase.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "hitman2/camera/hm2basecamera.h"
#include "hitman2/characters/zhitman2.h"
#include "engine/camera/cameracontrol.h"
#include "engine/eventsbase/sigtemode.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/actions.h"
#include "hitman2/camera/hm2basecamera_inline.h"

#pragma pack(push, 1)
class ZHM2Camera1stp : public ZHM2BaseCamera
{
public:
    virtual void Init(ZCAMERA* camera, DBREAD& input);
    virtual void InitActionOffsets();
    virtual int Command(unsigned short message, void* data);
    virtual void ActivateCamera(CMAINCAMERACONTROL* control);
    virtual void DeactivateCamera();
    virtual void SetInitialAngles();
    virtual void FrameUpdate();
    virtual bool UpdateCameraPosition(float* matrix, float* position, float* view);
    virtual float GetQuality();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void InitData();

    void CalcCameraHeading();
    void UpdateCamera();
    void CalculatePosition(float* matrix, float* position);
    void CalculateOrientation(float* matrix);
    void UpdateUserInterface();
    void ConstrainCameraOrientation();
    void CalculateActionOffsets(float* position);
    void CalculateAdditionalOrientation(float* direction);
    void ConstrainYawPitch(float* yaw, float* pitch);
    void NightvisionGoggles(bool enable);

    float m_angles[3];
    float m_eye[3];
    float m_view[9];
    float m_near;
    bool m_night;
    ZGEOM* m_overlay;
    float m_minPitch;
    unsigned short m_nightMsg;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_HM2Camera1stp_ClassInfo(
    "ZCAMERA_HM2Camera1stp", sizeof(ZHM2Camera1stp), 0, "HM2Camera1stp", "ZCAMERA",
    1001, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZHM2Camera1stp>::AllocOne);

void ZHM2Camera1stp::Init(ZCAMERA* camera, DBREAD& input)
{
    ZHM2Camera1stp::InitData();
    ZHM2BaseCamera::Init(camera, input);
    if (input.GetType() == DataTag::GeomRef)
        m_overlay = g_pSysInterface->m_engine->GeomRefToPtr((unsigned int)input);
    m_angles[0] = 0.0f;
    m_angles[1] = 0.0f;
    m_angles[2] = 0.0f;
    m_currentDist = m_preferredDist = -1.0f;
    m_unknown_0138 = false;
    m_night = false;
    m_minPitch = -REH2_RADIANS(70.0f);
}

void ZHM2Camera1stp::InitActionOffsets()
{
    CameraActionOffset::Init(m_offsets, 35.0f, 30.0f, -55.0f, -50.0f);
    vset(m_offsets[CameraActionOffset::Sneak], 0.0f, -30.0f, 0.0f);
}

int ZHM2Camera1stp::Command(unsigned short message, void* data)
{
    ZBaseCamera::Command(message, data);
    return 0;
}

void ZHM2Camera1stp::ActivateCamera(CMAINCAMERACONTROL* control)
{
    ZHM2BaseCamera::ActivateCamera(control);
    control->SetCrossHairMode(SigteMode::Center, 0);
    control->GetOldCam();
    REF scope = ReadSceneCom("ScopeCamera");
    g_pSysInterface->m_actions->ActivateMap("HM2Camera1stP");
    SetInitialAngles();
    mreset(m_view);
    UpdateCamera();
    m_unknown_0138 = true;
    m_active = true;
    m_near = m_geom->m_nearDistance;
    m_geom->SetNear(1.0f);
    if (m_hitman->m_nightvisionEnabled)
        NightvisionGoggles(true);
    if (FollowGeom() && FollowGeom()->IsDerivedFrom(ZHITMAN2::TypeID))
        static_cast<ZHITMAN2*>(FollowGeom())->OnEnterFirstPersonMode();
}

void ZHM2Camera1stp::DeactivateCamera()
{
    NightvisionGoggles(false);
    g_pSysInterface->m_actions->DeActivateMap("HM2Camera1stP");
    ZHM2BaseCamera::DeactivateCamera();
    m_geom->SetNear(m_near);
    CalcCameraHeading();
    if (FollowGeom() && FollowGeom()->IsDerivedFrom(ZHITMAN2::TypeID))
        static_cast<ZHITMAN2*>(FollowGeom())->OnExitFirstPersonMode();
}

void ZHM2Camera1stp::SetInitialAngles()
{
    if (FollowGeom()->IsDerivedFrom(ZHITMAN2::TypeID))
    {
        float position[3];
        m_angles[1] = InitialPitch(position);
    }
}

void ZHM2Camera1stp::CalcCameraHeading()
{
    float direction[3];
    vset(direction, 0.0f, 0.0f, -1.0f);
    FollowGeom()->GetRootVect(direction);
    vnorm(direction);
    m_anglesA[0] = GetAngle(direction[0], direction[2]);
    m_anglesA[1] = 0.0f;
    SendCameraHeading();
}

void ZHM2Camera1stp::FrameUpdate()
{
    if (m_active)
    {
        if (m_hitman->m_nightvisionEnabled)
            NightvisionGoggles(true);
        else
            NightvisionGoggles(false);
        ZHM2BaseCamera::FrameUpdate();
    }
}

bool ZHM2Camera1stp::UpdateCameraPosition(float* matrix, float* position, float* view)
{
    mcpy(m_view, view);
    UpdateUserInterface();
    UpdateCamera();
    m_geom->GetRootTM(matrix, position);
    return true;
}

float ZHM2Camera1stp::GetQuality()
{
    if (m_hitman->m_modes[0] == ZHITMAN2::FirstPerson)
        return 5002.0f;
    return m_hitman->m_firstPersonPriority;
}

void ZHM2Camera1stp::UpdateCamera()
{
    CalculatePosition(m_matrixA, m_eye);
    CalculateOrientation(m_matrixA);
    CalculateActionOffsets(m_eye);
    float recoil = 1.0f - m_hitman->m_recoil;
    if (recoil != 0.0f)
        vaddscalar(m_eye, m_matrixA, recoil * -10.0f);
    m_geom->SetRootTM(m_matrixA, m_eye);
}

void ZHM2Camera1stp::CalculatePosition(float* matrix, float* position)
{
    float local[3];
    vcpy(local, m_view + 3);
    local[1] += 139.0f;
    float pitch = m_angles[1];
    if (pitch > REH2_RADIANS(50.0f))
        pitch = REH2_RADIANS(50.0f);
    local[1] += fast_cos(pitch) * 36.0f;
    local[2] += fast_sin(pitch) * 36.0f;
    FollowGeom()->GetRootPoint(local);
    vcpy(position, local);
}

void ZHM2Camera1stp::CalculateOrientation(float* matrix)
{
    float direction[3], rotation[3], up[3];
    vset(up, 0.0f, 1.0f, 0.0f);
    vcpy(direction, matrix);
    vneg(direction);
    vset(direction, 0.0f, 0.0f, -1.0f);
    vset(rotation, m_angles[1], m_angles[0], 0.0f);
    vrot(direction, rotation);
    FollowGeom()->GetRootVect(direction);
    vnorm(direction);
    createmat(matrix, direction, up);
}

void ZHM2Camera1stp::UpdateUserInterface()
{
    float scale = g_pSysInterface->m_actions->CheckAction("1stpAimSpeed", 0) ? 0.1f : 1.0f;
    float movement[3];
    ReadUserInput(movement);
    if (g_pSysInterface->m_useGameController)
    {
        float speed = m_hitman->m_inputScale->m_value;
        speed *= scale;
        vscalar(movement, speed * 2.5f);
    }
    else
        vscalar(movement, 0.0375f);
    movement[1] *= double(m_hitman->m_aimScale);
    m_angles[0] = 0.0f;
    m_angles[1] -= movement[1];
    m_angles[1] += m_hitman->GetWeaponRecoilY() * 0.1f;
    ConstrainCameraOrientation();
}

void ZHM2Camera1stp::ConstrainCameraOrientation()
{
    ConstrainCameraYaw(m_angles[0]);
    if (m_angles[1] < m_minPitch)
        m_angles[1] = m_minPitch;
    if (m_angles[1] > REH2_RADIANS(70.0f))
        m_angles[1] = REH2_RADIANS(70.0f);
}

void ZHM2Camera1stp::CalculateActionOffsets(float* position)
{
    if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraCrouch)
        vpul(m_offset, m_offset, m_offsets[CameraActionOffset::Crouch], 0.1f);
    else if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraSneak)
        vpul(m_offset, m_offset, m_offsets[CameraActionOffset::Sneak], 0.5f);
    else
        CameraActionOffset::ReturnToCenter(*this, 0.5f);

    if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraLeanLeft)
        m_angles[2] = DistPul(m_angles[2], REH2_RADIANS(15.0f), 0.01f);
    else if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraLeanRight)
        m_angles[2] = DistPul(m_angles[2], -REH2_RADIANS(15.0f), 0.01f);
    else
        m_angles[2] = DistPul(m_angles[2], 0.0f, 0.07f);
    if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraCrouch)
        m_minPitch = DistPul(m_minPitch, -REH2_RADIANS(55.0f), 0.03f);
    else
        m_minPitch = DistPul(m_minPitch, -REH2_RADIANS(70.0f), 0.03f);

    float offset[3];
    ApplyActionOffset(position, offset);
}

inline void ZHM2Camera1stp::CalculateAdditionalOrientation(float* direction)
{
    if (m_hitman->IsPickingLock())
    {
        float rotation[3] = {0.0f, m_angles[0], 0.0f};
        vrot(direction, rotation);
    }
    else
        m_angles[0] = 0.0f;
}

// SLUS 0x134230. No separate Windows body has been identified.
inline void ZHM2Camera1stp::ConstrainYawPitch(float* yaw, float* pitch)
{
    float length = sqrt(*yaw * *yaw + *pitch * *pitch);
    if (length > REH2_RADIANS(70.0f))
    {
        float scale = REH2_RADIANS(70.0f) / length;
        *yaw *= scale;
        *pitch *= scale;
    }
}

bool ZHM2Camera1stp::Save(ZSaveGame* save)
{
    ZHM2BaseCamera::Save(save);
    *save << m_angles[0];
    *save << m_angles[1];
    *save << m_angles[2];
    *save << m_eye;
    *save << m_near;
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_overlay);
    *save << m_night;
    *save << m_minPitch;
    return true;
}

bool ZHM2Camera1stp::Load(ZLoadGame* load)
{
    ZHM2Camera1stp::InitData();
    ZHM2BaseCamera::Load(load);
    *load >> m_angles[0];
    *load >> m_angles[1];
    *load >> m_angles[2];
    *load >> m_eye;
    *load >> m_near;
    unsigned int ref;
    *load >> ref;
    m_overlay = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *load >> m_night;
    *load >> m_minPitch;
    ZHM2Camera1stp::InitData();
    return true;
}

void ZHM2Camera1stp::InitData()
{
    m_nightMsg = REH2_REGISTER_MESSAGE("MSG_NIGHTVISIONMODE", 630);
}

void ZHM2Camera1stp::NightvisionGoggles(bool enable)
{
    if (enable)
    {
        if (m_night)
            return;
        m_night = true;
        g_pSysInterface->m_currentRender->m_overlayView = true;
        unsigned int ref = ReadSceneCom("CUI");
        g_pSysInterface->m_engine->GeomRefToPtr(ref);
        ZHM2NightvisionCamera* camera = static_cast<ZHM2NightvisionCamera*>(m_overlay);
        if (camera)
        {
            camera->InitDistToOverlay();
            camera->m_camera = m_geom;
            g_pSysInterface->m_currentRender->AddCamera(camera, 1200.0f);
            camera->m_camera->m_lightMultiplier = 6.0f;
            camera->m_camera->m_nightVision = 1;
            camera->HideOverlay(false);
            camera->MakeActive();
        }
        unsigned int ui = ReadSceneCom("CUI");
        m_geom->SendCommand(ui, m_nightMsg, (void*)1);
    }
    else
    {
        if (!m_night)
            return;
        m_night = false;
        g_pSysInterface->m_currentRender->m_overlayView = false;
        ZHM2NightvisionCamera* camera = static_cast<ZHM2NightvisionCamera*>(m_overlay);
        if (camera)
        {
            camera->MakeInactive();
            camera->HideOverlay(true);
            camera->m_camera->m_lightMultiplier = 1.0f;
            camera->m_camera->m_nightVision = 0;
            g_pSysInterface->m_currentRender->RemoveCamera(camera);
            camera->m_camera = 0;
        }
        unsigned int ui = ReadSceneCom("CUI");
        m_geom->SendCommand(ui, m_nightMsg, 0);
    }
}
