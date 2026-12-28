#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\camera\\blankscreencamera.cpp"

#include "engine/camera/basecamera.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"

#pragma pack(push, 1)
class CBlankScreenCamera : public ZBaseCamera
{
public:
    virtual void Init(ZCAMERA* camera, DBREAD& input);
    virtual int Command(unsigned short message, void* data);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void RegisterMessages();
    virtual float GetQuality() { return m_quality; }

    unsigned short m_request;
    unsigned short m_setQuality;
    unsigned short m_activate;
    unsigned short m_deactivate;
    unsigned int m_oldRoot;
    unsigned int m_root;
    float m_quality;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_BlankScreenCamera_ClassInfo(
    "ZCAMERA_BlankScreenCamera", sizeof(CBlankScreenCamera), 0, "BlankScreenCamera", "ZCAMERA",
    1001, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CBlankScreenCamera>::AllocOne);

void CBlankScreenCamera::Init(ZCAMERA* camera, DBREAD& input)
{
    int color = camera->m_backColor;
    ZBaseCamera::Init(camera, input);
    camera->SetBackColor(color);
    RegisterMessages();
    const char* name = objectName(m_geom);
    SetSceneGeomRef(name, m_geom);
    m_root = input;
    m_quality = 1.0f;
}

void CBlankScreenCamera::RegisterMessages()
{
    m_request = REH2_REGISTER_MESSAGE("Camera_RequestQuality", 35);
    m_setQuality = REH2_REGISTER_MESSAGE("SetQuality", 36);
    m_activate = REH2_REGISTER_MESSAGE("MainCameraControl_ActivateCamera", 37);
    m_deactivate = REH2_REGISTER_MESSAGE("MainCameraControl_DeactivateCamera", 38);
}

int CBlankScreenCamera::Command(unsigned short message, void* data)
{
    if (message == m_request)
    {
        *static_cast<float*>(data) = m_quality;
        return 0;
    }
    else if (message == m_setQuality)
        m_quality = *reinterpret_cast<float*>(&data);
    else if (message == m_activate)
    {
        REF ref = ReadSceneCom("MainCamera");
        ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        m_oldRoot = g_pSysInterface->m_engine->GeomPtrToRef(camera->GetCameraRoot());
        m_geom->m_flags |= ZCAMERA::IgnoreGates;
        camera->SetCameraRoot(m_root);
        unsigned int osd = ReadSceneCom("rOSD");
        m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_WEAPONSDISPLAYSHOW", 59), 0);
    }
    else if (message == m_deactivate)
    {
        REF ref = ReadSceneCom("MainCamera");
        ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        camera->SetCameraRoot(m_oldRoot);
        unsigned int osd = ReadSceneCom("rOSD");
        m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_WEAPONSDISPLAYSHOW", 66), (void*)1);
    }
    return ZBaseCamera::Command(message, data);
}

bool CBlankScreenCamera::Save(ZSaveGame* save)
{
    if (!ZBaseCamera::Save(save))
        return false;
    *save << m_oldRoot;
    *save << m_root;
    *save << m_quality;
    return true;
}

bool CBlankScreenCamera::Load(ZLoadGame* load)
{
    if (!ZBaseCamera::Load(load))
        return false;
    *load >> m_oldRoot;
    *load >> m_root;
    *load >> m_quality;
    RegisterMessages();
    const char* name = objectName(m_geom);
    SetSceneGeomRef(name, m_geom);
    return true;
}
