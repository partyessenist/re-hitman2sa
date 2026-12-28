#define REH2_SOURCE_FILE "Z:\\code\\engine\\camera\\cameracontrol.cpp"

#include "engine/camera/cameracontrol.h"
#include "engine/eventsbase/sigtemode.h"
#include "engine/system/actionmapdefinition.h"
#include "engine/system/cconfiguration.h"
#include "engine/camera/camerasetup_inline.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/camera/keycontrolgeom_inline.h"
#include <windows.h>
#include <string.h>

SInputActionDefinition ZActionMapActionsMainCameraControl[] =
{
    { "ToggleFreeCam", ActionActivation::Tap, "K_K", "0", 0, 0, ActionOption::DebugKey },
    { "ToggleGates", ActionActivation::Tap, "K_Y", "0", 0, 0, ActionOption::DebugKey },
    { 0 }
};
REH2_ACTION_MAP(MainCameraControl, true)

void __fastcall KeyControlGeom(ZGEOM* geom)
{
    float position[3], matrix[9];
    geom->m_pBaseGeom->GetPos(position);
    geom->m_pBaseGeom->GetMat(matrix);
    static float rspeed = 3.0f;
    static float mspeed = 1.5f;
    if (rspeed < 0.01f)
        rspeed = 0.01f;
    if (mspeed < 0.01f)
        mspeed = 0.01f;
    float scale = g_pSysInterface->m_displayDelta;
    scale *= 30.0f;
    float delta[3], angles[3];
    vset(delta, 0.0f, 0.0f, 0.0f);
    vset(angles, 0.0f, 0.0f, 0.0f);
    float move = mspeed * 5.0f;
    move *= scale;
    float turn = rspeed * 3.14159265f;
    turn *= 0.005f;
    turn *= scale;
    if (!g_pSysInterface->CheckKeyAlways(VK_MENU) && !g_pSysInterface->CheckKeyAlways(VK_CONTROL) &&
        !g_pSysInterface->CheckKeyAlways(VK_SHIFT))
    {
        if (g_pSysInterface->CheckKeyAlways(VK_UP))
            delta[2] += move;
        if (g_pSysInterface->CheckKeyAlways(VK_DOWN))
            delta[2] -= move;
        if (g_pSysInterface->CheckKeyAlways(VK_LEFT))
            angles[1] += turn;
        if (g_pSysInterface->CheckKeyAlways(VK_RIGHT))
            angles[1] -= turn;
    }
    if (g_pSysInterface->CheckKeyAlways(VK_CONTROL) && !g_pSysInterface->CheckKeyAlways(VK_SHIFT))
    {
        if (g_pSysInterface->CheckKeyAlways(VK_UP))
            delta[1] -= move;
        if (g_pSysInterface->CheckKeyAlways(VK_DOWN))
            delta[1] += move;
        if (g_pSysInterface->CheckKeyAlways(VK_LEFT))
            delta[0] -= move;
        if (g_pSysInterface->CheckKeyAlways(VK_RIGHT))
            delta[0] += move;
    }
    if (!g_pSysInterface->CheckKeyAlways(VK_CONTROL) && g_pSysInterface->CheckKeyAlways(VK_SHIFT))
    {
        if (g_pSysInterface->CheckKeyAlways(VK_UP))
            angles[0] += turn;
        if (g_pSysInterface->CheckKeyAlways(VK_DOWN))
            angles[0] -= turn;
        if (g_pSysInterface->CheckKeyAlways(VK_LEFT))
            angles[2] += turn;
        if (g_pSysInterface->CheckKeyAlways(VK_RIGHT))
            angles[2] -= turn;
    }
    ApplyKeyControlMotion(geom, position, matrix, delta, angles, false);
}

#pragma pack(push, 1)
class CCHECKOBJINOBJ : public CBaseEvent<ZGEOM>
{
public:
    bool Check();
    void Update();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void End();
    virtual void FrameUpdate();

    bool m_inside;
    unsigned int m_ownerRef;
    unsigned short m_enter;
    unsigned short m_leave;
    unsigned int m_volume;
    unsigned int m_receiver;
    unsigned int m_object;
};
#pragma pack(pop)

bool CCHECKOBJINOBJ::Check()
{
    ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(m_object);
    if (!object)
        return false;
    ZGEOM* volume = g_pSysInterface->m_engine->GeomRefToPtr(m_volume);
    if (!volume)
        return false;
    float point[3];
    OriginInRoot(point, object);
    point[1] += 100.0f;
    volume->GetLocalPoint(point);
    return volume->CheckPointInside(point, -10.0f) != 0;
}

void CCHECKOBJINOBJ::Update()
{
    bool inside = Check();
    if (inside != m_inside)
    {
        ZGEOM* receiver = g_pSysInterface->m_engine->GeomRefToPtr(m_receiver);
        if (receiver)
        {
            m_inside = inside;
            if (inside)
                receiver->SendCommand(m_enter, (void*)m_ownerRef, 0);
            else
                receiver->SendCommand(m_leave, (void*)m_ownerRef, 0);
        }
    }
}

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ChkObjInObj_ClassInfo(
    "ZGEOM_ChkObjInObj", sizeof(CCHECKOBJINOBJ), 0, "ChkObjInObj", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCHECKOBJINOBJ>::AllocOne);

void CCHECKOBJINOBJ::Init(ZGEOM*, DBREAD& input)
{
    m_inside = false;
    m_ownerRef = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
    m_volume = static_cast<unsigned int>(input);
    m_object = static_cast<unsigned int>(input);
    m_receiver = static_cast<unsigned int>(input);
    m_enter = static_cast<unsigned short>(input);
    m_leave = static_cast<unsigned short>(input);
}

void CCHECKOBJINOBJ::End()
{
}

void CCHECKOBJINOBJ::FrameUpdate()
{
    Update();
}

void CSORTCAMERALINK::RemoveLink()
{
    if (m_owner->m_current == this)
        m_owner->m_current = m_next;
    if (m_prev)
        m_prev->m_next = m_next;
    else
        m_owner->m_first = m_next;
    if (m_next)
        m_next->m_prev = m_prev;
    else
        m_owner->m_last = m_prev;
}

void CSORTCAMERALINK::AddLinkAfter(CSORTCAMERALINK* link)
{
    m_prev = link;
    if (link)
    {
        m_next = link->m_next;
        link->m_next = this;
    }
    else
    {
        m_next = m_owner->m_first;
        m_owner->m_first = this;
    }
    if (m_next)
        m_next->m_prev = this;
    else
        m_owner->m_last = this;
}

void CSORTCAMERALINK::Sort()
{
    CSORTCAMERALINK* link = 0;
    if (m_prev && m_prev->m_priority < m_priority)
        link = m_prev;
    if (m_next && m_priority < m_next->m_priority)
        link = m_owner->m_last;
    if (link)
    {
        while (link && (link == this || !(m_priority <= link->m_priority)))
            link = link->m_prev;
        if (link != m_prev)
        {
            RemoveLink();
            AddLinkAfter(link);
        }
    }
}

void CSORTCAMERALINK::SetQuality(float value)
{
    if (m_priority != value)
    {
        m_priority = value;
        Sort();
    }
}

CSORTCAMERALINK::CSORTCAMERALINK(ZSortCameraList* list, unsigned int ref)
{
    m_fixed = false;
    m_owner = list;
    m_ref = ref;
    m_priority = 0.0f;
    m_prev = list->m_last;
    m_next = 0;
    if (m_prev)
        m_prev->m_next = this;
    else
        list->m_first = this;
    list->m_last = this;
}

CSORTCAMERALINK::CSORTCAMERALINK(ZSortCameraList* list, unsigned int ref, float priority)
{
    m_fixed = true;
    m_owner = list;
    m_ref = ref;
    m_prev = list->m_last;
    m_next = 0;
    if (m_prev)
        m_prev->m_next = this;
    else
        list->m_first = this;
    list->m_last = this;
    // This overload reaches SetQuality without the zero store in the other constructor.
    SetQuality(priority);
}

CSORTCAMERALINK::~CSORTCAMERALINK()
{
    RemoveLink();
}

__declspec(dllexport) ZROUTCLASSINFO ZLIST_SortCameraControls_ClassInfo(
    "ZLIST_SortCameraControls", sizeof(ZSortCameraList), 0, "SortCameraControls", "ZLIST",
    10000, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSortCameraList>::AllocOne);

void ZSortCameraList::ReadInput(ZLIST*, DBREAD& input)
{
    m_add = input;
    m_remove = input;
    (unsigned short)input; // Camera_SendQuality is read and discarded.
    m_requestQuality = input;
    m_requestList = input;
    m_sendList = input;
    m_cameraPosition = input;
    g_pSysInterface->m_engine->GetSceneCom()->SetVal("rActiveCameraList",
        (int)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
    m_addWithPrio = REH2_REGISTER_MESSAGE("Camera_AddWithPrio", 470);
    m_first = 0;
    m_last = 0;
    m_current = 0;
}

void ZSortCameraList::Init(ZLIST* list, DBREAD& input)
{
    ReadInput(list, input);
    REFTAB* refs = m_geom->m_refs;
    if (refs)
    {
        RefRun run;
        refs->RunInitNxtRef(&run);
        for (unsigned int ref = m_geom->m_refs->RunNxtRef(&run); run._RunPtr;
             ref = m_geom->m_refs->RunNxtRef(&run))
            new CSORTCAMERALINK(this, ref);
    }
}

// Windows folds these two callbacks immediately before End. SLUS
// places the separate FrameUpdate definition after Load.
void ZSortCameraList::Init2()
{
    SortAll();
}

void ZSortCameraList::FrameUpdate()
{
    SortAll();
}

void ZSortCameraList::End()
{
    FreeCameraList();
}

void ZSortCameraList::FreeCameraList()
{
    while (m_first)
        delete m_first;
    m_first = m_last = 0;
    m_current = 0;
}

bool ZSortCameraList::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    unsigned int index = (unsigned int)-1;
    unsigned int i = 0;
    for (CSORTCAMERALINK* link = m_first; link; link = link->m_next, ++i)
    {
        if (m_current == link)
            index = i;
        *save << link->m_ref;
        *save << link->m_fixed;
        *save << link->m_priority;
    }
    *save << (unsigned int)-1;
    *save << index;
    return true;
}

bool ZSortCameraList::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ReadInput(m_geom, *GetInput());
    unsigned int ref;
    *load >> ref;
    while (ref != (unsigned int)-1)
    {
        g_pSysInterface->m_engine->GeomRefToPtr(ref);
        CSORTCAMERALINK* link = new CSORTCAMERALINK(this, ref);
        *load >> link->m_fixed;
        *load >> link->m_priority;
        *load >> ref;
    }
    unsigned int index;
    *load >> index;
    unsigned int i = 0;
    for (CSORTCAMERALINK* link = m_first; link; link = link->m_next, ++i)
        if (i == index)
        {
            m_current = link;
            break;
        }
    return true;
}

void ZSortCameraList::SortAll()
{
    CSORTCAMERALINK* links[128];
    unsigned int count = 0;
    for (CSORTCAMERALINK* link = m_first; link && count < 128; link = link->m_next)
        links[count++] = link;
    for (unsigned int i = 0; i != count; ++i)
        if (!links[i]->m_fixed)
        {
            float quality = RequestQuality(links[i]->m_ref);
            links[i]->SetQuality(quality);
        }
}

float ZSortCameraList::RequestQuality(unsigned int ref)
{
    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!camera)
        return -666.0f;
    float quality = 0.0f;
    camera->SendCommand(m_requestQuality, &quality, 0);
    return quality;
}

inline CSORTCAMERALINK* ZSortCameraList::FindCamera(unsigned int ref)
{
    for (CSORTCAMERALINK* link = m_first; link; link = link->m_next)
        if (link->m_ref == ref)
            return link;
    return 0;
}

CSORTCAMERALINK* ZSortCameraList::AddCamera(unsigned int ref)
{
    m_geom->m_refs->Add(ref);
    return new CSORTCAMERALINK(this, ref);
}

CSORTCAMERALINK* ZSortCameraList::AddCamera(SCamWithPrio* camera)
{
    m_geom->m_refs->Add(camera->ref);
    return new CSORTCAMERALINK(this, camera->ref, camera->priority);
}

void ZSortCameraList::RemoveCamera(unsigned int ref)
{
    CSORTCAMERALINK* link = FindCamera(ref);
    if (link)
    {
        m_geom->m_refs->Remove(ref);
        delete link;
    }
}

int ZSortCameraList::Command(unsigned short message, void* data)
{
    if (message == m_add)
        AddCamera((unsigned int)data);
    else if (message == m_remove)
        RemoveCamera((unsigned int)data);
    else if (message == m_requestList)
    {
        ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr((unsigned int)data);
        camera->SendCommand(m_sendList, this, 0);
    }
    else if (message == m_addWithPrio)
        AddCamera((SCamWithPrio*)data);
    return 0;
}

void CMAINCAMERACONTROL::SetCrossHairMode(int mode, float* position)
{
    SigteMode data;
    data.mode = mode;
    if (position)
        vcpy(data.position, position);
    else
        vset(data.position, 0.0f, 0.0f, 0.0f);
    m_geom->SendCommand(m_crossHairRef, m_crossHair, &data);
}

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_MainCameraControl_ClassInfo(
    "ZCAMERA_MainCameraControl", sizeof(CMAINCAMERACONTROL), 0, "MainCameraControl", "ZCAMERA",
    10001, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMAINCAMERACONTROL>::AllocOne);

static inline void ReadCameraFog(float& begin, float& full)
{
    begin = ReadSceneCom("CameraFogBegin");
    full = ReadSceneCom("CameraFogFull");
    if (begin == 0.0f)
        begin = 0.65f;
    if (full == 0.0f)
        full = 0.95f;
}

void CMAINCAMERACONTROL::Init(ZCAMERA* camera, DBREAD& input)
{
    float nearDistance, farDistance;
    int* color;
    ReadCameraSettings(nearDistance, farDistance, color);
    m_backColor = 0;
    m_unknown_017f = 0;
    if (color)
        m_backColor = CameraBackColor(color);
    float targetLen = ReadSceneCom("CameraTargetLen");
    float begin, full;
    ReadCameraFog(begin, full);
    camera->SetNear(nearDistance);
    camera->SetFar(farDistance);
    camera->SetBackColor(m_backColor);
    SetSceneLens(camera, targetLen);
    m_geom->m_fog[0] = begin;
    m_geom->m_fog[1] = full;
    m_unknown_016d = 0;
    m_unknown_0171 = 0;
    m_oldCam = 0;
    m_toggleGates = false;
    m_flag = false;
    m_listRef = input;
    m_cameraUpdate = input;
    m_cameraPosition = input;
    m_requestList = input;
    m_sendList = input;
    m_crossHairRef = input;
    if (!m_crossHairRef)
        m_crossHairRef = ReadSceneCom("CrossHair");
    RegisterMessages();
    m_sort = 0;
    m_follow = 0;
    m_freeCam = false;
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapMainCameraControlInstance, "MainCameraControl", 0);
    m_drawDistance = g_pSysInterface->GetConfiguration()->GetGenericFloat("DrawDistance", 1.0f);
}

void CMAINCAMERACONTROL::RegisterMessages()
{
    m_crossHair = REH2_REGISTER_MESSAGE("SigteCon_CrossHairMode", 828);
    m_activate = REH2_REGISTER_MESSAGE("MainCameraControl_ActivateCamera", 829);
    m_deactivate = REH2_REGISTER_MESSAGE("MainCameraControl_DeactivateCamera", 830);
    m_getFollow = REH2_REGISTER_MESSAGE("MainCameraControl_GetFollowGeom", 831);
    m_addForce = REH2_REGISTER_MESSAGE("MainCameraControl_AddForceCamera", 832);
    m_removeForce = REH2_REGISTER_MESSAGE("MainCameraControl_RemoveForceCamera", 833);
    m_setFollow = REH2_REGISTER_MESSAGE("CamFollowGeom", 834);
    m_outOfCutSeq = REH2_REGISTER_MESSAGE("MSG_LNKOBJOUTOFCUTSEQ", 835);
    m_reset = REH2_REGISTER_MESSAGE("MSG_RESETCAMTOBESTPOS", 836);
    m_config = REH2_REGISTER_MESSAGE("UpdateConfiguration", 837);
    m_updateCrossHair = REH2_REGISTER_MESSAGE("MSG_UPDATECROSSHAIR", 839);
    m_planeStart = REH2_REGISTER_MESSAGE("MSG_CAMERAPLANESTART", 840);
    m_planeEnd = REH2_REGISTER_MESSAGE("MSG_CAMERAPLANEEND", 841);
}

void CMAINCAMERACONTROL::Init2()
{
    if (!m_crossHairRef)
        m_crossHairRef = ReadSceneCom("rSigte");
    m_geom->GetViewport(m_baseViewport);
    SetDefaultFog();
}

void CMAINCAMERACONTROL::End()
{
    g_pSysInterface->m_actions->RemoveActionMap("MainCameraControl");
}

int CMAINCAMERACONTROL::Command(unsigned short message, void* data)
{
    if (message == m_addForce)
    {
        m_cameras.Add((unsigned int)data);
        SetCrossHairMode(SigteMode::Hide, 0);
    }
    else if (message == m_removeForce)
    {
        m_cameras.Remove((unsigned int)data);
        SetCrossHairMode(SigteMode::Restore, 0);
    }
    else if (message == m_getFollow)
    {
        if (data)
            *static_cast<unsigned int*>(data) = m_follow;
    }
    else if (message == m_sendList)
        m_sort = static_cast<ZSortCameraList*>(data);
    else if (message == m_setFollow)
        m_follow = (unsigned int)data;
    else if (message == m_planeStart)
    {
        if (m_sort)
            for (CSORTCAMERALINK* link = m_sort->m_first; link; link = link->m_next)
                m_geom->SendCommand(link->m_ref, m_planeStart, data);
    }
    else if (message == m_planeEnd)
    {
        if (m_sort)
            for (CSORTCAMERALINK* link = m_sort->m_first; link; link = link->m_next)
                m_geom->SendCommand(link->m_ref, m_planeEnd, 0);
    }
    else if (message == m_outOfCutSeq)
        m_leftCutSeqRef = (unsigned int)data;
    else if (message == m_config)
        m_drawDistance = g_pSysInterface->GetConfiguration()->GetGenericFloat("DrawDistance", 1.0f);
    return 0;
}

bool CMAINCAMERACONTROL::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *save << m_follow;
    *save << m_toggleGates;
    *save << m_flag;
    save->Add(m_baseViewport, sizeof(m_baseViewport));
    *save << m_drawDistance;
    *save << m_freeCam;
    *save << m_crossHairMode;
    *save << m_crossHairRef;
    *save << m_listRef;
    *save << m_cameraUpdate;
    *save << m_cameraPosition;
    *save << m_requestList;
    *save << m_sendList;
    *save << m_cameras;
    *save << m_unknown_016d;
    *save << m_unknown_0171;
    *save << m_leftCutSeqRef;
    *save << m_backColor;
    *save << m_unknown_017f;
    return true;
}

bool CMAINCAMERACONTROL::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *load >> m_follow;
    *load >> m_toggleGates;
    *load >> m_flag;
    load->Get(m_baseViewport, sizeof(m_baseViewport));
    *load >> m_drawDistance;
    *load >> m_freeCam;
    *load >> m_crossHairMode;
    *load >> m_crossHairRef;
    m_oldCam = 0;
    *load >> m_listRef;
    *load >> m_cameraUpdate;
    *load >> m_cameraPosition;
    *load >> m_requestList;
    *load >> m_sendList;
    *load >> m_cameras;
    *load >> m_unknown_016d;
    *load >> m_unknown_0171;
    *load >> m_leftCutSeqRef;
    *load >> m_backColor;
    *load >> m_unknown_017f;
    m_sort = 0;
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapMainCameraControlInstance, "MainCameraControl", 0);
    RegisterMessages();
    return true;
}

inline void CMAINCAMERACONTROL::RequestCameraList()
{
    ZGEOM* list = g_pSysInterface->m_engine->GeomRefToPtr(m_listRef);
    list->SendCommand(m_requestList, (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom), 0);
}

void CMAINCAMERACONTROL::Load2()
{
    RequestCameraList();
    SetDefaultFog();
}

void CMAINCAMERACONTROL::FrameUpdate()
{
    UpdateMainCamera();
}

void __fastcall MouseConVect1(float* direction, float* previous, float* current, float x, float y)
{
    float horizontal[3], rotation[3], up[3];
    horizontal[0] = direction[0];
    horizontal[1] = 0.0f;
    horizontal[2] = direction[2];
    vnorm(horizontal);
    vset(up, 0.0f, 1.0f, 0.0f);
    float forward = vdot(direction, horizontal);
    float vertical = vdot(direction, up);
    float pitch = GetAngle(forward, vertical);
    float yaw = GetAngle(horizontal[2], horizontal[0]);
    vset(rotation, 0.0f, -yaw, 0.0f);
    vrot(direction, rotation);
    float low, high;
    if (vertical < 0.0f)
    {
        low = 271.0f * (3.14159265f / 180.0f) - pitch;
        high = 449.0f * (3.14159265f / 180.0f) - pitch;
    }
    else
    {
        low = -89.0f * (3.14159265f / 180.0f) - pitch;
        high = 89.0f * (3.14159265f / 180.0f) - pitch;
    }
    float delta = -(current[1] - previous[1]) * y;
    if (g_pSysInterface->GetConfiguration()->GetInvertMouse())
        delta = -delta;
    if (delta < low)
        delta = low;
    if (high < delta)
        delta = high;
    vset(rotation, -delta, 0.0f, 0.0f);
    vrot(direction, rotation);
    vset(rotation, 0.0f, yaw, 0.0f);
    vrot(direction, rotation);
    vset(rotation, 0.0f, (current[0] - previous[0]) * x, 0.0f);
    vrot(direction, rotation);
}

bool CMAINCAMERACONTROL::FreeCam()
{
    static int remCrossMode;
    // Windows leaves 36 bytes to remCrossMode. The SLUS storage
    // span is also consistent with nine floats. Only XYZ are used.
    static float vOldMouse[9];
    if (g_pSysInterface->m_actions->CheckAction("ToggleFreeCam", 0))
    {
        m_freeCam = !m_freeCam;
        if (m_freeCam)
        {
            ZGEOM* old = g_pSysInterface->m_engine->GeomRefToPtr(m_oldCam);
            if (old)
                old->SendCommand(m_deactivate, 0, (ZGEOM*)0);
            m_oldCam = 0;
            remCrossMode = m_crossHairMode;
            SetCrossHairMode(SigteMode::Center, 0);
            vcpy(vOldMouse, g_pSysInterface->m_mousePosition);
        }
        else
            SetCrossHairMode(remCrossMode, 0);
    }
    if (m_freeCam)
    {
        KeyControlGeom(m_geom);
        float matrix[9], pos[3];
        m_geom->GetRootTM(matrix, pos);
        if (vdist2(vOldMouse, g_pSysInterface->m_mousePosition) > 1.0f / 8192.0f)
        {
            float dir[3];
            vcpy(dir, matrix);
            MouseConVect1(dir, vOldMouse, g_pSysInterface->m_mousePosition, 0.004f, 0.004f);
            createmat(matrix, dir, 0);
            m_geom->SetRootTM(matrix, pos);
        }
        vcpy(vOldMouse, g_pSysInterface->m_mousePosition);
        return true;
    }
    return false;
}

void CMAINCAMERACONTROL::UpdateMainCamera()
{
    if (g_pSysInterface->m_actions->CheckAction("ToggleGates", 0))
        m_toggleGates ^= true;
    bool gates = m_toggleGates;
    if (!FreeCam())
    {
        ZCAMERA* camera = GetCamera();
        if (m_leftCutSeqRef && m_leftCutSeqRef == m_follow)
        {
            if (camera)
                m_geom->SendCommand(camera, m_reset, 0);
            m_leftCutSeqRef = 0;
        }
        if (!camera)
            return;

        float matrix[9], position[3];
        camera->GetRootTM(matrix, position);
        m_geom->SetRootTM(matrix, position);
        float viewport[4];
        camera->GetViewport(viewport);
        viewport[0] = viewport[2] * m_baseViewport[0] + viewport[0] * m_baseViewport[2];
        viewport[1] = viewport[3] * m_baseViewport[1] + viewport[1] * m_baseViewport[3];
        viewport[2] *= m_baseViewport[2];
        viewport[3] *= m_baseViewport[3];
        ZCAMERA* main = m_geom;
        main->m_nightVision = camera->m_nightVision;
        main->m_lightMultiplier = camera->m_lightMultiplier;
        main->m_forceLightUpdate = camera->m_forceLightUpdate;
        camera->m_forceLightUpdate = false;
        m_geom->SetViewport(viewport);
        m_geom->m_clearMode = camera->m_clearMode;
        m_geom->SetViewAspect(camera->GetViewAspect() / (m_baseViewport[2] / m_baseViewport[3]));
        m_geom->SetFOV(camera->m_fieldOfView * (180.0f / 3.14159265f));
        m_geom->SetNear(camera->m_nearDistance);
        m_geom->SetFar(m_drawDistance * camera->m_viewDistance);
        m_geom->m_flags &= ~0x190000;
        m_geom->m_flags |= camera->m_flags & 0x190000;
        m_geom->m_shadowsEnabled = camera->m_shadowsEnabled;
        ZROOM* hint = camera->GetCurrentRoomHint();
        m_geom->SetCurrentRoomHint(hint);
        if (!gates)
            gates = (camera->m_flags & ZCAMERA::IgnoreGates) != 0;
        if (m_geom->m_priority != camera->m_priority)
            m_geom->SetCameraListPrio((float)camera->m_priority);
        m_geom->m_backColor = m_backColor;
        if (objectName(camera))
        {
            int len = strlen(objectName(camera));
            if (len >= 16 && !memicmp(objectName(camera) + len - 16, "_OverrideBackCol", 16))
                m_geom->m_backColor = camera->m_backColor;
        }
        g_pSysInterface->m_engine->m_pRoot->SetFogColor(m_geom->m_backColor);
        if (camera->m_fog[0] == 0.0f && camera->m_fog[1] == 0.0f)
            SetDefaultFog();
        else
        {
            m_geom->m_fog[0] = camera->m_fog[0];
            m_geom->m_fog[1] = camera->m_fog[1];
        }
    }
    else
        m_geom->SetCurrentRoomHint(0);
    if (gates)
        m_geom->m_flags |= ZCAMERA::IgnoreGates;
    else
        m_geom->m_flags &= ~ZCAMERA::IgnoreGates;
    if (m_flag)
        m_geom->m_flags |= 0x400000;
    else
        m_geom->m_flags &= ~0x400000;
}

void CMAINCAMERACONTROL::SetDefaultFog()
{
    float begin = ReadSceneCom("CameraFogBegin");
    float full = ReadSceneCom("CameraFogFull");
    if (begin == 0.0f && full == 0.0f)
    {
        begin = 0.65f;
        full = 0.95f;
    }
    m_geom->m_fog[0] = begin;
    m_geom->m_fog[1] = full;
}

unsigned int CMAINCAMERACONTROL::GetOldCam()
{
    return m_oldCam;
}

ZCAMERA* CMAINCAMERACONTROL::GetCamera()
{
    unsigned int ref = 0;
    if (m_cameras.Count())
        ref = m_cameras.GetRefNr(0);
    else
    {
        if (!m_sort)
        {
            RequestCameraList();
            if (!m_sort)
                return 0;
        }
        // An initially empty list still goes through reference resolution.
        CSORTCAMERALINK* link = m_sort->m_first;
        if (link)
        {
            ZEngineDataBase* engine = g_pSysInterface->m_engine;
            ref = link->m_ref;
            while (link && !engine->GeomRefToPtr(ref))
            {
                m_sort->RemoveCamera(ref);
                link = m_sort->m_first;
                if (!link)
                    return 0;
                engine = g_pSysInterface->m_engine;
                ref = link->m_ref;
            }
        }
    }

    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (ref != m_oldCam)
    {
        if (m_oldCam)
        {
            ZGEOM* old = g_pSysInterface->m_engine->GeomRefToPtr(m_oldCam);
            if (old)
                old->SendCommand(m_deactivate, 0, 0);
        }
        if (camera)
            m_geom->SendCommand(ref, m_activate, this);
        else
            ref = 0;
        m_oldCam = ref;
    }
    else
        m_unknown_016d = 0;
    if (camera && (camera->m_classInfo->Type() & GeomType::Camera))
        return static_cast<ZCAMERA*>(camera);
    return 0;
}

void CMAINCAMERACONTROL::SetBaseViewport(const float* viewport)
{
    vcpy(m_baseViewport, viewport);
}

void CMAINCAMERACONTROL::GetBaseViewport(float* viewport) const
{
    vcpy(viewport, m_baseViewport);
}
