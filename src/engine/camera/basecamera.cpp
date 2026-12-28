#define REH2_SOURCE_FILE "Z:\\code\\engine\\camera\\basecamera.cpp"

#include "engine/camera/basecamera.h"
#include "engine/camera/camerasetup_inline.h"

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_BaseCamera_ClassInfo(
    "ZCAMERA_BaseCamera", sizeof(ZBaseCamera), 0, "BaseCamera", "ZCAMERA",
    1001, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZBaseCamera>::AllocOne);

void ZBaseCamera::Init(ZCAMERA* camera, DBREAD&)
{
    RegisterMessages();
    m_geom->m_clearMode = ZCAMERA::ClearScene;
    m_active = false;
    m_enabled = false;
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    if (scene->Exists("CameraNear", 0))
        camera->SetNear(scene->Get("CameraNear"));
    if (scene->Exists("CameraFar", 0))
        camera->SetFar(scene->Get("CameraFar"));
    if (scene->Exists("CameraTargetLen", 0))
        camera->SetTargetLen(scene->Get("CameraTargetLen"));
    if (scene->Exists("CameraBackColor", 0))
    {
        int* color = scene->Get("CameraBackColor");
        camera->SetBackColor(CameraBackColor(color));
    }
    if (scene->Exists("CameraFOV", 0))
        camera->SetFOV(scene->Get("CameraFOV"));
    else
        camera->SetFOV(67.4f);
}

int ZBaseCamera::Command(unsigned short message, void* data)
{
    if (message == m_request)
        *static_cast<float*>(data) = GetQuality();
    else if (message == m_activate)
        ActivateCamera(static_cast<CMAINCAMERACONTROL*>(data));
    else if (message == m_deactivate)
        DeactivateCamera();
    else if (message == m_enable)
        EnableCamera(true);
    else if (message == m_disable)
        EnableCamera(false);
    else if (message == m_reset)
        ResetCamToBestPos();
    return 0;
}

float ZBaseCamera::GetQuality()
{
    return 0.0f;
}

void ZBaseCamera::ActivateCamera(CMAINCAMERACONTROL*)
{
    m_active = true;
}

void ZBaseCamera::DeactivateCamera()
{
    m_active = false;
}

void ZBaseCamera::EnableCamera(bool enable)
{
    m_enabled = enable;
}

void ZBaseCamera::ResetCamToBestPos()
{
}

void ZBaseCamera::RegisterMessages()
{
    m_request = REH2_REGISTER_MESSAGE("Camera_RequestQuality", 116);
    m_send = REH2_REGISTER_MESSAGE("Camera_SendQuality", 117);
    m_activate = REH2_REGISTER_MESSAGE("MainCameraControl_ActivateCamera", 118);
    m_deactivate = REH2_REGISTER_MESSAGE("MainCameraControl_DeactivateCamera", 119);
    m_enable = REH2_REGISTER_MESSAGE("EnableCamera", 120);
    m_disable = REH2_REGISTER_MESSAGE("DisableCamera", 121);
    m_add = REH2_REGISTER_MESSAGE("Camera_Add", 122);
    m_remove = REH2_REGISTER_MESSAGE("Camera_Remove", 123);
    m_reset = REH2_REGISTER_MESSAGE("MSG_RESETCAMTOBESTPOS", 124);
}

bool ZBaseCamera::Save(ZSaveGame* save)
{
    ZEventBase::Save(save);
    *save << m_active;
    *save << m_enabled;
    return true;
}

bool ZBaseCamera::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    RegisterMessages();
    *load >> m_active;
    *load >> m_enabled;
    return true;
}
