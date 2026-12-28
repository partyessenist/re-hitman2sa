#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\sigtecon.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/zwindows/winsys.h"
#include "engine/system/cconfiguration.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zwindows/window_position_inline.h"
#include "engine/zwindows/interface.h"

#include "engine/geomsbase/zpicobj.h"
#include "engine/eventsbase/sigtemode.h"

#pragma pack(push, 1)
class ZSIGTE : public CBaseEvent<ZGROUP>
{
public:
    ZSIGTE();
    virtual void Init(ZGROUP*, DBREAD&);
    virtual void InitData();
    virtual void End();
    void InitPointer(ZGEOM*);
    void SetPointer(REF);
    void HideAll();
    void Activate(int);
    ZGEOM* GetpCUI();
    virtual void FrameUpdate();
    void UpdateCrossHair();
    virtual int Command(unsigned short, void*);
    virtual void PushPopScene(bool);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    unsigned short m_suspend;
    int m_enabled;
    ZGROUP* m_group;
    REF m_cameraRef;
    ZCAMERA* m_camera;
    bool m_flagA;
    int m_state;
    int m_steps;
    float m_toleranceSq;
    unsigned short m_crossHairMode;
    V3 m_unknown_0093;
    int m_mode;
    int m_savedMode;
    V3 m_position;
    unsigned short m_getCrossHairPos2D;
    V3 m_screen;
    V3 m_mouse;
    char m_unknown_00cd[24];
    REF m_pointer;
    REF m_defaultPointer;
    REF m_contextPointer;
    unsigned short m_getTarget;
    REF m_cui;
    unsigned short m_context;
    unsigned short m_update;
    bool m_flagB;
    int m_hideCount;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_SigteCon_ClassInfo(
    "ZGROUP_SigteCon", sizeof(ZSIGTE), 0, "SigteCon", "ZGROUP",
    20000, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command |
        EventType::PushPopScene,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSIGTE>::AllocOne);

ZSIGTE::ZSIGTE()
{
    m_getTarget = REH2_REGISTER_MESSAGE("MSG_GETTARGET", 46);
    m_context = REH2_REGISTER_MESSAGE("MSG_CONTEXTPOINTER", 47);
    m_update = REH2_REGISTER_MESSAGE("MSG_UPDATECROSSHAIR", 48);
}

void ZSIGTE::Init(ZGROUP*, DBREAD& input)
{
    m_cameraRef = input;
    int steps = input;
    float tolerance = input;
    m_defaultPointer = input;
    m_contextPointer = input;
    InitData();
    m_steps = steps;
    m_toleranceSq = tolerance * tolerance;
    m_pointer = 0;
    m_hideCount = 0;
    m_mode = SigteMode::Initial;
    m_savedMode = SigteMode::Initial;
    vset(m_screen, 0, 0, 0);
    vset(m_mouse, 0, 0, 0);
    m_enabled = 1;
    m_flagA = true;
    m_state = 0;
    vset(m_unknown_0093, 0, 0, 0);
    HideAll();
    SetPointer(m_defaultPointer);
    m_flagB = false;
    if (m_geom->IsDerivedFrom(ZWINGROUP::TypeID))
        m_geom->Hide(false);
}

void ZSIGTE::InitData()
{
    m_crossHairMode = REH2_REGISTER_MESSAGE("SigteCon_CrossHairMode", 107);
    m_suspend = REH2_REGISTER_MESSAGE("MSG_SUSPEND", 108);
    m_getCrossHairPos2D = REH2_REGISTER_MESSAGE("GETCROSSHAIRPOS2D", 109);
    m_cui = 0;
    g_pSysInterface->m_engine->GetSceneCom()->SetVal("rSigte",
        int(g_pSysInterface->m_engine->GeomPtrToRef(m_geom)), CCOM_TYPE_REF);
    REF ref = ReadSceneCom("CrossHair");
    if (!ref)
        g_pSysInterface->m_engine->GetSceneCom()->SetVal("CrossHair",
            int(g_pSysInterface->m_engine->GeomPtrToRef(m_geom)), CCOM_TYPE_REF);
    if (!m_cameraRef)
        m_cameraRef = ReadSceneCom("MainCamera");
    m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(m_cameraRef));
    m_group = m_geom;
    m_group->m_pBaseGeom->SetControl(0, GeomCollision::Background | GeomCollision::Shot);
}

void ZSIGTE::End()
{
}

void ZSIGTE::InitPointer(ZGEOM* pointer)
{
    float scale[3] = {0.015f, 0.015f, 0.015f};
    if (pointer->IsDerivedFrom(ZPICOBJ::TypeID))
        static_cast<ZPICOBJ*>(pointer)->SetDrawScale(scale);
}

void ZSIGTE::SetPointer(REF ref)
{
    if (ref != m_pointer)
    {
        if (m_pointer)
        {
            ZGEOM* old = g_pSysInterface->m_engine->GeomRefToPtr(m_pointer);
            if (old)
                old->Hide(true);
        }
        m_pointer = ref;
        if (ref)
        {
            ZGEOM* pointer = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (pointer)
            {
                pointer->Hide(false);
                InitPointer(pointer);
            }
        }
    }
}

void ZSIGTE::HideAll()
{
    for (ZBaseGeom* geom = m_group->m_first; geom; geom = geom->Next)
        if (g_pSysInterface->m_engine->GeomPtrToRef(geom) != m_pointer)
            geom->Hide(true);
}

void ZSIGTE::Activate(int enabled)
{
    m_enabled = enabled;
    if (m_group)
    {
        m_group->Hide(!enabled);
        if (enabled)
            m_group->MakeActive();
        else
            m_group->MakeInactive();
    }
}

ZGEOM* ZSIGTE::GetpCUI()
{
    if (!m_cui)
    {
        m_cui = ReadSceneCom("CUI");
        if (!m_cui)
            return 0;
    }
    return g_pSysInterface->m_engine->GeomRefToPtr(m_cui);
}

void ZSIGTE::FrameUpdate()
{
    if (!m_enabled || !m_camera)
        return;

    ZGEOM* cui = GetpCUI();
    if (cui)
    {
        REF target = 0;
        cui->SendCommand(m_getTarget, &target, 0);
        if (target)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(target);
            if (geom && geom->IsDerivedFrom(ZLNKWHANDS::TypeID))
            {
                REF pointer = m_defaultPointer;
                ZItem* item = static_cast<ZLNKWHANDS*>(geom)->GetRHandItem();
                if (item)
                {
                    ZItemTemplate* info = item->GetItemTemplate();
                    if (info)
                        pointer = info->GetPointerPicture();
                }
                SetPointer(pointer);
            }
        }
    }

    V3 delta;
    if (m_mode == SigteMode::Center)
    {
        m_screen[0] = 0;
        m_screen[1] = 0;
        vset(delta, 0, 0, 0);
        vcpy(m_mouse, g_pSysInterface->m_mousePosition);
    }
    else if (m_mode == SigteMode::FixedPosition)
    {
        vcpy(m_screen, m_position);
        vset(delta, 0, 0, 0);
        vcpy(m_mouse, g_pSysInterface->m_mousePosition);
    }
    else
    {
        vsub(delta, g_pSysInterface->m_mousePosition, m_mouse);
        if (delta[0] != 0 || delta[1] != 0 || delta[2] != 0)
        {
            vscalar(delta, g_pSysInterface->GetConfiguration()->GetMouseSpeed() * 0.002f);
            if (!g_pSysInterface->GetConfiguration()->GetInvertMouse())
                vadd(m_screen, delta);
            else
            {
                m_screen[0] += delta[0];
                m_screen[1] -= delta[1];
            }
            vcpy(m_mouse, g_pSysInterface->m_mousePosition);
        }
    }

    if (m_screen[0] > 0.5f)
        m_screen[0] = 0.5f;
    if (m_screen[0] < -0.5f)
        m_screen[0] = -0.5f;
    if (m_screen[1] > 0.5f)
        m_screen[1] = 0.5f;
    if (m_screen[1] < -0.5f)
        m_screen[1] = -0.5f;
    UpdateCrossHair();
}

void ZSIGTE::UpdateCrossHair()
{
    float point[3] = {m_screen[0], -m_screen[1], 0};
    float world[3];
    if (m_geom->IsDerivedFrom(ZWINGROUP::TypeID))
    {
        float viewport[4];
        static_cast<ZWINGROUP*>(m_geom)->GetSystem()->GetCamera()->GetViewport(viewport);
        viewport[0] *= g_pSysInterface->m_displayWidth;
        viewport[2] *= g_pSysInterface->m_displayWidth;
        viewport[1] *= g_pSysInterface->m_displayHeight;
        viewport[3] *= g_pSysInterface->m_displayHeight;
        float centerX = viewport[2] * 0.5f;
        float centerY = viewport[3] * 0.5f;
        SetMenuPosition(static_cast<ZWINGROUP*>(m_geom),
            centerX + viewport[2] * m_screen[0], centerY + viewport[3] * m_screen[1], 0.0f);
    }
    else
    {
        m_camera->Proj2D3D(point, world);
        vscalar(world, 11.763519f / m_camera->m_fieldOfView);
        m_camera->GetRootPoint(world);
        float rotation[3], matrix[9];
        vset(rotation, 0, 0, 0);
        mreset(matrix);
        mrot(matrix, rotation);
        m_camera->GetRootVect(matrix + 6);
        m_camera->GetRootVect(matrix + 3);
        m_camera->GetRootVect(matrix);
        m_group->SetRootTM(matrix, world);
    }
}

int ZSIGTE::Command(unsigned short command, void* data)
{
    if (command == m_update)
        UpdateCrossHair();
    if (command == m_context)
    {
        ZGEOM* pointer = g_pSysInterface->m_engine->GeomRefToPtr(m_contextPointer);
        if (pointer)
            pointer->Hide(!data);
    }
    else if (command == m_suspend)
    {
        Activate(!data);
    }
    else if (command == m_crossHairMode)
    {
        SigteMode* mode = static_cast<SigteMode*>(data);
        switch (mode->mode)
        {
        case SigteMode::FixedPosition:
            vcpy(m_position, mode->position);
            break;
        case SigteMode::Hide:
            if (!m_hideCount++)
            {
                m_group->Hide(true);
                m_group->MakeInactive();
                m_savedMode = m_mode;
            }
            break;
        case SigteMode::Restore:
            if (--m_hideCount <= 0)
            {
                if (m_enabled)
                {
                    m_group->Hide(false);
                    m_group->MakeActive();
                }
                m_mode = m_savedMode;
                m_hideCount = 0;
                return 0;
            }
            break;
        }
        m_mode = mode->mode;
    }
    else if (command == m_getCrossHairPos2D)
    {
        float* position = static_cast<float*>(data);
        position[0] = m_screen[0];
        position[1] = m_screen[1];
    }
    return 0;
}

void ZSIGTE::PushPopScene(bool push)
{
    if (!push)
    {
        m_screen[0] = 0;
        m_screen[1] = 0;
        vcpy(m_mouse, g_pSysInterface->m_mousePosition);
    }
}

bool ZSIGTE::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_enabled;
    *game << m_flagA;
    *game << m_state;
    *game << m_steps;
    *game << m_toleranceSq;
    *game << m_mode;
    *game << m_position;
    *game << m_screen;
    *game << m_mouse;
    *game << m_pointer;
    *game << m_defaultPointer;
    *game << m_contextPointer;
    *game << m_cui;
    *game << m_flagB;
    *game << m_hideCount;
    *game << m_cameraRef;
    return true;
}

bool ZSIGTE::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    *game >> m_enabled;
    *game >> m_flagA;
    *game >> m_state;
    *game >> m_steps;
    *game >> m_toleranceSq;
    *game >> m_mode;
    *game >> m_position;
    *game >> m_screen;
    *game >> m_mouse;
    *game >> m_pointer;
    *game >> m_defaultPointer;
    *game >> m_contextPointer;
    *game >> m_cui;
    *game >> m_flagB;
    *game >> m_hideCount;
    *game >> m_cameraRef;
    InitData();
    return true;
}
