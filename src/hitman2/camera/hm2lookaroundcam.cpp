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
class ZHM2LookAroundCam : public ZHM2BaseCamera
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

    void InitialDirection(float* position, float* focal);
    void SetInitialAngles(REF oldCamera);
    void SetInitialAnglesFirstPersonMode();
    void UpdateCamera();
    void UpdateCameraTrans();
    void CollisionSetPosCam();
    void CalculatePosition(float horizontal, float vertical);
    bool CameraCollisionDetection(float* position, float* length);
    void SetCameraAtPositionLength(float* position, float length);
    void UpdateInput();
    void ConstrainInput(float x, float y);
    void ConstrainCameraOrientation();
    void CalculateActionOffsets(float* position);
    void InitiateTransition();
    void TurnHitmanToCameraOrientation();

    enum { TransitionSteps = 5 };

    bool m_transition;
    bool m_looking;
    bool m_unknown_01a3;
    V2 m_angles;
    V2 m_delta;
    V3 m_offsets[4];
    V3 m_directionA;
    float m_initialLength;
    V2 m_step;
    int m_remaining;
    bool m_leaning;
    float m_limit;
    float m_initialYaw;
    float m_initialPitch;
    V3 m_directionB;
    float m_followYaw;
    float m_followPitch;
    float m_distance;
    bool m_firstPerson;
    bool m_turning;
    bool m_turned;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_HM2LookAroundCamera_ClassInfo(
    "ZCAMERA_HM2LookAroundCamera", sizeof(ZHM2LookAroundCam), 0, "HM2LookAroundCamera", "ZCAMERA",
    1001, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZHM2LookAroundCam>::AllocOne);

#include "engine/system/actionmapdefinition.h"

SInputActionDefinition ZActionMapActionsHM2LookAround[] = {
    {"CameraResetPos", ActionActivation::Tap, "GC_ABUTRIGHT", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(HM2LookAround, false)

void ZHM2LookAroundCam::Init(ZCAMERA* camera, DBREAD& input)
{
    ZHM2LookAroundCam::InitData();
    ZHM2BaseCamera::Init(camera, input);
    m_anglesA[0] = 0.0f;
    m_anglesA[1] = 0.0f;
    m_currentDist = m_preferredDist = 300.0f;
    vset(m_focalOffset, 0.0f, 0.0f, 0.0f);
    InitializeCameraLengthParamters(300.0f, -20.0f);
    m_angles[0] = m_angles[1] = 0.0f;
    m_transition = false;
    m_looking = false;
    m_step[0] = 0.0f;
    m_step[1] = 0.0f;
    m_remaining = 0;
    m_leaning = false;
    m_firstPerson = false;
    m_turning = false;
    m_turned = false;
    m_limit = REH2_RADIANS(45.0f);
}

void ZHM2LookAroundCam::End()
{
    // Both Windows builds and SLUS remove the stick action map here.
    EndStickCamera();
}

void ZHM2LookAroundCam::ActivateCamera(CMAINCAMERACONTROL* control)
{
    ZHM2BaseCamera::ActivateCamera(control);
    control->SetCrossHairMode(SigteMode::Center, 0);
    unsigned int oldCamera = control->GetOldCam();
    if (!m_hitman->m_wasFirstPersonA && m_hitman->m_modes[0] != ZHITMAN2::FirstPerson)
        SetInitialAngles(oldCamera);
    else
    {
        SetInitialAnglesFirstPersonMode();
        m_hitman->m_wasFirstPersonA = false;
    }
    g_pSysInterface->m_actions->ActivateMap("HM2LOOKAROUNDCAM");
    m_active = true;
    m_delta[0] = 0.0f;
    m_delta[1] = 0.0f;
    m_hitman->PushControlMode(ZHITMAN2::ThirdPerson);
    ReadCameraDistances(m_currentDist, m_preferredDist);
    if (m_currentDist < 0.0f)
        m_currentDist = m_preferredDist = 300.0f;
    UpdateCamera();
}

void ZHM2LookAroundCam::DeactivateCamera()
{
    m_currentDist = m_distance;
    ZHM2BaseCamera::DeactivateCamera();
    g_pSysInterface->m_actions->DeActivateMap("HM2LOOKAROUNDCAM");
    m_hitman->PopControlMode();
}

inline void ZHM2LookAroundCam::InitialDirection(float* position, float* focal)
{
    vsub(m_directionA, position, focal);
    m_initialLength = vnorm(m_directionA);
    m_initialYaw = m_angles[0] = GetAngle(m_directionA[2], -m_directionA[0]);
    m_initialPitch = m_angles[1] = ASIN(m_directionA[1]);
    FollowGeom()->GetLocalVect(m_directionA);
    vset(m_directionB, 0.0f, 0.0f, 1.0f);
    FollowGeom()->GetRootVect(m_directionB);
    m_followYaw = GetAngle(m_directionB[2], -m_directionB[0]);
    float& pitch = m_followPitch;
    pitch = ASIN(m_directionB[1]);
    m_offset[0] = m_offset[1] = m_offset[2] = 0.0f;
}

void ZHM2LookAroundCam::SetInitialAngles(REF oldCamera)
{
    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(oldCamera);
    if (camera)
    {
        M33 matrix;
        V3 position, focal;
        camera->GetRootTM(matrix, position);
        focal[0] = focal[1] = focal[2] = 0.0f;
        GetFocalPos(focal, false);
        InitialDirection(position, focal);
    }
}

void ZHM2LookAroundCam::SetInitialAnglesFirstPersonMode()
{
    V3 position, focal;
    position[0] = position[1] = position[2] = 0.0f;
    GetFocalPos(focal, false);
    vcpy(position, focal);
    FollowGeom()->GetLocalPoint(position);
    position[2] += 300.0f;
    FollowGeom()->GetRootPoint(position);
    InitialDirection(position, focal);
}

void ZHM2LookAroundCam::FrameUpdate()
{
    if (m_active)
    {
        ZHM2BaseCamera::FrameUpdate();
        if (!m_transition)
            UpdateCamera();
        else
            UpdateCameraTrans();
    }
}

float ZHM2LookAroundCam::GetQuality()
{
    bool look = m_hitman->m_lookAround;
    unsigned char turn = m_hitman->m_turnToCamera;
    bool firstPerson = false;
    int pose = m_hitman->m_cameraPose;
    if (m_hitman && m_hitman->IsDerivedFrom(ZHITMAN2::TypeID))
        firstPerson = m_hitman->m_modes[0] == ZHITMAN2::FirstPerson;
    if (pose == ZHITMAN2::CameraLeanRight || pose == ZHITMAN2::CameraLeanLeft)
    {
        look = true;
        m_leaning = true;
        if (!m_active && firstPerson)
            m_firstPerson = true;
    }
    else
        m_leaning = false;
    if (m_active && !look && m_looking)
    {
        if (turn)
            TurnHitmanToCameraOrientation();
        else
            InitiateTransition();
    }
    if (m_turning && m_turned)
        m_turning = false;
    m_looking = look;
    if (look || m_transition || m_turning)
        return 5100.0f;
    return 1.0f;
}

void ZHM2LookAroundCam::UpdateCamera()
{
    UpdateInput();
    ConstrainCameraOrientation();
    CalculatePosition(m_angles[0], m_angles[1]);
    CollisionSetPosCam();
}

void ZHM2LookAroundCam::UpdateCameraTrans()
{
    CalculatePosition(m_angles[0] + (float(TransitionSteps) - m_remaining) * m_step[0],
                      m_angles[1] + (float(TransitionSteps) - m_remaining) * m_step[1]);
    CollisionSetPosCam();
    if (--m_remaining <= 0)
        m_transition = false;
}

void ZHM2LookAroundCam::CollisionSetPosCam()
{
    float length;
    if (CameraCollisionDetection(m_positionA, &length))
    {
        SetCameraAtPositionLength(m_positionA, length);
        m_distance = length;
    }
    else
        m_distance = m_currentDist;
    V3 focal, look;
    GetFocalPos(focal, false);
    GetFocalPos(look, true);
    SetPosLookPos(m_positionA, look);
    mreset(m_matrixA);
    m_geom->GetRootMat(m_matrixA);
}

void ZHM2LookAroundCam::CalculatePosition(float horizontal, float vertical)
{
    m_currentDist = DistPul(m_currentDist, m_preferredDist, 10.0f);
    V3 position, direction;
    GetFocalPos(position, false);
    CameraCalcRotVector(direction, horizontal, vertical);
    PlaceCamera(this, position, direction, m_currentDist);
}

bool ZHM2LookAroundCam::CameraCollisionDetection(float* position, float* length)
{
    return CheckCameraLength(position, length);
}

void ZHM2LookAroundCam::SetCameraAtPositionLength(float* position, float length)
{
    AdjustCameraLength(position, length);
}

#define REH2_WRAP_ANGLE_DELTA(delta) \
    do { \
        if ((delta) > 3.14159265f) \
            (delta) -= 6.28318531f; \
        else if ((delta) < -3.14159265f) \
            (delta) += 6.28318531f; \
    } while (0)

void ZHM2LookAroundCam::UpdateInput()
{
    if (m_turning)
        return;
    float horizontal = m_angles[0];
    float vertical = m_angles[1];
    V3 movement;
    ReadUserInput(movement);
    if (g_pSysInterface->m_useGameController)
        vscalar(movement, 1.0f);
    else
        vscalar(movement, 0.04f);
    ConstrainInput(movement[0], movement[1]);
    if (g_pSysInterface->m_actions->CheckAction("CameraDistanceZoomIn", 0))
        m_preferredDist = 150.0f;
    else if (g_pSysInterface->m_actions->CheckAction("CameraDistanceZoomOut", 0))
        m_preferredDist = 300.0f;

    m_delta[0] += m_angles[0] - horizontal;
    m_delta[1] += m_angles[1] - vertical;
    REH2_WRAP_ANGLE_DELTA(m_delta[0]);
    REH2_WRAP_ANGLE_DELTA(m_delta[1]);
}

void ZHM2LookAroundCam::ConstrainInput(float x, float y)
{
    float horizontal = m_angles[0] - x;
    float vertical = m_angles[1] + y;
    if (!m_leaning)
    {
        m_angles[0] = horizontal;
        m_angles[1] = vertical;
        return;
    }

    x = horizontal - m_initialYaw;
    y = vertical - m_initialPitch;
    if (x > 3.14159265f)
        x -= 6.28318531f;
    if (x < -3.14159265f)
        x += 6.28318531f;
    if (y > 3.14159265f)
        y -= 6.28318531f;
    V3 direction;
    CameraCalcRotVector(direction, horizontal, vertical);
    float angle = ACOS(vdot(direction, m_directionB));
    if (angle > m_limit)
    {
        float scale = m_limit / angle;
        float start = m_initialYaw;
        if (start > 3.14159265f)
            start -= 6.28318531f;
        m_angles[0] = start + x * scale;
        m_angles[1] = m_initialPitch + y * scale;
    }
    else
    {
        m_angles[0] = horizontal;
        m_angles[1] = vertical;
    }
}

void ZHM2LookAroundCam::ConstrainCameraOrientation()
{
    if (m_angles[0] < 0.0f)
        m_angles[0] += 6.28318531f;
    else if (m_angles[0] > 6.28318531f)
        m_angles[0] -= 6.28318531f;
    if (m_angles[1] < -REH2_RADIANS(60.0f))
        m_angles[1] = -REH2_RADIANS(60.0f);
    else if (m_angles[1] > REH2_RADIANS(89.0f))
        m_angles[1] = REH2_RADIANS(89.0f);
}

void ZHM2LookAroundCam::CalculateActionOffsets(float* position)
{
    if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraLeanLeft)
        vpul(m_offset, m_offset, m_offsets[CameraActionOffset::Lean], 0.025f);
    else if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraLeanRight)
        CameraActionOffset::LeanRight(*this, m_offsets[CameraActionOffset::Lean]);
    else if (static_cast<ZHITMAN2*>(FollowGeom())->m_cameraPose == ZHITMAN2::CameraCrouch)
        vpul(m_offset, m_offset, m_offsets[CameraActionOffset::Crouch], 0.025f);
    else
        CameraActionOffset::ReturnToCenter(*this, 0.15f);

    V3 offset;
    ApplyActionOffset(position, offset);
}

void ZHM2LookAroundCam::GetFocalPos(float* position, bool offset)
{
    ZHM2BaseCamera::GetFocalPos(position, false);
    if (offset)
        CalculateActionOffsets(position);
}

void ZHM2LookAroundCam::InitiateTransition()
{
    m_transition = true;
    m_step[0] = -m_delta[0];
    REH2_WRAP_ANGLE_DELTA(m_step[0]);
    m_remaining = TransitionSteps;
    m_step[0] *= (1.0f / TransitionSteps);
    m_step[1] = -m_delta[1] * (1.0f / TransitionSteps);
}

#undef REH2_WRAP_ANGLE_DELTA

bool ZHM2LookAroundCam::Is1stPerson()
{
    return false;
}

void ZHM2LookAroundCam::TurnHitmanToCameraOrientation()
{
    m_turning = true;
    m_turned = false;
    V3 direction;
    M33 matrix;
    vcpy(direction, m_matrixA);
    direction[1] = 0.0f;
    vneg(direction);
    createmat(matrix, direction, 0);
    m_hitman->TurnHitmanToOrientation(matrix, &m_turned);
    m_hitman->m_turnToCamera = false;
}

void ZHM2LookAroundCam::InitData()
{
    CameraActionOffset::Init(m_offsets, 65.0f, 80.0f, -70.0f, 0.0f);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapHM2LookAroundInstance, "HM2LookAround", 0);
    g_pSysInterface->m_actions->DeActivateMap("HM2LookAround");
}

bool ZHM2LookAroundCam::Save(ZSaveGame* save)
{
    ZHM2BaseCamera::Save(save);
    *save << m_angles[0];
    *save << m_angles[1];
    // Both versions write the transition and look flags twice.
    *save << m_transition;
    *save << m_looking;
    *save << m_transition;
    *save << m_looking;
    *save << m_unknown_01a3;
    *save << m_delta[0];
    *save << m_delta[1];
    *save << m_directionA;
    *save << m_initialLength;
    *save << m_step[0];
    *save << m_step[1];
    *save << m_remaining;
    *save << m_leaning;
    *save << m_limit;
    *save << m_initialYaw;
    *save << m_initialPitch;
    *save << m_directionB;
    *save << m_followYaw;
    *save << m_followPitch;
    *save << m_firstPerson;
    *save << m_turning;
    *save << m_turned;
    *save << m_distance;
    return true;
}

bool ZHM2LookAroundCam::Load(ZLoadGame* load)
{
    ZHM2BaseCamera::Load(load);
    *load >> m_angles[0];
    *load >> m_angles[1];
    *load >> m_transition;
    *load >> m_looking;
    *load >> m_transition;
    *load >> m_looking;
    *load >> m_unknown_01a3;
    *load >> m_delta[0];
    *load >> m_delta[1];
    *load >> m_directionA;
    *load >> m_initialLength;
    *load >> m_step[0];
    *load >> m_step[1];
    *load >> m_remaining;
    *load >> m_leaning;
    *load >> m_limit;
    *load >> m_initialYaw;
    *load >> m_initialPitch;
    *load >> m_directionB;
    *load >> m_followYaw;
    *load >> m_followPitch;
    *load >> m_firstPerson;
    *load >> m_turning;
    *load >> m_turned;
    *load >> m_distance;
    InitData();
    return true;
}
