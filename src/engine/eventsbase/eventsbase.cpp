#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\eventsbase.cpp"

#include "engine/geomsbase/zgate.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/system/actionmapdefinition.h"
#include "engine/classinfo.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zbasegeom_command.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/zstdlib/reftab.h"
#include "engine/geomsbase/zshape.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomcenter.h"
#include "engine/timetype_math.inl"
#include "engine/timetype_scale.inl"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsbase/zgroup.h"

#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/consolecommand.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/camera/keycontrolgeom_inline.h"
#include "engine/drawing/renderbase.h"
#include "engine/zstdlib/zbasegeom_inline.h"
#include "engine/geomsextend/zactor.h"
#include "engine/geomsextend/hitinfo.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/geomsextend/bombactors_inline.h"
#include <string.h>
#include <windows.h>

class ZBoundDeactivator : public CBaseEvent<ZGEOM>
{
public:
    ZBoundDeactivator();
    virtual ~ZBoundDeactivator();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void FrameUpdate();
    virtual void End();
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_BoundDeactivator_ClassInfo(
    "ZGEOM_BoundDeactivator", sizeof(ZBoundDeactivator), 0, "BoundDeactivator", "ZGEOM",
    10100, EventType::Init | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZBoundDeactivator>::AllocOne);

ZBoundDeactivator::ZBoundDeactivator()
{
}

ZBoundDeactivator::~ZBoundDeactivator()
{
}

void ZBoundDeactivator::Init(ZGEOM*, DBREAD& input)
{
    REFTAB32 refs;
    input.GetRefTab(&refs);
}

void ZBoundDeactivator::End()
{
}

void ZBoundDeactivator::FrameUpdate()
{
}

class ZBoundDeactivateRegister : public CBaseEvent<ZGEOM>
{
public:
    ZBoundDeactivateRegister();
    virtual ~ZBoundDeactivateRegister();
    virtual void Init(ZGEOM*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_BoundDeactivateRegister_ClassInfo(
    "ZGEOM_BoundDeactivateRegister", sizeof(ZBoundDeactivateRegister), 0, "BoundDeactivateRegister", "ZGEOM",
    10100, EventType::Init,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZBoundDeactivateRegister>::AllocOne);

ZBoundDeactivateRegister::ZBoundDeactivateRegister()
{
}

ZBoundDeactivateRegister::~ZBoundDeactivateRegister()
{
}

void ZBoundDeactivateRegister::Init(ZGEOM*, DBREAD& input)
{
    REFTAB32 refs;
    input.GetRefTab(&refs);
    Remove();
}

class ZAdoptVisibility : public CBaseEvent<ZROOM>
{
public:
    virtual void Init(ZROOM*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZROOM_AdoptVisibility_ClassInfo(
    "ZROOM_AdoptVisibility", sizeof(ZAdoptVisibility), 0, "AdoptVisibility", "ZROOM",
    1000, EventType::Init,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZAdoptVisibility>::AllocOne);

void ZAdoptVisibility::Init(ZROOM*, DBREAD& input)
{
    float matrix[9], pos[3];
    m_geom->GetRootTM(matrix, pos);
    if (matrix[6] != 1.0f || matrix[4] != 1.0f || matrix[2] != 1.0f ||
        pos[0] != 0.0f || pos[1] != 0.0f || pos[2] != 0.0f)
        return;

    REFTAB32 refs;
    input.GetRefTab(&refs);
    RefRun it;
    refs.RunInitNxtRef(&it);
    for (unsigned int ref = refs.RunNxtRef(&it); it._RunPtr; ref = refs.RunNxtRef(&it))
    {
        ZGEOM* obj = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (obj->IsDerivedFrom(ZGROUP::TypeID))
        {
            ZGROUP* group = static_cast<ZGROUP*>(obj);
            for (const ZBaseGeom* geom = group->m_pBaseGeom; geom; group->RecurGetNextGroup(&geom))
                if (geom->IsDerivedFrom(ZROOM::TypeID))
                {
                    ZROOM* room = static_cast<ZROOM*>(geom->m_pExtraGeom);
                    ZBaseGeom* base = m_geom->m_pBaseGeom;
                    room->SetAttachedDrawBaseGeom(base);
                }
        }
    }
    Remove();
}

static void __fastcall KeyControlGeom(ZGEOM* geom)
{
    float position[3], matrix[9];
    geom->m_pBaseGeom->GetPos(position);
    geom->m_pBaseGeom->GetMat(matrix);
    static float rspeed = 0.0f, mspeed = 0.0f;
    static float vRemMouse[2];
    rspeed += g_pSysInterface->m_value * 4.0f;
    mspeed += g_pSysInterface->m_value * 4.0f;
    if (rspeed > 2.0f)
        rspeed = 2.0f;
    if (mspeed > 2.0f)
        mspeed = 2.0f;
    float scale = g_pSysInterface->m_value;
    scale *= 30.0f;
    float delta[3], angles[3];
    vset(delta, 0.0f, 0.0f, 0.0f);
    vset(angles, 0.0f, 0.0f, 0.0f);
    float move = mspeed * (1.5f * 5.0f);
    move *= scale;
    float turn = rspeed * (3.0f * 3.14159265f);
    turn *= 0.005f;
    turn *= scale;
    bool changed = false;
    float mouse[2], difference[2];
    mouse[0] = g_pSysInterface->m_mousePosition[0];
    mouse[1] = g_pSysInterface->m_mousePosition[1];
    v2sub(difference, mouse, vRemMouse);
    vRemMouse[0] = mouse[0];
    vRemMouse[1] = mouse[1];
    v2scalar(difference, g_pSysInterface->m_value * 0.2f);
    angles[0] = -difference[1];
    angles[1] = -difference[0];
    if (v2len(angles) > 0.0001220703125f)
        changed = true;
    if (!g_pSysInterface->CheckKeyAlways(VK_MENU) && !g_pSysInterface->CheckKeyAlways(VK_CONTROL) &&
        !g_pSysInterface->CheckKeyAlways(VK_SHIFT))
    {
        if (g_pSysInterface->CheckKeyAlways(VK_UP))
        {
            delta[2] += move;
            changed = true;
        }
        if (g_pSysInterface->CheckKeyAlways(VK_DOWN))
        {
            delta[2] -= move;
            changed = true;
        }
        if (g_pSysInterface->CheckKeyAlways(VK_LEFT))
        {
            angles[1] += turn;
            changed = true;
        }
        if (g_pSysInterface->CheckKeyAlways(VK_RIGHT))
        {
            angles[1] -= turn;
            changed = true;
        }
    }
    if (g_pSysInterface->CheckKeyAlways(VK_CONTROL))
    {
        if (!g_pSysInterface->CheckKeyAlways(VK_SHIFT))
        {
            if (g_pSysInterface->CheckKeyAlways(VK_UP))
            {
                delta[1] -= move;
                changed = true;
            }
            if (g_pSysInterface->CheckKeyAlways(VK_DOWN))
            {
                delta[1] += move;
                changed = true;
            }
            if (g_pSysInterface->CheckKeyAlways(VK_LEFT))
            {
                delta[0] -= move;
                changed = true;
            }
            if (g_pSysInterface->CheckKeyAlways(VK_RIGHT))
            {
                delta[0] += move;
                changed = true;
            }
        }
    }
    else if (g_pSysInterface->CheckKeyAlways(VK_SHIFT))
    {
        if (g_pSysInterface->CheckKeyAlways(VK_UP))
        {
            angles[0] += turn;
            changed = true;
        }
        if (g_pSysInterface->CheckKeyAlways(VK_DOWN))
        {
            angles[0] -= turn;
            changed = true;
        }
        if (g_pSysInterface->CheckKeyAlways(VK_LEFT))
        {
            angles[2] += turn;
            changed = true;
        }
        if (g_pSysInterface->CheckKeyAlways(VK_RIGHT))
        {
            angles[2] -= turn;
            changed = true;
        }
    }
    if (!changed)
    {
        rspeed = 0.0f;
        mspeed = 0.0f;
        return;
    }
    ApplyKeyControlMotion(geom, position, matrix, delta, angles, true);
}

#pragma pack(push, 1)
class ZPreviewCamera : public CBaseEvent<ZCAMERA>
{
public:
    ZPreviewCamera();
    virtual ~ZPreviewCamera();
    virtual void Init(ZCAMERA*, DBREAD&);
    virtual void FrameUpdate();

    CConsoleCommandBool* m_enableCommand;
    CConsoleCommandVar* m_lengthCommand;
    CConsoleCommandBool* m_dynamicCommand;
    CConsoleCommandBool* m_staticCommand;
    bool m_enableLine;
    float m_lineLength;
    bool m_checkDynamic;
    bool m_checkStatic;
};

void ZPreviewCamera::Init(ZCAMERA*, DBREAD&)
{
}
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZCAMERA_PreviewCamera_ClassInfo(
    "ZCAMERA_PreviewCamera", sizeof(ZPreviewCamera), 0, "PreviewCamera", "ZCAMERA",
    0, EventType::Init | EventType::FrameUpdate | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZPreviewCamera>::AllocOne);

ZPreviewCamera::ZPreviewCamera()
{
    m_enableLine = false;
    m_lineLength = 1000.0f;
    m_checkDynamic = true;
    m_checkStatic = true;
    m_dynamicCommand = new CConsoleCommandBool("cam_coli_check_dynamic",
        "Colision against dynamic objects", &m_checkDynamic);
    g_pSysInterface->RegisterCommand(m_dynamicCommand);
    // Windows binds both command names to the same flag at +0x87.
    m_staticCommand = new CConsoleCommandBool("cam_coli_check_static",
        "Colision against static objects", &m_checkDynamic);
    g_pSysInterface->RegisterCommand(m_staticCommand);
    m_enableCommand = new CConsoleCommandBool("cam_coli_enable", "Coli Line is enabled", &m_enableLine);
    g_pSysInterface->RegisterCommand(m_enableCommand);
    m_lengthCommand = new CConsoleCommandVar("cam_coli_len", "Length of line", &m_lineLength);
    g_pSysInterface->RegisterCommand(m_lengthCommand);
}

ZPreviewCamera::~ZPreviewCamera()
{
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_dynamicCommand);
    delete m_dynamicCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_staticCommand);
    delete m_staticCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_enableCommand);
    delete m_enableCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_lengthCommand);
    delete m_lengthCommand;
}

void ZPreviewCamera::FrameUpdate()
{
    static bool bWaitOff = false;
    static unsigned int lLine = 0;
    bWaitOff = false;
    KeyControlGeom(m_geom);
    if (m_enableLine)
    {
        SExtendedImpactInfo impact;
        impact.fPercent = 1.0f;
        float start[3] = {0.0f, -1.0f, 0.0f};
        float ray[3] = {0.0f, 0.0f, m_lineLength};
        m_geom->GetRootPoint(start);
        m_geom->GetRootVect(ray);
        g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 393);
        g_pSysInterface->m_renderer->m_collision->CalcLineColi(
            &impact, GT_StdObjs, start, ray, false, ~0u, m_checkStatic, m_checkDynamic);
        g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 395);
        impact.fPercent = 1.0f;
        g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 397);
        bool hit = g_pSysInterface->m_renderer->m_collision->CalcLineColi(
            &impact, GT_StdObjs, start, ray, false, ~0u, m_checkStatic, m_checkDynamic);
        g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 399);
        float end[3];
        vscalar(end, ray, 1.0f);
        vadd(end, start);
        if (!lLine)
            lLine = g_pSysInterface->m_engine->m_pRoot->AddLine(start, end, hit ? 0xffff0000 : 0xff00ff00);
        else
            g_pSysInterface->m_engine->m_pRoot->ModifyLine(lLine, start, end, hit ? 0xffff0000 : 0xff00ff00);
    }
}

SInputActionDefinition ZActionMapActionsRootControl[] = {
    {"ToggleTexture", ActionActivation::Tap, "K_T", "0", 0, 0, ActionOption::DebugKey},
    {"DisplaySounds", ActionActivation::Tap, "K_F3+K_LSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"DisplayGates", ActionActivation::Tap, "K_F5+K_LSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"DisplayLights", ActionActivation::Tap, "K_F6+K_LSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"DisplayCameras", ActionActivation::Tap, "K_F7+K_LSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"DisplayGrid", ActionActivation::Tap, "K_F8+K_LSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"InstantKill", ActionActivation::Tap, "K_F11+K_LSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"InstantKillR", ActionActivation::Tap, "K_F11+K_RSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"Explode", ActionActivation::Tap, "K_F12+K_LSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"ExplodeR", ActionActivation::Tap, "K_F12+K_RSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"ShootAtEverything", ActionActivation::Tap, "K_L+K_RSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {0}
};

REH2_ACTION_MAP(RootControl, false)

// Earlier Windows registration. Field and private helper spellings are provisional.
#pragma pack(push, 1)
class CRootGroup : public CBaseEvent<ZGROUP>
{
public:
    virtual void Init(ZGROUP*, DBREAD&);
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();

private:
    void ToggleTexture();
    void DisplayGates();
    void DisplayLights();
    void DisplayCameras();
    void DisplaySounds();
    void DisplayGrid();
    void InstantKill();
    void Explode();
    void DisplayName();
    void ShootAtEverything();

    float m_displayName;
    CConsoleCommandVar* m_displayCommand;
    bool m_gates;
    bool m_lights;
    bool m_cameras;
    bool m_sounds;
    bool m_grid;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_RootGroup_ClassInfo(
    "ZGROUP_RootGroup", sizeof(CRootGroup), 0, "RootGroup", "ZGROUP",
    0, EventType::Init | EventType::End | EventType::FrameUpdate | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CRootGroup>::AllocOne);

void CRootGroup::Init(ZGROUP*, DBREAD&)
{
    m_displayName = 0.0f;
    m_displayCommand = 0;
    m_gates = false;
    m_lights = false;
    m_cameras = false;
    m_sounds = false;
    m_grid = false;
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapRootControlInstance, "RootControl", 0);
    m_displayCommand = new CConsoleCommandVar("DisplayName",
        "When set, the name of the object under the mouse is displayed on screen", &m_displayName);
    g_pSysInterface->RegisterCommand(m_displayCommand);
}

void CRootGroup::End()
{
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_displayCommand);
    delete m_displayCommand;
    g_pSysInterface->m_actions->RemoveActionMap("RootControl");
}

bool CRootGroup::Save(ZSaveGame*)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    return true;
}

bool CRootGroup::Load(ZLoadGame*)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    Init(m_geom, *GetInput());
    return true;
}

void CRootGroup::FrameUpdate()
{
    if (g_pSysInterface->m_actions->CheckAction("ToggleTexture", 0))
        ToggleTexture();
    if (g_pSysInterface->m_actions->CheckAction("DisplayGates", 0))
        DisplayGates();
    if (g_pSysInterface->m_actions->CheckAction("DisplayLights", 0))
        DisplayLights();
    if (g_pSysInterface->m_actions->CheckAction("DisplayCameras", 0))
        DisplayCameras();
    if (g_pSysInterface->m_actions->CheckAction("DisplaySounds", 0))
        DisplaySounds();
    if (g_pSysInterface->m_actions->CheckAction("DisplayGrid", 0))
        DisplayGrid();
    if (g_pSysInterface->m_actions->CheckAction("InstantKill", 0))
        InstantKill();
    if (g_pSysInterface->m_actions->CheckAction("InstantKillR", 0))
        InstantKill();
    if (g_pSysInterface->m_actions->CheckAction("Explode", 0))
        Explode();
    if (g_pSysInterface->m_actions->CheckAction("ExplodeR", 0))
        Explode();
    if (g_pSysInterface->m_actions->CheckAction("ShootAtEverything", 0))
        ShootAtEverything();
    if (m_displayName)
        DisplayName();
}

void CRootGroup::ToggleTexture()
{
    bool enable = true;
    int i = 0;
    unsigned int ref = g_pSysInterface->m_currentRender->GetCamera(i);
    while (ref)
    {
        ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        if (!i)
        {
            enable = true;
            if (camera->m_flags & 0x10)
                enable = false;
        }
        if (camera)
        {
            if (enable)
                camera->m_flags |= 0x10;
            else
                camera->m_flags &= ~0x10;
        }
        ref = g_pSysInterface->m_currentRender->GetCamera(++i);
    }
}

static inline void ToggleDisplay(bool& flag, unsigned int type, bool mask)
{
    flag = !flag;
    for (const ZBaseGeom* geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom; geom;
         g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom))
    {
        if (mask ? (geom->GetType() & type) != 0 :
            (geom->m_pExtraGeom && geom->m_pExtraGeom->m_classInfo->Type() == type))
            const_cast<ZBaseGeom*>(geom)->Display(flag);
    }
}

void CRootGroup::DisplayGates()
{
    ToggleDisplay(m_gates, ZGATE::TypeID, false);
}

void CRootGroup::DisplayLights()
{
    ToggleDisplay(m_lights, GeomType::Light, true);
    g_pSysInterface->m_engine->m_bLightDisplay = m_lights;
}

void CRootGroup::DisplayCameras()
{
    ToggleDisplay(m_cameras, GeomType::Camera, true);
    g_pSysInterface->m_engine->m_bCameraDisplay = m_cameras;
}

void CRootGroup::DisplaySounds()
{
    ToggleDisplay(m_sounds, ZSNDOBJ::TypeID, false);
    g_pSysInterface->m_engine->m_bSoundDisplay = m_sounds;
}

void CRootGroup::DisplayGrid()
{
    m_grid = !m_grid;
    m_geom->Display(m_grid);
}

void CRootGroup::InstantKill()
{
    unsigned int ref = g_pSysInterface->m_currentRender->GetCamera(0);
    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (ref && camera)
    {
        SScreenSelect select;
        camera->GetScreenSelect(
            &select, true, GeomCollision::Background | GeomCollision::Shot | GeomCollision::Coli3, 0.0f);
        if (select.rGeom)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(select.rGeom);
            if (geom && geom->IsDerivedFrom(ZActor::TypeID))
            {
                char* event = "Msg_InstantDeath";
                geom->SendCommand(geom, REH2_REGISTER_MESSAGE("ScriptEvent", 634), &event);
            }
        }
    }
}

void CRootGroup::Explode()
{
    unsigned int ref = g_pSysInterface->m_currentRender->GetCamera(0);
    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (ref && camera)
    {
        SScreenSelect select;
        camera->GetScreenSelect(
            &select, true, GeomCollision::Background | GeomCollision::Shot | GeomCollision::Coli3, 0.0f);
        if (select.rGeom)
        {
            float point[3];
            vcpy(point, select.p0);
            BombActorsAtPoint(point, false, REH2_SOURCE_FILE, 674);
        }
    }
}

void CRootGroup::DisplayName()
{
    unsigned int ref = g_pSysInterface->m_currentRender->GetCamera(0);
    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (camera)
    {
        SScreenSelect select;
        if (camera->GetScreenSelect(
            &select, true, GeomCollision::Background | GeomCollision::Shot | GeomCollision::Coli3, 0.0f))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(select.rGeom);
            MYSTR name = (char*)geom->CalcTotalName(false);
            // The Windows build keeps the name lookup and height query, with no text draw.
            char* leaf = strrchr(name, '/');
            if (!leaf)
                leaf = name;
            g_pSysInterface->m_currentRender->GetSizeY();
        }
        else
            g_pSysInterface->m_currentRender->GetSizeY();
    }
}

void CRootGroup::ShootAtEverything()
{
    COLI hit;
    unsigned short command = REH2_REGISTER_MESSAGE("ProjectileHit", 710);
    REFTAB refs(0x2800, 0);
    const ZBaseGeom* geom;
    for (geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom; geom;
         g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom))
        refs.Add(g_pSysInterface->m_engine->GeomPtrToRef(const_cast<ZBaseGeom*>(geom)));
    RefRun run;
    refs.RunInitNxtRef(&run);
    for (unsigned int ref = refs.RunNxtRef(&run); run._RunPtr; ref = refs.RunNxtRef(&run))
    {
        geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
        if (geom)
        {
            hit.ColiRef = g_pSysInterface->m_engine->GeomPtrToRef(const_cast<ZBaseGeom*>(geom));
            vset(hit.cp, 0.0f, 0.0f, 0.0f);
            SHitInfo info;
            info.shot = 0;
            info.collision = &hit;
            info.source = 0;
            info.weapon = 0;
            info.item = 0;
            const_cast<ZBaseGeom*>(geom)->SendCommand(command, &info, 0);
        }
    }
}

#pragma pack(push, 1)
class ZT1GuideController : public CBaseEvent<ZSHAPE>
{
public:
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Init(ZSHAPE*, DBREAD&);
    virtual int Command(unsigned short, void*);

    unsigned short m_getCameraPlane;
    unsigned int m_cameraPlane;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSHAPE_T1GuideControler_ClassInfo(
    "ZSHAPE_T1GuideControler", sizeof(ZT1GuideController), 0, "T1GuideControler", "ZSHAPE",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZT1GuideController>::AllocOne);

bool ZT1GuideController::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_cameraPlane;
    return true;
}

bool ZT1GuideController::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    *game >> m_cameraPlane;
    m_getCameraPlane = REH2_REGISTER_MESSAGE("MSG_GETCAMERAPLANE", 762);
    return true;
}

void ZT1GuideController::Init(ZSHAPE*, DBREAD& input)
{
    static_cast<float>(input);
    m_cameraPlane = input;
    m_getCameraPlane = REH2_REGISTER_MESSAGE("MSG_GETCAMERAPLANE", 770);
    ZLIST* list = static_cast<ZLIST*>(g_pSysInterface->m_engine->m_pRoot->FindGeom(
        "T1GuideList", 0));
    if (!list)
        list = static_cast<ZLIST*>(g_pSysInterface->m_engine->m_pRoot->CreateGeom(
            "T1GuideList", "ZLIST", false, true));
    float position[3];
    m_geom->m_pBaseGeom->GetPos(position);
    m_geom->SetPos(position);
    list->AddGeom(m_geom);
    ZGEOM* plane = g_pSysInterface->m_engine->GeomRefToPtr(m_cameraPlane);
    if (plane)
        plane->Hide(true);
}

int ZT1GuideController::Command(unsigned short command, void* data)
{
    if (m_getCameraPlane && command == m_getCameraPlane && data)
        *static_cast<unsigned int*>(data) = m_cameraPlane;
    return 0;
}

class ZMarkTextureObjGroup : public CBaseEvent<ZGROUP>
{
public:
    virtual void Init(ZGROUP*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_MarkTextureObjGroup_ClassInfo(
    "ZGROUP_MarkTextureObjGroup", sizeof(ZMarkTextureObjGroup), 0, "MarkTextureObjGroup", "ZGROUP",
    0, EventType::Init | EventType::End | RoutCase::InitWhenInactive,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZMarkTextureObjGroup>::AllocOne);

void ZMarkTextureObjGroup::Init(ZGROUP*, DBREAD&)
{
    SetSceneGeomRef("rMarkGroup", m_geom);
}

class ZHideGroupObjects : public CBaseEvent<ZGROUP>
{
public:
    virtual void Init(ZGROUP*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_HideGroupObjects_ClassInfo(
    "ZGROUP_HideGroupObjects", sizeof(ZHideGroupObjects), 0, "HideGroupObjects", "ZGROUP",
    0, EventType::Init | EventType::End | RoutCase::InitWhenInactive,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZHideGroupObjects>::AllocOne);

void ZHideGroupObjects::Init(ZGROUP* group, DBREAD&)
{
    for (const ZBaseGeom* geom = group->m_pBaseGeom; geom; group->RecurGetNext(&geom))
        const_cast<ZBaseGeom*>(geom)->Hide(true);
}

#pragma pack(push, 1)
class ZFollowGeom : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void FrameUpdate();
    bool GetValues(DBREAD&);
    virtual bool Load(ZLoadGame*);
    virtual bool Save(ZSaveGame*);

    unsigned int m_target;
    float m_position[3];
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_FollowGeom_ClassInfo(
    "ZGEOM_FollowGeom", sizeof(ZFollowGeom), 0, "FollowGeom", "ZGEOM",
    0, EventType::Init | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZFollowGeom>::AllocOne);

void ZFollowGeom::Init(ZGEOM*, DBREAD& input)
{
    GetValues(input);
    vcpy(m_position, m_geom->m_pBaseGeom->Pos());
}

void ZFollowGeom::FrameUpdate()
{
    float origin[3], center[3], direction[3], matrix[9];
    vset(origin, 0.0f, 0.0f, 0.0f);
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_target);
    if (target)
    {
        CenterInRoot(center, target);
        m_geom->GetRootPoint(origin);
        vsub(direction, center, m_position);
        createmat(matrix, direction, 0);
        m_geom->SetRootTM(matrix, direction);
    }
}

bool ZFollowGeom::GetValues(DBREAD& input)
{
    m_target = input;
    return true;
}

bool ZFollowGeom::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    GetValues(*GetInput());
    *game >> m_position;
    return true;
}

bool ZFollowGeom::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_position;
    return true;
}

#pragma pack(push, 1)
class ZFollowShape : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void End();
    bool GetValues(DBREAD&);
    virtual bool Load(ZLoadGame*);
    virtual bool Save(ZSaveGame*);
    virtual void FrameUpdate();

    void Finish(ZSHAPE* shape)
    {
        if (m_deleteShape)
            delete shape;
        if (m_deleteOwner)
            delete m_geom;
        Deactivate(EventType::FrameUpdate, false);
    }

    enum { Forward, PingPong, Reverse };

    float m_duration;
    TIMETYPE m_started;
    float m_delay;
    REF m_shape;
    bool m_deleteOwner;
    bool m_deleteShape;
    int m_remaining;
    int m_count;
    int m_mode;
    bool m_repeat;
    int m_forward;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_FollowShape_ClassInfo(
    "ZGEOM_FollowShape", sizeof(ZFollowShape), 0, "FollowShape", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZFollowShape>::AllocOne);

void ZFollowShape::Init(ZGEOM*, DBREAD& input)
{
    GetValues(input);
    m_started = g_pSysInterface->m_frameTime;
    float matrix[9], position[3];
    m_geom->GetRootTM(matrix, position);
    g_pSysInterface->m_engine->m_pRoot->AttachGeom(m_geom->m_pBaseGeom, false, true);
    m_geom->SetRootTM(matrix, position);
    m_forward = 1;
    m_remaining = m_count;
    if (m_remaining == 1)
        m_repeat = false;
    else
        m_repeat = true;
}

void ZFollowShape::End()
{
}

bool ZFollowShape::GetValues(DBREAD& input)
{
    m_shape = input;
    m_duration = input;
    m_delay = input;
    m_deleteOwner = static_cast<int>(input) != 0;
    m_deleteShape = static_cast<int>(input) != 0;
    m_count = input;
    m_mode = input;
    return true;
}

bool ZFollowShape::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    GetValues(*GetInput());
    *game >> m_remaining;
    *game >> m_repeat;
    *game >> m_forward;
    *game >> m_started;
    return true;
}

bool ZFollowShape::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_remaining;
    *game << m_repeat;
    *game << m_forward;
    *game << m_started;
    return true;
}

void ZFollowShape::FrameUpdate()
{
    ZSHAPE* shape = static_cast<ZSHAPE*>(g_pSysInterface->m_engine->GeomRefToPtr(m_shape));
    if (!shape)
    {
        Remove();
        return;
    }
    if ((g_pSysInterface->m_frameTime - m_started).secs < TIMETYPE(m_delay).secs)
        return;

    bool completed = false;
    float progress;
    switch (m_mode)
    {
    case Forward:
        progress = (1.0f / m_duration *
            (g_pSysInterface->m_frameTime - (m_started + m_delay))).secs * (1.0f / 1024.0f);
        if (m_repeat)
        {
            if (progress > 1.0f)
            {
                m_started = g_pSysInterface->m_frameTime;
                m_delay = 0.0f;
                completed = true;
            }
        }
        else if (progress > 1.0f)
        {
            Finish(shape);
            return;
        }
        break;
    case PingPong:
        if (m_forward == 1)
        {
            progress = (1.0f / m_duration *
                (g_pSysInterface->m_frameTime - (m_started + m_delay))).secs * (1.0f / 1024.0f);
            if (progress > 1.0f)
            {
                m_started = g_pSysInterface->m_frameTime;
                m_delay = 0.0f;
                m_forward = 0;
            }
        }
        else
        {
            // Both reverse paths expand the fixed-point addition.
            progress = (TIMETYPE(1) - 1.0f / m_duration *
                (g_pSysInterface->m_frameTime - (m_started + TIMETYPE(m_delay)))).secs * (1.0f / 1024.0f);
            if (m_repeat)
            {
                if (progress < 0.0f)
                {
                    m_started = g_pSysInterface->m_frameTime;
                    m_forward = 1;
                    m_delay = 0.0f;
                    completed = true;
                }
            }
            else if (progress < 0.0f)
            {
                Finish(shape);
                return;
            }
        }
        break;
    case Reverse:
        // VC6 expands the fixed-point product in the reverse-only mode.
        progress = (TIMETYPE(1) - MultiplyTime(TIMETYPE(1.0f / m_duration),
            (g_pSysInterface->m_frameTime - (m_started + TIMETYPE(m_delay))))).secs * (1.0f / 1024.0f);
        if (m_repeat)
        {
            if (progress < 0.0f)
            {
                m_started = g_pSysInterface->m_frameTime;
                m_delay = 0.0f;
                completed = true;
            }
        }
        else if (progress < 0.0f)
        {
            Finish(shape);
            return;
        }
        break;
    }

    float matrix[9], position[3];
    mreset(matrix);
    shape->GetSplinePos(position, progress);
    shape->GetRootPoint(position);
    m_geom->SetRootTM(matrix, position);
    if (completed && m_remaining > 1)
    {
        --m_remaining;
        if (m_remaining == 1)
            m_repeat = false;
    }
}
