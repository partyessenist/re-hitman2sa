#define REH2_SOURCE_FILE "Z:\\code\\engine\\camera\\newdialogcamera.cpp"

#include "engine/camera/cameracontrol.h"
#include "engine/geomsextend/ziklnkobj.h"
#include "engine/system/actions.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/drawing/zcollisionbox.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/camera/camerasetup_inline.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/eventsbase/cuicommand_inline.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/zmath_inline.h"

#pragma pack(push, 1)
class CNewDialogCamera : public CBaseEvent<ZCAMERA>
{
public:
    void ReadInput(DBREAD&);
    virtual void Init(ZCAMERA*, DBREAD&);
    virtual void End();
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    void CalcCameraPoses();
    float CalcCamPos(float*, float*, float*, float*, bool);
    float ChkFatLine(float*, float*, float*, float);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    bool m_active;
    unsigned short m_cameraUpdate;
    unsigned short m_cameraPosition;
    unsigned short m_requestQuality;
    unsigned short m_sendQuality;
    unsigned short m_setup;
    unsigned short m_stop;
    unsigned short m_switch;
    unsigned short m_activate;
    unsigned short m_deactivate;
    unsigned short m_add;
    unsigned short m_remove;
    unsigned int m_first;
    unsigned int m_second;
    bool m_ready;
    ZIKLNKOBJ* m_actor1;
    ZIKLNKOBJ* m_actor2;
    unsigned int m_original;
    float m_pos1[3];
    float m_mat1[9];
    float m_pos2[3];
    float m_mat2[9];
    float m_phase1;
    float m_phase2;
    float m_phase3;
    float m_phase4;
    CMAINCAMERACONTROL* m_control;
    unsigned int m_mainCamera;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_NewDialogCamera_ClassInfo(
    "ZCAMERA_NewDialogCamera", sizeof(CNewDialogCamera), 0, "NewDialogCamera", "ZCAMERA",
    1001, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CNewDialogCamera>::AllocOne);

void CNewDialogCamera::ReadInput(DBREAD& input)
{
    m_cameraUpdate = input;
    m_cameraPosition = input;
    m_requestQuality = input;
    m_sendQuality = input;
    m_active = false;
    m_ready = false;
    m_setup = REH2_REGISTER_MESSAGE("DialogCamera_Setup", 43);
    m_stop = REH2_REGISTER_MESSAGE("DialogCamera_Stop", 44);
    m_switch = REH2_REGISTER_MESSAGE("DialogCamera_Switch", 45);
    m_activate = REH2_REGISTER_MESSAGE("MainCameraControl_ActivateCamera", 46);
    m_deactivate = REH2_REGISTER_MESSAGE("MainCameraControl_DeactivateCamera", 47);
    m_add = REH2_REGISTER_MESSAGE("Camera_Add", 49);
    m_remove = REH2_REGISTER_MESSAGE("Camera_Remove", 50);
    SetSceneGeomRef("DialogCamera", m_geom);
    m_mainCamera = ReadSceneCom("MainCamera");
}

void CNewDialogCamera::Init(ZCAMERA* camera, DBREAD& input)
{
    ReadInput(input);
    float viewport[4] = { 0.0f, 0.125f, 1.0f, 0.75f };
    m_geom->SetViewport(viewport);
    m_geom->SetViewAspect(0.75f);
    m_geom->m_clearMode = ZCAMERA::ClearLetterbox;
    m_phase1 = 0.0f;
    m_phase2 = 0.0f;
    m_phase3 = 0.0f;
    m_phase4 = 0.0f;
    SetSceneCameraDefaults(camera);
}

void CNewDialogCamera::End()
{
}

int CNewDialogCamera::Command(unsigned short message, void* data)
{
    if (message == m_requestQuality)
    {
        *static_cast<float*>(data) = 0.0f;
        if (m_ready)
            *static_cast<float*>(data) = 6000.0f;
    }
    else if (message == m_setup)
    {
        unsigned int* actors = static_cast<unsigned int*>(data);
        m_first = actors[0];
        m_second = actors[1];
        ZGEOM* first = g_pSysInterface->m_engine->GeomRefToPtr(m_first);
        ZGEOM* second = g_pSysInterface->m_engine->GeomRefToPtr(m_second);
        m_original = m_first;
        if (first && second && first->IsDerivedFrom(ZIKLNKOBJ::TypeID) && second->IsDerivedFrom(ZIKLNKOBJ::TypeID))
        {
            m_ready = true;
            REF list = ReadSceneCom("rActiveCameraList");
            m_geom->SendCommand(list, m_add, (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
        }
        CalcCameraPoses();
        FrameUpdate();
    }
    else if (message == m_switch)
    {
        unsigned int first = m_first;
        m_first = m_second;
        m_second = first;
    }
    else if (message == m_stop)
    {
        m_ready = false;
        REF list = ReadSceneCom("rActiveCameraList");
        m_geom->SendCommand(list, m_remove, (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
    }
    else if (message == m_activate)
    {
        m_control = static_cast<CMAINCAMERACONTROL*>(data);
        m_active = true;
        SendCUICommand(m_geom, "DisableCUI", REH2_SOURCE_FILE, 132);
        g_pSysInterface->m_actions->DeActivateMap("T1Control");
        FrameUpdate();
    }
    else if (message == m_deactivate)
    {
        m_active = false;
        SendCUICommand(m_geom, "EnableCUI", REH2_SOURCE_FILE, 144);
        g_pSysInterface->m_actions->ActivateMap("T1Control");
    }
    return 0;
}

void CNewDialogCamera::FrameUpdate()
{
    if (!m_active)
        return;
    M33 matrix;
    V3 position, offset;
    if (m_first == m_original)
    {
        vcpy(position, m_pos1);
        mcpy(matrix, m_mat1);
    }
    else
    {
        vcpy(position, m_pos2);
        mcpy(matrix, m_mat2);
    }
    vset(offset, (fast_sin(m_phase1) + fast_sin(m_phase2)) * 2.0f,
        (fast_sin(m_phase3) + fast_sin(m_phase4)) * 2.0f, 0.0f);
    m_phase1 += 0.01f;
    m_phase2 += 0.02f;
    m_phase3 += 0.005f;
    m_phase4 += 0.015f;
    vmmul(offset, matrix);
    vadd(position, offset);
    m_geom->SetRootTM(matrix, position);
}

void CNewDialogCamera::CalcCameraPoses()
{
    m_actor1 = static_cast<ZIKLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_first));
    m_actor2 = static_cast<ZIKLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_second));
    if (!m_actor1 || !m_actor2 || !m_actor1->IsDerivedFrom(ZIKLNKOBJ::TypeID) || !m_actor2->IsDerivedFrom(ZIKLNKOBJ::TypeID))
        return;

    V3 first, second;
    M33 mat1, mat2;
    V3 lift1, lift2;
    m_actor1->GetIKBoneMatPos(m_actor1->NeckBoneIndex(), mat1, first);
    // Both actors use the first actor's neck index on Windows and PS2.
    m_actor2->GetIKBoneMatPos(m_actor1->NeckBoneIndex(), mat2, second);
    vset(lift1, 0.0f, 10.0f, 0.0f);
    vset(lift2, 0.0f, 10.0f, 0.0f);
    vadd(first, lift1);
    vadd(second, lift2);
    m_actor1->GetRootPoint(first);
    m_actor2->GetRootPoint(second);

    V3 camera, diff;
    M33 matrix;
    vset(camera, 0.0f, 0.0f, 0.0f);
    g_pSysInterface->m_engine->GeomRefToPtr(m_mainCamera)->GetRootPoint(camera);
    vsub(diff, second, first);
    createmat(matrix, diff, 0);
    vsub(diff, camera, first);
    float penalty1 = 0.0f, penalty2 = 0.0f;
    if (vdot(matrix + 6, diff) < 0.0f)
        penalty1 = -0.5f;
    else
        penalty2 = -0.5f;

    V3 posL[2];
    M33 matL[2];
    V3 posR[2];
    M33 matR[2];
    float a = CalcCamPos(posL[0], matL[0], first, second, true);
    float b = CalcCamPos(posL[1], matL[1], second, first, false);
    float left = a;
    if (b < left)
        left = b;
    float c = CalcCamPos(posR[0], matR[0], first, second, false);
    float d = CalcCamPos(posR[1], matR[1], second, first, true);
    float right = c;
    if (d < right)
        right = d;
    if (left < 0.0f && right < 0.0f)
    {
        V3 direction;
        vsub(direction, first, second);
        vcpy(m_pos1, second);
        createmat(m_mat1, direction, 0);
        vscalar(direction, m_mat1, 20.0f);
        vadd(m_pos1, direction);
        vsub(direction, second, first);
        vcpy(m_pos2, first);
        createmat(m_mat2, direction, 0);
        vscalar(direction, m_mat2, 20.0f);
        vadd(m_pos2, direction);
    }
    else if (right + penalty2 < left + penalty1)
    {
        vcpy(m_pos1, posL[0]);
        vcpy(m_pos2, posL[1]);
        mcpy(m_mat1, matL[0]);
        mcpy(m_mat2, matL[1]);
    }
    else
    {
        vcpy(m_pos1, posR[0]);
        vcpy(m_pos2, posR[1]);
        mcpy(m_mat1, matR[0]);
        mcpy(m_mat2, matR[1]);
    }
}

float CNewDialogCamera::CalcCamPos(float* position, float* matrix, float* first, float* second, bool left)
{
    V3 a, b, v, origin;
    M33 basis;
    vcpy(a, first);
    vcpy(b, second);
    vsub(v, b, a);
    createmat(basis, v, 0);
    vcpy(v, basis + 6);
    if (left)
        vscalar(v, 50.0f);
    else
        vscalar(v, -50.0f);
    vadd(origin, a, v);
    vcpy(v, basis);
    vscalar(v, -40.0f);
    vadd(origin, v);

    V3 from, target, direction, step;
    int i;
    {
        V3 relative;
        vset(v, 0.0f, m_geom->m_fieldOfView * 0.25f, 0.0f);
        if (left)
            v[1] = -v[1];
        vsub(relative, b, origin);
        vrot(b, relative, v);
        vadd(b, origin);
        vcpy(from, origin);
        vcpy(target, b);
        vsub(direction, target, from);
        createmat(matrix, direction, 0);
        vcpy(position, from);

        vcpy(step, matrix);
        vscalar(step, 10.0f);
        for (i = 0; i != 5; ++i)
        {
            V3 hit;
            float firstTime = ChkFatLine(hit, position, first, 10.0f);
            float secondTime = ChkFatLine(hit, position, second, 10.0f);
            if (firstTime == 1.0f && secondTime == 1.0f)
                break;
            vadd(position, step);
        }
    }
    return (50.0f - i * 10) * 0.02f;
}

float CNewDialogCamera::ChkFatLine(float* point, float* start, float* end, float radius)
{
    V3 direction, size;
    M33 matrix;
    V3 center, sample, side, up;
    vsub(direction, end, start);
    float length = vlen(direction) + radius;
    vsetlen(direction, length);
    vset(size, radius, radius, length * 0.5f);
    createmat(matrix, direction, 0);
    vscalar(center, direction, 0.5f);
    vadd(center, start);
    vcpy(sample, start);
    vscalar(side, matrix + 6, radius);
    vscalar(up, matrix + 3, radius);

    char buffer[50 * 1024];
    ZCollisionBox* box = g_pSysInterface->m_renderer->m_collision->LockCollisionBox(buffer, sizeof(buffer));
    box->SetBox(matrix, center, size);
    box->GetStrips(GeomCollision::Background);
    SExtendedImpactInfo hit;
    hit.fPercent = 1.0f;
    box->CalcLineCollision(&hit, sample, direction, true);
    float centerTime = hit.fPercent;
    vadd(sample, side);
    box->CalcLineCollision(&hit, sample, direction, true);
    vsub(sample, side);
    vsub(sample, side);
    box->CalcLineCollision(&hit, sample, direction, true);
    vadd(sample, side);
    vadd(sample, up);
    box->CalcLineCollision(&hit, sample, direction, true);
    vsub(sample, up);
    vsub(sample, up);
    box->CalcLineCollision(&hit, sample, direction, true);
    g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);
    vadd(sample, up);
    float fraction = hit.fPercent;
    float time = fraction;
    if (centerTime == time)
        fraction -= radius / length;
    vscalar(direction, fraction);
    vadd(point, start, direction);
    return time;
}

bool CNewDialogCamera::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    save->Add(&m_active, sizeof(m_active));
    save->Add(&m_first, sizeof(m_first));
    save->Add(&m_second, sizeof(m_second));
    save->Add(&m_ready, sizeof(m_ready));
    save->Add(&m_actor1, sizeof(m_actor1));
    save->Add(&m_actor2, sizeof(m_actor2));
    save->Add(&m_original, sizeof(m_original));
    save->Add(&m_control, sizeof(m_control));
    save->Add(&m_mainCamera, sizeof(m_mainCamera));
    return true;
}

bool CNewDialogCamera::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ReadInput(*GetInput());
    load->Get(&m_active, sizeof(m_active));
    load->Get(&m_first, sizeof(m_first));
    load->Get(&m_second, sizeof(m_second));
    load->Get(&m_ready, sizeof(m_ready));
    load->Get(&m_actor1, sizeof(m_actor1));
    load->Get(&m_actor2, sizeof(m_actor2));
    load->Get(&m_original, sizeof(m_original));
    load->Get(&m_control, sizeof(m_control));
    load->Get(&m_mainCamera, sizeof(m_mainCamera));
    SetSceneGeomRef("DialogCamera", m_geom);
    m_phase1 = 0.0f;
    m_phase2 = 0.0f;
    m_phase3 = 0.0f;
    m_phase4 = 0.0f;
    return true;
}
