#include "hitman2/camera/hm2basecamera.h"
#include "hitman2/characters/zhitman2.h"
#include "engine/camera/cameracontrol.h"
#include "engine/eventsbase/sigtemode.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/actions.h"
#include "hitman2/camera/hm2basecamera_inline.h"

#pragma pack(push, 1)
class ZHM2StickCam : public ZHM2BaseCamera
{
public:
    virtual void Init(ZCAMERA* camera, DBREAD& input);
    virtual void End();
    virtual void ActivateCamera(CMAINCAMERACONTROL* control);
    virtual void DeactivateCamera();
    virtual void FrameUpdate();
    virtual float GetQuality();
    virtual void GetFocalPos(float* position, bool offset);
    virtual bool Is1stPerson();
    virtual void InitData();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);

    virtual void GetFocalOffset(float* position);
    void UpdateCamera();
    void CalculatePosition();
    bool CameraCollisionDetection(float* position, float* length);
    void SetCameraAtPositionLength(float* position, float length);
    void UpdateInput();
    void ConstrainCameraOrientation();
    void CalculateActionOffsets(float* position);
    void CalculateAdditionalOrientation(float* position, float* target);

    float m_angles[2];
    float m_distance;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_HM2StickCamera_ClassInfo(
    "ZCAMERA_HM2StickCamera", sizeof(ZHM2StickCam), 0, "HM2StickCamera", "ZCAMERA",
    1001, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZHM2StickCam>::AllocOne);

#include "engine/system/actionmapdefinition.h"

SInputActionDefinition ZActionMapActionsHM2StickCam[] = {
    {"CameraResetPos", ActionActivation::Tap, "GC_ABUTRIGHT", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(HM2StickCam, false)

void ZHM2StickCam::Init(ZCAMERA* camera, DBREAD& input)
{
    ZHM2StickCam::InitData();
    ZHM2BaseCamera::Init(camera, input);
    m_anglesA[0] = 0.0f;
    m_anglesA[1] = REH2_RADIANS(10.0f);
    m_distance = m_currentDist = m_preferredDist = 300.0f;
    vset(m_focalOffset, 0.0f, -8.0f, 0.0f);
    InitializeCameraLengthParamters(300.0f, -20.0f);
    m_angles[0] = 0.0f;
    m_angles[1] = REH2_RADIANS(10.0f);
    m_distance = m_preferredDist;
}

void ZHM2StickCam::End()
{
    EndStickCamera();
}

void ZHM2StickCam::ActivateCamera(CMAINCAMERACONTROL* control)
{
    ZHM2BaseCamera::ActivateCamera(control);
    control->SetCrossHairMode(SigteMode::Center, 0);
    if (g_pSysInterface->m_engine->GeomRefToPtr(control->GetOldCam()))
    {
        SetInitialAngles();
        m_angles[1] = m_anglesA[1];
    }
    g_pSysInterface->m_actions->ActivateMap("HM2StickCam");
    ReadCameraDistances(m_currentDist, m_distance);
    m_collision->ResetColiLengthTimed();
    if (m_currentDist < 0.0f)
    {
        m_distance = 300.0f;
        m_currentDist = m_preferredDist;
    }
    UpdateCamera();
    m_active = true;
}

void ZHM2StickCam::DeactivateCamera()
{
    ZHM2BaseCamera::DeactivateCamera();
    g_pSysInterface->m_actions->DeActivateMap("HM2StickCam");
}

void ZHM2StickCam::FrameUpdate()
{
    if (m_active)
    {
        ZHM2BaseCamera::FrameUpdate();
        if (!m_hitman->m_climbActive)
            UpdateCamera();
    }
}

bool ZHM2StickCam::Is1stPerson()
{
    return false;
}

float ZHM2StickCam::GetQuality()
{
    if (m_hitman->m_modes[0] == ZHITMAN2::ThirdPerson)
        return 5002.0f;
    return m_hitman->m_stickCamPriority;
}

// The nested comparisons reevaluate the selected camera distance.
#define STICK_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define STICK_MAX(a, b) (((a) > (b)) ? (a) : (b))

void ZHM2StickCam::UpdateCamera()
{
    UpdateInput();
    ConstrainCameraOrientation();
    CalculatePosition();
    float length;
    bool collided = CameraCollisionDetection(m_positionA, &length);
    m_currentDist = DistPul(m_currentDist, m_distance, 10.0f);
    if (collided)
        m_currentDist = STICK_MIN(length, m_currentDist);

    m_currentDist = STICK_MIN(m_currentDist, STICK_MAX(m_collision->TimedDistance(), 100.0f));
    m_currentDist = STICK_MIN(300.0f, STICK_MAX(20.0f, m_currentDist));
    SetCameraAtPositionLength(m_positionA, m_currentDist);
    float focal[3], look[3];
    GetFocalPos(focal, false);
    GetFocalOffset(focal);
    GetFocalPos(look, true);
    GetFocalOffset(look);
    SetPosLookPos(m_positionA, look);
}

void ZHM2StickCam::CalculatePosition()
{
    m_distance = DistPul(m_distance, m_preferredDist, 10.0f);
    float position[3], up[3], direction[3], matrix[9];
    {
        float orientation[9];
        FollowGeom()->GetRootTM(matrix, position);
        GetFocalPos(position, false);
        GetFocalOffset(position);
        CameraCalcRotVector(direction, 0.0f, m_angles[1]);
        vset(up, 0.0f, 1.0f, 0.0f);
        createmat(orientation, matrix, up);
        vmmul(direction, orientation);
        PlaceCamera(this, position, direction, m_distance);
    }
}

bool ZHM2StickCam::CameraCollisionDetection(float* position, float* length)
{
    return CheckCameraLength(position, length);
}

void ZHM2StickCam::SetCameraAtPositionLength(float* position, float length)
{
    AdjustCameraLength(position, length);
}

void ZHM2StickCam::UpdateInput()
{
    float movement[3];
    ReadUserInput(movement);
    if (g_pSysInterface->m_useGameController)
        vscalar(movement, m_hitman->m_inputScale->m_value * 2.5f);
    else
        vscalar(movement, 0.04f);
    movement[1] *= double(m_hitman->m_aimScale);
    m_angles[0] += movement[0];
    m_angles[1] += movement[1];
    if (g_pSysInterface->m_actions->CheckAction("CameraDistanceZoomIn", 0))
    {
        m_preferredDist = 150.0f;
        float length = STICK_MAX(m_collision->m_length - m_collision->m_radius, 0.0f);
        if (length > 150.0f && length < 300.0f)
            m_distance = length;
    }
    else if (g_pSysInterface->m_actions->CheckAction("CameraDistanceZoomOut", 0))
    {
        m_preferredDist = 300.0f;
        m_collision->ResetColiLengthTimed();
    }
    m_angles[1] -= m_hitman->GetWeaponRecoilY() * 0.1f;
}

#undef STICK_MIN
#undef STICK_MAX

void ZHM2StickCam::ConstrainCameraOrientation()
{
    ConstrainCameraYaw(m_angles[0]);
    if (m_angles[1] < -REH2_RADIANS(60.0f))
        m_angles[1] = -REH2_RADIANS(60.0f);
    else if (m_angles[1] > REH2_RADIANS(82.0f))
        m_angles[1] = REH2_RADIANS(82.0f);
}

void ZHM2StickCam::CalculateActionOffsets(float* position)
{
    if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraLeanLeft)
        vpul(m_offset, m_offset, m_offsets[CameraActionOffset::Lean], 0.025f);
    else if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraLeanRight)
        CameraActionOffset::LeanRight(*this, m_offsets[CameraActionOffset::Lean]);
    else if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == 4)
        vpul(m_offset, m_offset, m_offsets[CameraActionOffset::AlternateLean], 0.025f);
    else if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == 8)
        CameraActionOffset::LeanRight(*this, m_offsets[CameraActionOffset::AlternateLean]);
    else if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraCrouch)
        vpul(m_offset, m_offset, m_offsets[CameraActionOffset::Crouch], 0.04f);
    else if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraSneak)
        vpul(m_offset, m_offset, m_offsets[CameraActionOffset::Sneak], 0.14f);
    else
        CameraActionOffset::ReturnToCenter(*this, 0.04f);

    float offset[3];
    ApplyActionOffset(position, offset);
}

void ZHM2StickCam::GetFocalPos(float* position, bool offset)
{
    ZHM2BaseCamera::GetFocalPos(position, false);
    position[1] -= 8.0f;
    if (offset)
        CalculateActionOffsets(position);
}

void ZHM2StickCam::GetFocalOffset(float* position)
{
    if (m_angles[1] < -REH2_RADIANS(30.0f))
    {
        float matrix[9], origin[3], direction[3], local[3];
        FollowGeom()->GetRootTM(matrix, origin);
        vcpy(direction, matrix);
        float offset = (m_angles[1] - -REH2_RADIANS(30.0f)) * -152.788742f;
        vcpy(local, m_positionA);
        FollowGeom()->GetLocalPoint(local);
        local[1] = 0.0f;
        float limit = vlen(local) - 10.0f;
        if (offset > limit)
            offset = limit;
        vsetlen(direction, offset);
        vadd(position, direction);
    }
    else if (m_angles[1] > REH2_RADIANS(50.0f))
    {
        float matrix[9], origin[3], direction[3];
        FollowGeom()->GetRootTM(matrix, origin);
        vcpy(direction, matrix);
        float offset = (m_angles[1] - REH2_RADIANS(50.0f)) * -41.6696548f;
        vsetlen(direction, offset);
        vadd(position, direction);
    }
}

inline void ZHM2StickCam::CalculateAdditionalOrientation(float* position, float* target)
{
    if (m_hitman->IsPickingLock())
    {
        float direction[3];
        float rotation[3] = {0.0f, m_angles[0], 0.0f};
        vsub(direction, target, position);
        vrot(direction, rotation);
        vadd(target, position, direction);
    }
    else
        m_angles[0] = 0.0f;
}

void ZHM2StickCam::InitData()
{
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapHM2StickCamInstance, "HM2StickCam", 0);
    g_pSysInterface->m_actions->DeActivateMap("HM2StickCam");
}

bool ZHM2StickCam::Save(ZSaveGame* save)
{
    ZHM2BaseCamera::Save(save);
    *save << m_angles[0];
    *save << m_angles[1];
    *save << m_distance;
    return true;
}

bool ZHM2StickCam::Load(ZLoadGame* load)
{
    ZHM2BaseCamera::Load(load);
    *load >> m_angles[0];
    *load >> m_angles[1];
    *load >> m_distance;
    InitData();
    return true;
}
