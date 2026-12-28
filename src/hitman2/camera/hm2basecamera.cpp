#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\camera\\hm2basecamera.cpp"

#include "hitman2/camera/hm2basecamera.h"
#include "hitman2/camera/hm2cameraclass.h"
#include "hitman2/characters/zhitman2.h"
#include "hitman2/characters/hitmanground.h"
#include "engine/camera/cameracontrol.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/geomsbase/zgate.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/system/sysinput.h"
#include "engine/system/cconfiguration.h"
#include "hitman2/camera/hm2basecamera_inline.h"
#include "hitman2/camera/hm2followroom_inline.h"
#include <string.h>
#include "engine/geomsextend/ziklnkobj.h"
#include "engine/geomsextend/zplayer.h"

#include "engine/system/actionmapdefinition.h"

SInputActionDefinition ZActionMapActionsHM2BaseCamera[] = {
    {"CameraDistanceZoomIn", ActionActivation::Tap, "M_WHEEL_UP", "0", 0, 0, 0},
    {"CameraDistanceZoomOut", ActionActivation::Tap, "M_WHEEL_DOWN", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(HM2BaseCamera, false)

void ZHM2BaseCamera::Init(ZCAMERA* camera, DBREAD& input)
{
    ZBaseCamera::Init(camera, input);
    m_hitman = GetHitmanGround();
    vset(m_positionA, 0.0f, 0.0f, 0.0f);
    vset(m_vectorA, 0.0f, 0.0f, 0.0f);
    m_anglesB[0] = 0.0f;
    m_anglesB[1] = 0.0f;
    vset(m_positionC, 0.0f, 0.0f, 0.0f);
    mreset(m_matrixB);
    vset(m_focalOffset, 0.0f, 0.0f, 0.0f);
    vset(m_offset, 0.0f, 0.0f, 0.0f);
    m_control = 0;
    ZHM2BaseCamera::InitData();
    m_active = false;
    Deactivate(EventType::FrameUpdate, false);
}

void ZHM2BaseCamera::End()
{
    g_pSysInterface->m_actions->RemoveActionMap("HM2BaseCamera");
    if (m_collision)
        delete m_collision;
}

void ZHM2BaseCamera::Init2()
{
    m_collisionDist = 1.0e38f;
    m_time = TIMETYPE();
}

void ZHM2BaseCamera::ActivateCamera(CMAINCAMERACONTROL* control)
{
    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(m_hitman->GetHitmanCamera());
    if (camera->IsDerivedFrom(ZHM2CameraClass::TypeID))
        static_cast<ZHM2CameraClass*>(camera)->m_controller = this;
    ZBaseCamera::ActivateCamera(control);
    m_control = control;
    Activate(EventType::FrameUpdate);
}

void ZHM2BaseCamera::DeactivateCamera()
{
    m_active = false;
    Deactivate(EventType::FrameUpdate, false);
    g_pSysInterface->m_engine->GetSceneCom()->SetVal("CameraCurrentDist", m_currentDist, CCOM_TYPE_FLOAT);
    g_pSysInterface->m_engine->GetSceneCom()->SetVal("CameraPreferredDist", m_preferredDist, CCOM_TYPE_FLOAT);
}

void ZHM2BaseCamera::FrameUpdate()
{
    if (Is1stPerson())
        CalcCameraRoomHint1stPerson();
    else
        CalcCameraRoomHint3rdPerson();
}

bool ZHM2BaseCamera::Is1stPerson()
{
    return true;
}

void ZHM2BaseCamera::CalcCameraRoomHint1stPerson()
{
    ZROOM* room = 0;
    ZGEOM* follow = FollowGeom();
    if (follow->IsDerivedFrom(ZPlayer::TypeID))
        FollowRoom(follow, room);
    m_geom->SetCurrentRoomHint(room);
}

void ZHM2BaseCamera::CalcCameraRoomHint3rdPerson()
{
    ZROOM* room = 0;
    ZGEOM* follow = FollowGeom();
    if (follow->IsDerivedFrom(ZPlayer::TypeID))
    {
        float pos[3], direction[3];
        OriginInRoot(pos, follow);
        GetFocalPos(pos, false);
        GetFocalOffset(pos);
        vsub(direction, pos, m_positionA);
        SExtendedImpactInfo impact;
        impact.fPercent = 1.0f;
        if (g_pSysInterface->m_renderer->m_collision->CalcLineColi(
            &impact, GT_Gates, m_positionA, direction, false, ~0u, true, false) && impact.pBaseGeom)
        {
            ZGATE* gate = static_cast<ZGATE*>(impact.pBaseGeom->m_pExtraGeom);
            if (gate->IsOpen())
            {
                REFTAB* links = gate->GetGates();
                if (links && links->Count())
                {
                    ZBaseGeom* other = g_pSysInterface->m_engine->GeomRefToBasePtr(links->GetRefNr(0));
                    if (other)
                        room = static_cast<ZROOM*>(other->ParentGroup());
                }
            }
        }
        if (!room)
            FollowRoom(follow, room);
    }
    m_geom->SetCurrentRoomHint(room);
}

void ZHM2BaseCamera::GetFocalOffset(float*)
{
}

ZGEOM* ZHM2BaseCamera::FollowGeom()
{
    if (!m_control)
        return 0;
    return g_pSysInterface->m_engine->GeomRefToPtr(m_control->m_follow);
}

inline REF ZHM2BaseCamera::FollowRef()
{
    return m_control ? m_control->m_follow : 0;
}

void ZHM2BaseCamera::SetInitialAngles()
{
    float matrix[9], position[3];
    FollowGeom()->GetRootTM(matrix, position);
    vcpy(position, matrix);
    m_anglesA[0] = GetAngle(position[2], -position[0]);
    m_anglesA[1] = 0.0f;
    if (FollowGeom()->IsDerivedFrom(ZHITMAN2::TypeID))
        m_anglesA[1] = -InitialPitch(position);
}

// SLUS and the earlier EXE assume the camera reference resolves.
// Both reach CalculateAnglesFromPosition even if the lookup fails.
inline void ZHM2BaseCamera::SampleCameraOrientation(REF ref)
{
    SScreenSelect select;
    m_geom->GetScreenSelect(&select, false, GeomCollision::Background | GeomCollision::Shot | GeomCollision::Coli3, 0.0f);
    float direction[3];
    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (camera)
    {
        SScreenSelect target;
        ScreenSelectHack(&target, camera);
        float focal[3];
        GetFocalPos(focal, true);
        vsub(direction, target.p0, focal);
    }
    CalculateAnglesFromPosition(direction, m_anglesA, m_anglesA + 1);
}

inline void ZHM2BaseCamera::CalculateAnglesFromPosition(float* direction, float* yaw, float* pitch)
{
    float angle = GetAngle(direction[2], -direction[0]);
    angle = LimAngle(angle);
    if ((angle += 3.14159265f) > 6.28318531f)
        angle -= 6.28318531f;
    *yaw = angle;
    float horizontal[2];
    horizontal[0] = direction[0];
    horizontal[1] = direction[2];
    float length = v2len(horizontal);
    angle = GetAngle(length, direction[1]);
    if (angle > 3.14159265f)
        angle -= 6.28318531f;
    *pitch = -angle;
}

inline bool ZHM2BaseCamera::ScreenSelectHack(SScreenSelect* result, ZCAMERA* camera)
{
    COLI hit;
    vset(hit.lp, 0.0f, 0.0f, 0.0f);
    camera->GetRootPoint(hit.lp);
    vset(hit.ln, 0.0f, 0.0f, camera->m_viewDistance);
    camera->GetRootVect(hit.ln);
    hit.m_bBothSides = false;
    bool found = true;
    do
    {
        hit.t = 1.0f;
        if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(&hit, GT_StdObjs, GeomCollision::Camera, -1, true, true))
        {
            if (g_pSysInterface->m_engine->GeomRefToBasePtr(hit.ColiRef))
            {
                vcpy(result->p0, hit.cp);
                result->rGeom = hit.ColiRef;
                vaddscalar(hit.lp, hit.ln, 50.0f / vlen(hit.ln));
                vsetlen(hit.ln, vlen(hit.ln) - 50.0f);
                found = true;
            }
        }
        else
        {
            vadd(result->p0, hit.lp, hit.ln);
            result->rGeom = 0;
            found = false;
        }
    } while (result->rGeom == FollowRef());
    if (!found)
        vadd(result->p0, hit.lp, hit.ln);
    return found;
}

inline float ZHM2BaseCamera::AngPul(float angle, float target, float step)
{
    float difference = LimAngle(target - angle);
    if (fast_fabs(angle - target) > 3.14159265f)
    {
        if (difference > 0.0f)
            target += 6.28318531f;
        else
            angle += 6.28318531f;
    }
    if (fast_fabs(difference) > step)
        target = angle + (target - angle) * (step / fast_fabs(difference));
    if (target > 6.28318531f)
        target -= 6.28318531f;
    return target;
}

float ZHM2BaseCamera::DistPul(float distance, float target, float step)
{
    float difference = fast_fabs(distance - target);
    if (difference > step)
        return distance + (target - distance) * (step / difference);
    return target;
}

// SLUS 0x137430 and the earlier EXE 0x5324c0 wrap at most once.
float ZHM2BaseCamera::LimAngle(float angle)
{
    if (angle < -3.14159265f)
        angle += 6.28318531f;
    if (angle > 3.14159265f)
        angle -= 6.28318531f;
    return angle;
}

void ZHM2BaseCamera::SendCameraHeading()
{
    m_geom->SendCommand(FollowGeom(), m_heading, m_anglesA);
}

void ZHM2BaseCamera::SetCamPosDir(const float* pos, const float* direction)
{
    createmat(m_matrixA, direction, 0);
    m_geom->SetRootTM(m_matrixA, pos);
}

void ZHM2BaseCamera::SetPosLookPos(float* pos, float* target)
{
    float direction[3];
    vsub(direction, target, pos);
    SetCamPosDir(pos, direction);
}

void ZHM2BaseCamera::GetFocalPos(float* pos, bool offset)
{
    if (offset)
        vcpy(pos, m_focalOffset);
    else
        pos[0] = pos[1] = pos[2] = 0.0f;
    if (FollowGeom()->IsDerivedFrom(ZIKLNKOBJ::TypeID))
        static_cast<ZIKLNKOBJ*>(FollowGeom())->GetFocalPoint(pos);
    else
        FollowGeom()->GetRootPoint(pos);
}

inline void ZHM2BaseCamera::AddFocalPos(float* pos, bool offset)
{
    float focal[3];
    GetFocalPos(focal, offset);
    vadd(pos, focal);
}

inline void ZHM2BaseCamera::GetVectorCameraFocal(float* direction, bool offset)
{
    float focal[3];
    GetFocalPos(focal, offset);
    vsub(direction, focal, m_positionA);
}

void ZHM2BaseCamera::InitializeCameraLengthParamters(float length, float limit)
{
    m_length = length;
    m_scale = -1.0f / (length * length);
    m_value = 0.0f;
    m_limit = limit;
}

inline float ZHM2BaseCamera::CalculateCameraLength(float, float pitch)
{
    if (pitch > 3.14159265f)
        pitch -= 6.28318531f;
    if (pitch >= 0.0f)
        return m_length;
    if (pitch < 0.0f)
    {
        float scale = (1.57079633f - fast_fabs(pitch)) * (1.0f / 1.57079633f);
        return m_length * scale * scale * scale;
    }
    return m_length;
}

inline void ZHM2BaseCamera::UpdateColiDist(float distance)
{
    if (distance < m_collisionDist)
    {
        m_collisionDist = distance;
        m_time = g_pSysInterface->m_frameTime;
    }
}

inline float ZHM2BaseCamera::GetShortestColiDist(float distance)
{
    if ((m_time + TIMETYPE(5)).secs > g_pSysInterface->m_frameTime.secs)
        return m_collisionDist;
    return distance;
}

inline float ZHM2BaseCamera::GetCameraFollowAngleDiff()
{
    float follow[3] = {0.0f, 0.0f, -1.0f};
    float camera[3] = {0.0f, 0.0f, 1.0f};
    FollowGeom()->GetRootVect(follow);
    m_geom->GetRootVect(camera);
    return ACOS(vdot(follow, camera));
}

void ZHM2BaseCamera::CameraCalcRotVector(float* out, float horizontal, float vertical)
{
    float angles[3];
    vset(out, 0.0f, 0.0f, 1.0f);
    vset(angles, -vertical, -horizontal, 0.0f);
    vrot(out, angles);
}

void ZHM2BaseCamera::InitActionOffsets()
{
    CameraActionOffset::Init(m_offsets, 75.0f, 80.0f, -71.0f, 0.0f);
    vset(m_offsets[CameraActionOffset::Sneak], 0.0f, -28.0f, 0.0f);
}

static inline float CameraFrameTime()
{
    return g_pSysInterface->m_frameDelta;
}

void ZHM2BaseCamera::ReadUserInput(float* movement)
{
    const float radians = 0.0174532925f;
    const float& frame = CameraFrameTime();
    movement[0] = movement[1] = movement[2] = 0.0f;
    if (g_pSysInterface->m_enableP5 && m_hitman->m_useP5)
    {
        P5InputData* glove = g_pSysInput->GetP5Input();
        if (!glove->clutch)
        {
            float x = 2.0f * glove->delta[0];
            float y = 2.0f * glove->delta[1];
            if (fast_fabs(x) > 0.0001220703125f)
                movement[0] = g_pSysInterface->GetConfiguration()->GetMouseSpeed() * x * radians;
            if (fast_fabs(y) > 0.0001220703125f)
            {
                if (g_pSysInterface->GetConfiguration()->GetInvertMouse())
                    movement[1] = g_pSysInterface->GetConfiguration()->GetMouseSpeed() * y * -radians;
                else
                    movement[1] = g_pSysInterface->GetConfiguration()->GetMouseSpeed() * y * radians;
            }
        }
    }
    else if (g_pSysInterface->m_useGameController)
    {
        if (g_pSysInterface->m_actions->CheckAction("CameraLeft", 0))
            movement[0] = -(frame * (g_pSysInterface->m_actions->GetActionValue("CameraLeft") / 127.0f));
        else if (g_pSysInterface->m_actions->CheckAction("CameraRight", 0))
            movement[0] = frame * (g_pSysInterface->m_actions->GetActionValue("CameraRight") / 127.0f);
        if (g_pSysInterface->m_actions->CheckAction("CameraUp", 0))
            movement[1] = -(frame * (g_pSysInterface->m_actions->GetActionValue("CameraUp") / 127.0f));
        else if (g_pSysInterface->m_actions->CheckAction("CameraDown", 0))
            movement[1] = frame * (g_pSysInterface->m_actions->GetActionValue("CameraDown") / 127.0f);
        if (g_pSysInterface->GetConfiguration()->GetInvertMouse())
            movement[1] = -movement[1];
        movement[0] *= g_pSysInterface->GetConfiguration()->GetMouseSpeed();
        movement[1] *= g_pSysInterface->GetConfiguration()->GetMouseSpeed();
    }
    else
    {
        if (g_pSysInterface->m_mouseDelta[0] != 0.0f)
            movement[0] = g_pSysInterface->GetConfiguration()->GetMouseSpeed() * g_pSysInterface->m_mouseDelta[0] * radians;
        if (g_pSysInterface->m_mouseDelta[1] != 0.0f)
        {
            if (g_pSysInterface->GetConfiguration()->GetInvertMouse())
                movement[1] = g_pSysInterface->GetConfiguration()->GetMouseSpeed() * g_pSysInterface->m_mouseDelta[1] * -radians;
            else
                movement[1] = g_pSysInterface->GetConfiguration()->GetMouseSpeed() * g_pSysInterface->m_mouseDelta[1] * radians;
        }
    }
}

bool ZHM2BaseCamera::Save(ZSaveGame* save)
{
    ZBaseCamera::Save(save);
    *save << m_unknown_008a;
    // The two 16-byte transfers overlap each other and the start of m_positionA.
    save->Add(m_anglesA, 16);
    save->Add(m_anglesB, 16);
    *save << m_positionA;
    *save << m_positionB;
    *save << m_matrixA;
    *save << m_positionC;
    *save << m_matrixB;
    save->Add(m_focalOffset, 12);
    save->Add(m_offset, 12);
    save->Add(&m_currentDist, 4);
    save->Add(&m_preferredDist, 4);
    *save << m_collisionDist;
    *save << m_time;
    save->Add(&m_unknown_0138, 1);
    save->Add(&m_length, 16);
    save->Add(m_vectorA, 12);
    save->Add(m_vectorB, 12);
    return true;
}

bool ZHM2BaseCamera::Load(ZLoadGame* load)
{
    ZHM2BaseCamera::InitData();
    ZBaseCamera::Load(load);
    m_hitman = GetHitmanGround();
    *load >> m_unknown_008a;
    // The two 16-byte transfers overlap each other and the start of m_positionA.
    load->Get(m_anglesA, 16);
    load->Get(m_anglesB, 16);
    *load >> m_positionA;
    *load >> m_positionB;
    *load >> m_matrixA;
    *load >> m_positionC;
    *load >> m_matrixB;
    load->Get(m_focalOffset, 12);
    load->Get(m_offset, 12);
    load->Get(&m_currentDist, 4);
    load->Get(&m_preferredDist, 4);
    *load >> m_collisionDist;
    *load >> m_time;
    load->Get(&m_unknown_0138, 1);
    load->Get(&m_length, 16);
    load->Get(m_vectorA, 12);
    load->Get(m_vectorB, 12);
    return true;
}

void ZHM2BaseCamera::InitData()
{
    m_heading = REH2_REGISTER_MESSAGE("CameraHitman2Direction", 908);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapHM2BaseCameraInstance, "HM2BaseCamera", 0);
    m_collision = new ZHM2CameraCollision;
    m_unknown_008a = 0;
    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(g_pSysInterface->m_currentRender->GetCamera(0));
    ZEventBase* control = camera ? camera->FindEvent("MainCameraControl") : 0;
    if (control)
        m_control = static_cast<CMAINCAMERACONTROL*>(control);
    else
        m_control = 0;
    InitActionOffsets();
}

// SLUS unit 169. The PC prototype retains the methods and logs the
// first invalid index. Only the local flag survives in retail.
class CMeanData
{
public:
    explicit CMeanData(int capacity);
    ~CMeanData();
    void ResetData();
    float AddEntry(float value);
    float CalcMean();
private:
    float* samples;
    int capacity;
    int count;
    int index;
};

CMeanData::CMeanData(int n)
{
    samples = new float[n];
    capacity = n;
    ResetData();
}

CMeanData::~CMeanData()
{
    if (samples)
        delete[] samples;
}

void CMeanData::ResetData()
{
    index = count = 0;
    for (int i = 0; i < capacity; ++i)
        samples[i] = 0;
}

float CMeanData::AddEntry(float value)
{
    static bool bFirst = true;
    if (index >= capacity)
    {
        bFirst = false;
        index = 0;
    }
    samples[index++] = value;
    if (index >= capacity)
        index = 0;
    if (count < capacity)
        ++count;
    return CalcMean();
}

float CMeanData::CalcMean()
{
    float sum = 0;
    for (int i = 0; i < count; ++i)
        sum += samples[i];
    return sum / count;
}

ZHM2CameraCollision::ZHM2CameraCollision()
{
    memset(m_hits, 0, sizeof(m_hits));
    m_length = 0.0f;
    m_radius = 15.0f;
    m_unknown_0243 = 0.0f;
    m_nearest = 0;
    m_collided = false;
    m_timedLength = 1.0e38f;
    m_time = TIMETYPE();
}

void ZHM2CameraCollision::CalcCollisionParameters(ZGEOM*, float* start, float* end)
{
    vcpy(m_hits[0].hit.lp, start);
    vsub(m_hits[0].hit.ln, end, start);
    m_hits[0].hit.m_bBothSides = true;
    float length = vnorm(m_hits[0].hit.ln);
    vsetlen(m_hits[0].hit.ln, length + m_radius);

    float matrix[9], up[3];
    vset(up, 0.0f, 1.0f, 0.0f);
    createmat(matrix, m_hits[0].hit.ln, up);
    vset(m_hits[1].hit.ln, m_radius, m_radius, 0.0f);
    vset(m_hits[2].hit.ln, -m_radius, m_radius, 0.0f);
    vset(m_hits[3].hit.ln, -m_radius, -m_radius, 0.0f);
    vset(m_hits[4].hit.ln, m_radius, -m_radius, 0.0f);
    vmmul(m_hits[1].hit.ln, matrix);
    vmmul(m_hits[2].hit.ln, matrix);
    vmmul(m_hits[3].hit.ln, matrix);
    vmmul(m_hits[4].hit.ln, matrix);
    vadd(m_hits[1].hit.ln, end);
    vadd(m_hits[2].hit.ln, end);
    vadd(m_hits[3].hit.ln, end);
    vadd(m_hits[4].hit.ln, end);
    vsub(m_hits[1].hit.ln, start);
    vsub(m_hits[2].hit.ln, start);
    vsub(m_hits[3].hit.ln, start);
    vsub(m_hits[4].hit.ln, start);
    vcpy(m_hits[1].hit.lp, m_hits[0].hit.lp);
    vcpy(m_hits[2].hit.lp, m_hits[0].hit.lp);
    vcpy(m_hits[3].hit.lp, m_hits[0].hit.lp);
    vcpy(m_hits[4].hit.lp, m_hits[0].hit.lp);
}

bool ZHM2CameraCollision::CheckColi(ZGEOM* geom, float* start, float* end)
{
    CalcCollisionParameters(geom, start, end);
    float low[3], high[3], point[3];
    float* dir = m_hits[0].hit.ln;
    float* lp = m_hits[0].hit.lp;
    vadd(point, lp, dir);
    vcpy(low, lp);
    vcpy(high, low);
    // Both the Windows and PS2 center tests pass high to both calls.
    vmax(high, point);
    vmin(high, point);
    for (int i = 1; i <= 4; ++i)
    {
        vadd(point, m_hits[i].hit.lp, m_hits[i].hit.ln);
        vmax(high, m_hits[i].hit.lp);
        vmin(low, m_hits[i].hit.lp);
        vmax(high, point);
        vmin(low, point);
    }
    float matrix[9], size[3], center[3];
    mreset(matrix);
    vsub(size, high, low);
    vscalar(size, 0.5f);
    vadd(center, low, size);
    char buffer[100 * 1024];
    ZCollisionBox* box = g_pSysInterface->m_renderer->m_collision->LockCollisionBox(buffer, sizeof(buffer));
    box->SetBox(matrix, center, size);
    box->GetStrips(GeomCollision::Camera);
    for (i = 0; i <= 4; ++i)
    {
        float origin[3], direction[3];
        vcpy(origin, m_hits[i].hit.lp);
        vcpy(direction, m_hits[i].hit.ln);
        SExtendedImpactInfo impact;
        impact.fPercent = 1.0f;
        if (box->CalcLineCollision(&impact, origin, direction, true))
        {
            vscalar(m_hits[i].hit.cp, m_hits[i].hit.ln, impact.fPercent);
            vadd(m_hits[i].hit.cp, m_hits[i].hit.lp);
            m_hits[i].distance = vdist(m_hits[i].hit.cp, m_hits[i].hit.lp);
            m_hits[i].active = true;
        }
        else
        {
            m_hits[i].distance = 1.0e38f;
            m_hits[i].active = false;
        }
        m_hits[i].hit.t = impact.fPercent;
    }
    g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);

    m_length = 1.0e38f;
    m_collided = false;
    m_nearest = -1;
    for (i = 0; i <= 4; ++i)
    {
        if (m_length - 0.0001220703125f > m_hits[i].distance)
        {
            m_collided = true;
            m_nearest = i;
            m_length = m_hits[i].distance;
        }
    }
    UpdateColiLengthTimed();
    return m_collided;
}

void ZHM2CameraCollision::UpdateColiLengthTimed()
{
    if (m_length + 0.0001220703125f <= m_timedLength)
    {
        m_timedLength = m_length;
        m_time = g_pSysInterface->m_frameTime;
    }
    else if (m_length + 0.0001220703125f > m_timedLength &&
             (m_time + TIMETYPE(5)).secs < g_pSysInterface->m_frameTime.secs)
    {
        m_timedLength = m_length;
        m_time = g_pSysInterface->m_frameTime;
    }
}
