#define REH2_SOURCE_FILE "Z:\\code\\engine\\camera\\mouseconcam.cpp"

#include "engine/system/module_debug.h"
#include "engine/camera/cameracontrol.h"
#include "engine/eventsbase/sigtemode.h"
#include "engine/geomsextend/zctrliklnkobj.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/rootcollision.h"
#include "engine/camera/camerasetup_inline.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/actions.h"
#include "engine/system/cconfiguration.h"
#include "engine/zstdlib/fastboxcoli.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/geomsextend/zlnkobj_inline.h"

// Earlier Windows registration. Helper and field names are provisional.
#pragma pack(push, 1)
class CMouseConCam : public CBaseEvent<ZCAMERA>
{
public:
    virtual void Init(ZCAMERA*, DBREAD&);
    // The Windows End slot folds to the same return as the dialog camera.
    virtual void End();
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual float GetQuality();
    virtual void UpdateCamera();
    virtual void GetTarget(float*, ZGEOM*);

    unsigned short m_requestQuality;
    unsigned short m_sendQuality;
    unsigned short m_positionMessage;
    unsigned short m_updateMessage;
    unsigned short m_activate;
    unsigned short m_deactivate;
    unsigned short m_getFollow;
    bool m_active;
    CMAINCAMERACONTROL* m_control;
    V3 m_direction;
    V3 m_target;
    V3 m_mouse;
    float m_distance;
    float m_radius;
    float m_height;
    float m_leanOffset;
    unsigned int m_mainCamera;
    float m_horizontalPhase1;
    float m_horizontalPhase2;
    float m_verticalPhase1;
    float m_verticalPhase2;
    float m_leanTime;
    unsigned int m_follow;
    unsigned int m_crossHair;
    unsigned short m_getCrossHairPos;
    V3 m_crossHairPos;
    bool m_leaning;
    bool m_reduceRadius;  // Also scales the lean amount. No known writer.
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_MouseConCam_ClassInfo(
    "ZCAMERA_MouseConCam", sizeof(CMouseConCam), 0, "MouseConCam", "ZCAMERA",
    1001, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMouseConCam>::AllocOne);

void CMouseConCam::Init(ZCAMERA* camera, DBREAD& input)
{
    m_requestQuality = input;
    m_sendQuality = input;
    m_positionMessage = input;
    m_updateMessage = input;
    m_control = 0;
    m_horizontalPhase1 = 0;
    m_horizontalPhase2 = 0;
    m_verticalPhase1 = 0;
    m_verticalPhase2 = 0;
    m_mainCamera = ReadSceneCom("MainCamera");
    m_crossHair = ReadSceneCom("CrossHair");
    m_getCrossHairPos = REH2_REGISTER_MESSAGE("GETCROSSHAIRPOS2D", 98);
    vset(m_crossHairPos, 0.0f, 0.0f, 0.0f);
    m_activate = REH2_REGISTER_MESSAGE("MainCameraControl_ActivateCamera", 101);
    m_deactivate = REH2_REGISTER_MESSAGE("MainCameraControl_DeactivateCamera", 102);
    m_getFollow = REH2_REGISTER_MESSAGE("MainCameraControl_GetFollowGeom", 103);
    m_active = false;
    m_radius = 150.0f;
    m_height = 0.0f;
    m_leanOffset = 0.0f;

    SetSceneCameraDefaults(camera);
    m_leanTime = 0.0f;
}

void CMouseConCam::End()
{
}

void CMouseConCam::FrameUpdate()
{
    if (m_active)
    {
        m_follow = m_control->m_follow;
        UpdateCamera();
    }
}

int CMouseConCam::Command(unsigned short message, void* data)
{
    if (message == m_requestQuality)
        *static_cast<float*>(data) = GetQuality();
    else if (message == m_activate)
    {
        m_control = static_cast<CMAINCAMERACONTROL*>(data);
        m_control->SetCrossHairMode(SigteMode::Center, 0);
        g_pSysInterface->m_engine->GeomRefToPtr(m_crossHair)->SendCommand(m_getCrossHairPos, m_crossHairPos, 0);
        m_radius = 150.0f;
        m_follow = m_control->m_follow;
        ZGEOM* follow = g_pSysInterface->m_engine->GeomRefToPtr(m_control->m_follow);
        if (!follow)
            ModuleDebugBreak();
        GetTarget(m_target, follow);
        vcpy(m_mouse, g_pSysInterface->m_mousePosition);

        float matrix[9], position[3], cameraMatrix[9];
        follow->GetRootTM(matrix, position);
        vcpy(position, matrix);
        vsetlen(position, m_radius);
        vadd(position, m_target);
        createmat(cameraMatrix, position, 0);
        m_leanTime = 0.0f;
        m_leanOffset = 0.0f;
        m_leaning = false;
        m_geom->SetRootTM(cameraMatrix, position);
        vsub(m_direction, m_target, position);
        m_distance = vlen(m_direction);
        if (m_distance < 1.0f)
            m_distance = 1.0f;
        m_active = true;
        FrameUpdate();
    }
    else if (message == m_deactivate)
        m_active = false;
    return 0;
}

float CMouseConCam::GetQuality()
{
    unsigned int ref;
    g_pSysInterface->m_engine->GeomRefToPtr(m_mainCamera)->SendCommand(m_getFollow, &ref, 0);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom && geom->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID) && !static_cast<ZCTRLIKLNKOBJ*>(geom)->GetController())
        return 1000.0f;
    return 0.0f;
}

void CMouseConCam::GetTarget(float* target, ZGEOM* geom)
{
    float matrix[9];
    if (geom->IsDerivedFrom(ZLNKOBJ::TypeID))
    {
        FocusInRoot(target, matrix, geom);
        target[1] += 20.0f;
    }
    else
        geom->GetRootTM(matrix, target);

    COLI hit;
    vcpy(hit.lp, target);
    vset(hit.ln, 0.0f, m_height + 40.0f, 0.0f);
    target[1] += m_height + 40.0f;
    if (CheckRootLine(hit))
        vcpy(target, hit.cp);
    target[1] -= 10.0f;
}

// Preserve the separate hit-time read even though ChkLineColi
// passes local outputs to the triangle test.
static inline void CheckCameraRay(ZFastBoxColi1& box, float* start, float* ray, float& time)
{
    if (box.ChkLineColi(start, ray, true) && box.m_fHitTime < time)
        time = box.m_fHitTime;
}

void CMouseConCam::UpdateCamera()
{
    bool leaning = false;
    float amount = 100.0f;
    if (m_reduceRadius)
        amount *= 0.6f;
    if (g_pSysInterface->m_actions->CheckAction("LeanOutLeft", 0))
    {
        if (0.2f < m_leanTime)
        {
            float step = (-amount - m_leanOffset) * 0.1f;
            if (step < -5.0f)
                step = -5.0f;
            m_leanOffset += step;
        }
        leaning = true;
    }
    if (g_pSysInterface->m_actions->CheckAction("LeanOutRight", 0))
    {
        if (0.2f < m_leanTime)
        {
            float step = (amount - m_leanOffset) * 0.1f;
            if (5.0f < step)
                step = 5.0f;
            m_leanOffset += step;
        }
        leaning = true;
    }
    if (leaning)
    {
        if (!m_leaning)
            m_control->SetCrossHairMode(SigteMode::Mouse, 0);
        if (m_leanTime < 0.0f)
            m_leanTime = 0.0f;
        m_leanTime += g_pSysInterface->m_frameDelta;
        m_leaning = true;
    }
    else
    {
        if (m_leaning)
            m_control->SetCrossHairMode(SigteMode::Center, 0);
        if (0.0f < m_leanTime)
            m_leanTime = 0.0f;
        m_leanTime -= g_pSysInterface->m_frameDelta;
        if (m_leanTime < -100.0f)
            m_leanTime = -100.0f;
        m_leaning = false;
        if (m_leanOffset != 0.0f && m_leanTime < -0.3f)
        {
            m_leanOffset *= 0.9f;
            if (m_leanOffset < 0.0f)
            {
                if (-0.1f < m_leanOffset)
                    m_leanOffset = 0.0f;
            }
            else if (0.0f < m_leanOffset && m_leanOffset < 0.1f)
                m_leanOffset = 0.0f;
        }
    }

    m_radius = 150.0f;
    if (m_reduceRadius)
        m_radius = 100.0f;
    if (!m_control->m_follow)
        return;
    ZGEOM* follow = g_pSysInterface->m_engine->GeomRefToPtr(m_control->m_follow);
    float savedDirection[3], targetPos[3];
    GetTarget(targetPos, follow);
    if (m_distance < m_radius)
    {
        float step = m_distance * 0.2f + 2.0f;
        m_distance += step;
        if (m_radius < m_distance)
            m_distance = m_radius;
    }
    else
    {
        m_distance *= 1.0f / 1.1f;
        if (m_distance < m_radius)
            m_distance = m_radius;
    }
    vsetlen(m_direction, m_distance);
    float speed = g_pSysInterface->GetConfiguration()->GetMouseSpeed() * 0.0025f;
    MouseConVect1(m_direction, m_mouse, g_pSysInterface->m_mousePosition, speed, speed);
    vcpy(m_mouse, g_pSysInterface->m_mousePosition);

    float parentMatrix[9], position[3], direction[3];
    follow->Parent()->GetRootTM(parentMatrix, position);
    vneg(direction, parentMatrix);
    float length = fast_sqr(m_direction[0] * m_direction[0] + m_direction[2] * m_direction[2]);
    float denominator = fast_sqr(direction[0] * direction[0] + direction[2] * direction[2]);
    float scale = length / denominator;
    direction[0] *= scale;
    direction[1] = m_direction[1];
    direction[2] *= scale;
    vsetlen(direction, m_distance);
    float low = m_radius * 0.5f;
    if (-low > direction[1])
    {
        float factor = -low / direction[1];
        vscalar(direction, factor);
    }
    low = m_radius * 0.4f;
    if (low < direction[1])
    {
        float factor = low / direction[1];
        vscalar(direction, factor);
    }

    float camera[3], ray[3];
    vsub(camera, targetPos, direction);
    vcpy(savedDirection, direction);
    vsub(ray, camera, targetPos);
    // Spelling out the length keeps the Windows Z, Y, X accumulation order.
    float extent = (float)sqrt(ray[0] * ray[0] + ray[1] * ray[1] + ray[2] * ray[2]) + 10.0f;
    vsetlen(ray, extent);
    float size[3], matrix[9], center[3], start[3], side[3], up[3];
    vset(size, 10.0f, 10.0f, extent * 0.5f);
    createmat(matrix, ray, 0);
    vscalar(center, ray, 0.5f);
    vadd(center, targetPos);
    vcpy(start, targetPos);
    vscalar(side, matrix + 6, 10.0f);
    vscalar(up, matrix + 3, 10.0f);
    // Clip the center line and the four edge midpoints against one shared box.
    float time = 1.0f;
    ZFastBoxColi1 box(g_pSysInterface->m_engine->m_pRoot, 0.0f, GeomCollision::Background, true);
    box.SetBox(center, matrix, size, true);
    CheckCameraRay(box, start, ray, time);
    vadd(start, side);
    CheckCameraRay(box, start, ray, time);
    vsub(start, side);
    vsub(start, side);
    CheckCameraRay(box, start, ray, time);
    vadd(start, side);
    vadd(start, up);
    CheckCameraRay(box, start, ray, time);
    vsub(start, up);
    vsub(start, up);
    CheckCameraRay(box, start, ray, time);
    vadd(start, up);

    float distance = time * extent;
    if (10.0f < distance)
    {
        distance -= 10.0f;
        vsetlen(ray, distance);
        vadd(camera, targetPos, ray);
    }
    else
        vcpy(camera, targetPos);
    vsub(direction, targetPos, camera);
    m_distance = vlen(direction);
    if (m_distance < 1.0f)
        m_distance = 1.0f;
    if (m_leanOffset != 0.0f)
    {
        float margin = 5.0f;
        if (m_leanOffset < 0.0f)
            margin = -5.0f;
        float leanMatrix[9], offset[3];
        createmat(leanMatrix, direction, 0);
        vscalar(offset, leanMatrix + 6, m_leanOffset + margin);
        COLI hit;
        vcpy(hit.lp, camera);
        vcpy(hit.ln, offset);
        if (CheckRootLine(hit))
        {
            vcpy(camera, hit.cp);
            vsetlen(offset, 5.0f);
            vsub(camera, offset);
        }
        else
        {
            vadd(camera, offset);
            vsetlen(offset, margin);
            vsub(camera, offset);
        }
    }

    float base[3], cameraMatrix[9];
    vsub(direction, targetPos, camera);
    vsub(base, targetPos, direction);
    createmat(cameraMatrix, savedDirection, 0);
    // A reference to the first phase keeps VC6's sine call order.
    const float& horizontalPhase = m_horizontalPhase1;
    vset(position, (fast_sin(horizontalPhase) + fast_sin(m_horizontalPhase2)),
        (fast_sin(m_verticalPhase1) + fast_sin(m_verticalPhase2)), 0.0f);
    m_horizontalPhase1 += 0.01f;
    m_horizontalPhase2 += 0.02f;
    m_verticalPhase1 += 0.005f;
    m_verticalPhase2 += 0.015f;
    vmmul(position, cameraMatrix);
    vadd(position, base);
    float crossHair[3], lookDirection[3];
    g_pSysInterface->m_engine->GeomRefToPtr(m_crossHair)->SendCommand(m_getCrossHairPos, crossHair, 0);
    m_crossHairPos[0] += (crossHair[0] - m_crossHairPos[0]);
    m_crossHairPos[1] += (crossHair[1] - m_crossHairPos[1]);
    lookDirection[0] = RenderTan(30.0f * (3.14159265f / 180.0f)) * m_crossHairPos[0];
    lookDirection[1] = -RenderTan(30.0f * (3.14159265f / 180.0f)) * m_crossHairPos[1];
    lookDirection[2] = 1.0f;
    vmmul(lookDirection, cameraMatrix);
    createmat(cameraMatrix, lookDirection, 0);

    float horizontal[3], vertical[3];
    horizontal[0] = savedDirection[0];
    horizontal[1] = 0.0f;
    horizontal[2] = savedDirection[2];
    vnorm(horizontal);
    vset(vertical, 0.0f, 1.0f, 0.0f);
    // The x87 sum combines X and Z before adding the vertical term.
    float forward = (savedDirection[0] * horizontal[0] + savedDirection[2] * horizontal[2])
        + savedDirection[1] * horizontal[1];
    float pitch = vdot(savedDirection, vertical);
    float angle = GetAngle(forward, pitch)
        * (180.0f / 3.14159265f) + 90.0f;
    if (angle >= 360.0f)
        angle -= 360.0f;
    bool adjust = true;
    if (angle < 60.0f)
        vscalar(horizontal, (60.0f - angle) * 0.8f);
    else if (120.0f < angle)
        vscalar(horizontal, (60.0f - (180.0f - angle)) * -0.8f);
    else
        adjust = false;
    if (adjust)
    {
        float offset[3];
        vcpy(offset, horizontal);
        vsetlen(offset, vlen(horizontal) + 5.0f);
        COLI hit;
        vcpy(hit.lp, position);
        vcpy(hit.ln, offset);
        if (CheckRootLine(hit))
        {
            float delta[3];
            vsub(delta, position, hit.cp);
            float length = vlen(delta);
            if (5.0f < length)
            {
                length -= 5.0f;
                vsetlen(horizontal, length);
                vadd(position, horizontal);
            }
        }
        else
            vadd(position, horizontal);
    }
    m_geom->SetRootTM(cameraMatrix, position);
}
