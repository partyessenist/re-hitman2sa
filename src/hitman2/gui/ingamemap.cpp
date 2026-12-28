#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\ingamemap.cpp"

#include "hitman2/gui/ingamemap.h"
#include "engine/system/uprintf.h"
#include "engine/system/module_debug.h"
#include "engine/zwindows/zbutton.h"
#include "engine/geomsbase/cameracommand.h"
#include "engine/geomsbase/zprimitive.h"
#include "engine/zwindows/winsys.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zwindows/osdsound_inline.h"
#include "engine/zstdlib/ccom.h"
#include "hitman2/gui/menu_osd_inline.h"
#include "engine/enginedata/sceneobject_inline.h"
#include "hitman2/characters/difficulty.h"
#include "engine/system/actions.h"
#include "engine/system/sysinput.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/geomsbase/zroom.h"
#include "hitman2/gui/display_inline.h"
#include "engine/zstdlib/zmath.h"
#include "hitman2/gui/menu_sound_inline.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomcenter.h"
#include "engine/zwindows/zcontrol.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/dblk.h"
#include "engine/classinfo.h"
#include "hitman2/characters/hitmanground.h"
#include "hitman2/camera/hm2nightvisioncamera.h"
#include "engine/geomsbase/zcamera_render_inline.h"
#include <string.h>

#include "engine/system/actionmapdefinition.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

class CHM2MapRasterScaler : public ZSTDOBJ
{
public:
    CHM2MapRasterScaler(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual void CopyDataBlock(DBLK*);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
};

// SLUS global. Windows type and placement are inferred from storage order.
int Link_IngameMap = 0;

__declspec(dllexport) ZGEOMCLASSINFO CHM2MapRasterScaler_ClassInfo("CHM2MapRasterScaler", sizeof(CHM2MapRasterScaler), "ZSTDOBJ", 0x200431,
    0, 0, ZGEOMAllocator<CHM2MapRasterScaler>::AllocOne);

CHM2MapRasterScaler::CHM2MapRasterScaler(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* geom)
    : ZSTDOBJ(info, name, geom)
{
}

void CHM2MapRasterScaler::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    block->NextBlock();
}

void CHM2MapRasterScaler::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    ZSTDOBJ::Draw(render, camera, matrix, position);
}

SInputActionDefinition ZActionMapActionsIngameMap[] = {
    {"MapLegend", ActionActivation::Tap, "GC_CIRCLE", "0", 0, 0, 0},
    {"MapSelect", ActionActivation::Tap, "GC_SQUARE", "0", 0, 0, 0},
    {"MapCameraLeft", ActionActivation::None, 0, 0, 0, 0, 0},
    {"MapCameraRight", ActionActivation::None, 0, 0, 0, 0, 0},
    {"MapCameraUp", ActionActivation::None, 0, 0, 0, 0, 0},
    {"MapCameraDown", ActionActivation::None, 0, 0, 0, 0, 0},
    {"MapMoveUp", ActionActivation::Hold, "K_W", "0", 0, 0, 0},
    {"MapMoveDown", ActionActivation::Hold, "K_S", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(IngameMap, false)

// IDs from the map's own command switch. The group buttons occupy 101-111.
namespace MapCommand
{
    enum { Select = 1, Legend = 2, Close = 4, FirstGroup = 101 };
}

#pragma pack(push, 1)
class CMapObject : public CBaseEvent<ZGEOM>
{
    static unsigned short s_msgShowIcon;

public:
    virtual void Init(ZGEOM*, DBREAD& input)
    {
        m_iconName = input;
        m_show = (unsigned int)input != 0;
        s_msgShowIcon = REH2_REGISTER_MESSAGE("ShowMapIcon", 118);
    }

    virtual void Init2()
    {
        if (m_show)
            Show(true);
        if (m_geom->IsDerivedFrom(ZBoxPrimitive::TypeID))
            m_geom->Hide(true);
    }

    virtual int Command(unsigned short message, void* data)
    {
        if (message == s_msgShowIcon)
            Show(data != 0);
        return 0;
    }

    virtual bool Save(ZSaveGame* save)
    {
        ZEventBase::Save(save);
        *save << m_show;
        return true;
    }

    virtual bool Load(ZLoadGame* load)
    {
        ZEventBase::Load(load);
        Init(m_geom, *GetInput());
        *load >> m_show;
        return true;
    }

    virtual void Load2() { Init2(); }

    void Show(bool show)
    {
        int difficulty = Difficulty::Get();
        if (difficulty > Difficulty::Medium && (!stricmp(m_iconName, "icon_enemy") ||
            !stricmp(m_iconName, "icon_innocent") || !stricmp(m_iconName, "icon_police")))
            show = false;
        CIngameMap* map = GetIngameMap();
        if (map)
        {
            if (show)
            {
                m_show = true;
                map->AddIcon(ConvPtr(this));
            }
            else
            {
                m_show = false;
                map->RemoveIcon(ConvPtr(this));
            }
        }
    }

    char* m_iconName;
    bool m_show;
};
#pragma pack(pop)

unsigned short CMapObject::s_msgShowIcon;

void CMapIconDraw::ClassInit()
{
    ZSTDOBJ::ClassInit();
    float matrix[9], position[3];
    mreset(matrix);
    position[0] = position[1] = position[2] = 0.0f;
    SetRootTM(matrix, position);
}

void CMapIconDraw::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    block->NextBlock();
}

bool CMapIconDraw::Save(ZSaveGame* save)
{
    if (!ZSTDOBJ::Save(save))
        return false;
    save->Add(&m_icons, sizeof(m_icons));
    return true;
}

bool CMapIconDraw::Load(ZLoadGame* load)
{
    if (!ZSTDOBJ::Load(load))
        return false;
    load->Get(&m_icons, sizeof(m_icons));
    return true;
}

void CMapIconDraw::CalcCenSize()
{
    float value[3];
    value[0] = value[1] = value[2] = 0.0f;
    m_pBaseGeom->SetCen(value);
    vset(value, 100000.0f, 100000.0f, 100000.0f);
    m_pBaseGeom->SetSize(value);
    // Windows sums Y and Z first. SLUS calls vlen here.
    m_pBaseGeom->SetRadius(sqrt(value[0] * value[0] + (value[1] * value[1] + value[2] * value[2])));
}

void CMapIconDraw::AddIcon(REF iconRef, REF targetRef)
{
    SIcon entry;
    entry.targetRef = targetRef;
    entry.iconRef = iconRef;
    m_icons.Add(entry);
}

static inline void ScaleMapIconAxes(float* mat, const float& scale)
{
    vsetlen(mat + 6, -scale);
    vsetlen(mat + 3, scale);
    vsetlen(mat, -scale);
}

void CMapIconDraw::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    float rootMatrix[9], rootPos[3];
    mcpy(rootMatrix, matrix);
    vcpy(rootPos, position);
    GetRootMatPos(rootMatrix, rootPos);
    for (unsigned int i = 0; i < m_icons.count; ++i)
    {
        ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_icons.entries[i].targetRef);
        ZGEOM* icon = g_pSysInterface->m_engine->GeomRefToPtr(m_icons.entries[i].iconRef);
        float mat[9], pos[3];
        target->GetRootTM(mat, pos);
        pos[1] = 200.0f;
        camera->GetLocalMatPos(mat, pos);
        ScaleMapIconAxes(mat, m_scale);
        icon->Draw(render, camera, mat, pos);
    }
}

__declspec(dllexport) ZGEOMCLASSINFO CMapIconDraw_ClassInfo("CMapIconDraw", sizeof(CMapIconDraw), "ZSTDOBJ", 0x200430,
    0, 0, ZGEOMAllocator<CMapIconDraw>::AllocOne);

#pragma pack(push, 1)
class CMapGroup : public CBaseEvent<ZGROUP>
{
public:
    virtual void Load2()
    {
        Init2();
        GetIngameMap()->ReassignCurrentMapAfterLoad();
    }

    virtual void Init2()
    {
        CIngameMap* map = GetIngameMap();
        DBREAD* input = GetInput();
        char* name = *input;
        if (!strlen(name))
            REH2_UPRINTF("WARNING: No name defined for CMapGroup %s", (char*)m_geom->CalcTotalName(true));
        REF worldRef = *input;
        if (map)
            map->AddMapGroup(g_pSysInterface->m_engine->GeomPtrToRef(m_geom), name, worldRef);
        m_geom->Hide(true);
    }
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_MapObject_ClassInfo(
    "ZGEOM_MapObject", sizeof(CMapObject), 0, "MapObject", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMapObject>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_MapGroup_ClassInfo(
    "ZGROUP_MapGroup", sizeof(CMapGroup), 0, "MapGroup", "ZGROUP",
    0, EventType::Init | EventType::Init2 | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMapGroup>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_IngameMap_ClassInfo(
    "ZWINDOW_IngameMap", sizeof(CIngameMap), 0, "IngameMap", "ZWINDOW",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CIngameMap>::AllocOne);

static const float mapCameraScale = 8.0f;

// Windows has ten pairs. The PS2 array has another ten zero pairs.
// Positive edges measure from the left or top, negative ones from the right or bottom.
static const int aRectangles[][2] = {
    {800, 47}, {207, 80}, {25, 600}, {122, -72}, {800, -51},
    {-25, 600}, {-100, -70}, {-71, -174}, {-94, 76}, {324, 222}
};

// Both mouse zoom paths use the same Windows constant after aRectangles.
static const float mapCursorScale = 1.0f / 520.0f;

bool __fastcall CIngameMap::IsOutsideFrame(float x, float y, bool legend)
{
    x *= 800.0f / g_pSysInterface->m_displayWidth;
    y *= 600.0f / g_pSysInterface->m_displayHeight;
    for (int i = legend ? 9 : 8; i >= 0; --i)
    {
        int edge = aRectangles[i][0];
        if (edge > 0 ? x > edge : x < 800 + edge)
            continue;
        edge = aRectangles[i][1];
        if (edge > 0 ? y > edge : y < 600 + edge)
            continue;
        return true;
    }
    return false;
}

CIngameMap::CIngameMap()
    // Four payload words are reserved, but only three follow the key in SMapGroup.
    : m_groups(8, 4), m_current(0)
{
    m_savedMaxFrameInterval = 0;
    m_soundSet = 0;
    m_cursor = 0;
    m_enter = 0;
    m_exit = 0;
    m_zoom = 0;
    m_sound = 0;
    m_time = TIMETYPE();
    m_mapFlags.playZoomSound = true;
    m_mapObjectRefs.Clear();
    m_displayCount = 0;
    m_mapFlags.overview = false;
    m_savedDisplay = 0;
    m_savedWorld = 0;
    m_view.zoomDistance = 8000.0f;
}

void CIngameMap::Init(ZWINDOW*, DBREAD& input)
{
    ReadInput(input);
    InitSoundIdx();
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapIngameMapInstance, "IngameMap", 0);
}

void CIngameMap::End()
{
    g_pSysInterface->m_actions->RemoveActionMap("IngameMap");
}

void CIngameMap::InitSoundIdx()
{
    if (g_pSysInterface->m_sound)
    {
        InitOSDSounds(m_soundSet, m_cursor, m_enter, m_exit);
        m_zoom = FindSoundSetMember(m_soundSet, "OSD_Zoom");
    }
}

static inline CMapIconDraw* GetMapIconDraw()
{
    REF ref = ReadSceneCom("rmapicondraw");
    return static_cast<CMapIconDraw*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

void CIngameMap::Init2()
{
    m_view.offsetY = m_view.offsetX = 0.0f;
    if (!g_pSysInterface->m_engine->IsLoading())
    {
        ExcludeCameraRootFromParent(m_input.backgroundRoot);
        ExcludeCameraRootFromParent(m_input.overlayRoot);
        HideAll();
        InitMapButtons();
        g_pSysInterface->m_engine->GeomRefToPtr(m_input.zoomBox)->Hide(true);
        m_view.scaleY = m_view.scaleX = 1.0f;
        ScaleSubs();
    }
    else
    {
        ModuleDebugBreak();
    }
    m_iconDraw = GetMapIconDraw();
    float matrix[9], position[3];
    position[0] = position[1] = position[2] = 0.0f;
    mreset(matrix);
    m_iconDraw->SetMatPos(matrix, position);
}

void CIngameMap::ScaleSubs()
{
    float oldX = m_view.scaleX;
    float oldY = m_view.scaleY;
    m_view.scaleX = g_pSysInterface->m_displayWidth * (1.0f / 640.0f);
    m_view.scaleY = g_pSysInterface->m_displayHeight * (1.0f / 448.0f);
    float factorX = m_view.scaleX / oldX;
    float factorY = m_view.scaleY / oldY;
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZWINGROUP::TypeID))
        {
            float position[3];
            geom->GetPos(position);
            position[0] = float_floor(position[0] * factorX);
            position[1] = float_floor(position[1] * factorY);
            const_cast<ZBaseGeom*>(geom)->SetPos(position);
        }
    }
}

static inline void swapValue(float& a, float& b)
{
    float tmp = a;
    a = b;
    b = tmp;
}

static inline SMapGroup* MapGroupEntry(REF* key)
{
    return reinterpret_cast<SMapGroup*>(key);
}

void CIngameMap::InitZoomPanLimits()
{
    float minimum[3] = {1.0e38f, 1.0e38f, 1.0e38f};
    float maximum[3] = {-1.0e38f, -1.0e38f, -1.0e38f};
    REFTAB* groups = &m_groups;
    if (groups)
    {
        RefRun run;
        REH2_FOR_EACH_REF_PTR(groups, run, key)
        {
            SMapGroup* group = MapGroupEntry(key);
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(group->displayGroup);
            if (!geom)
            {
                groups->RunDelRef(&run);
                continue;
            }

            float matrix[9], center[3], size[3], high[3], low[3];
            geom->m_pBaseGeom->GetMat(matrix);
            geom->SetMat(matrix);
            REH2_READ_GEOM_BOX(geom->m_pBaseGeom, center, size);
            geom->GetRootPoint(center);
            geom->GetRootVect(size);
            vadd(high, center, size);
            vsub(low, center, size);
            vmax(maximum, high);
            vmin(minimum, low);
        }
    }

    float width = maximum[0] - minimum[0];
    float height = maximum[2] - minimum[2];
    m_view.minimum[0] = minimum[0];
    m_view.minimum[2] = minimum[2];
    m_view.minimum[1] = 2000.0f;
    m_view.maximum[0] = minimum[0] + width;
    m_view.maximum[2] = minimum[2] + height;
    m_view.maximum[1] = width;
    if (height > m_view.maximum[1])
        m_view.maximum[1] = height;
    if (width > m_view.maximum[1])
        m_view.maximum[1] = width;
    if (8000.0f > m_view.maximum[1])
        m_view.maximum[1] = 8000.0f;
    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(m_input.mapCamera));
    camera->SetFar(mapCameraScale * m_view.maximum[1] * 4.0f);
}

void CIngameMap::PlaySound(int wave)
{
    if (MenuSoundReady(m_time))
    {
        if (m_sound)
        {
            DeleteSoundObject(m_sound);
            m_sound = 0;
        }
        m_time = g_pSysInterface->m_actTime;
        m_sound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
    }
}

void CIngameMap::HideAll()
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_input.zoomCursor);
    if (geom)
        geom->Hide(true);
    geom = g_pSysInterface->m_engine->GeomRefToPtr(m_input.panCursor);
    if (geom)
        geom->Hide(true);
    geom = g_pSysInterface->m_engine->GeomRefToPtr(m_input.zoomBox);
    if (geom)
    {
        geom->Hide(true);
        geom->m_pBaseGeom->GetMat(m_view.matrix);
    }
    else
        mreset(m_view.matrix);
    // The PS2 branch at 0x1de72c also tests the same pointer again.
    if (geom)
        m_geom->Hide(true);
    geom = g_pSysInterface->m_engine->GeomRefToPtr(m_input.mapFrame2);
    if (geom)
        geom->Hide(true);
    geom = g_pSysInterface->m_engine->GeomRefToPtr(m_input.legendFrame2);
    if (geom)
        geom->Hide(true);
    REFTAB* groups = &m_groups;
    RefRun run;
    if (groups)
    {
        REH2_FOR_EACH_REF_PTR(groups, run, key)
        {
            SMapGroup* group = MapGroupEntry(key);
            geom = g_pSysInterface->m_engine->GeomRefToPtr(group->displayGroup);
            if (!geom)
                groups->RunDelRef(&run);
            else
                geom->Hide(true);
        }
    }
    RefRun buttonRun;
    REFTAB* buttons = &m_input.buttons;
    if (buttons)
    {
        REH2_FOR_EACH_REF_PTR(buttons, buttonRun, ref)
            g_pSysInterface->m_engine->GeomRefToPtr(*ref)->Hide(true);
    }
}

void CIngameMap::ReadInput(DBREAD& input)
{
    m_input.referenceCamera = (REF)input;
    m_input.backgroundCamera = (REF)input;
    m_input.mapCamera = (REF)input;
    m_input.overlayCamera = (REF)input;
    m_input.zoomCursor = (REF)input;
    m_input.panCursor = (REF)input;
    m_input.backgroundRoot = (REF)input;
    m_input.overlayRoot = (REF)input;
    m_input.zoomBox = (REF)input;
    m_input.iconRoot = (REF)input;
    m_input.mapFrame1 = (REF)input;
    m_input.mapFrame2 = (REF)input;
    m_input.legendFrame1 = (REF)input;
    m_input.legendFrame2 = (REF)input;
    input.GetRefTab(&m_input.buttons);
    // Both discarded references are null in the Windows and PS2 scenes.
    (void)(REF)input;
    m_input.legendControl = (REF)input;
    m_input.legend.displayGroup = (REF)input;
    m_input.legend.worldGroup = 0;
    m_input.legend.index = -1;
    m_input.legend.name = "AllLevels/Interface/Map/Legend";
    (void)(REF)input;
    m_input.mapNameButton = (REF)input;
    m_reference = 0;
    SetSceneObjectRef("rIngameMap", this);
    m_mapFlags.open = false;
    m_displayCount = 0;
}

bool CIngameMap::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    save->Add(&m_view, sizeof(m_view));
    save->Add(&m_mapFlags, sizeof(m_mapFlags));
    *save << m_sound;
    *save << m_time;
    *save << m_savedMaxFrameInterval;
    if (m_current)
    {
        *save << m_current->displayGroup;
        *save << m_current->worldGroup;
    }
    else
    {
        *save << 0;
        *save << 0;
    }
    return true;
}

bool CIngameMap::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ReadInput(*GetInput());
    InitSoundIdx();
    load->Get(&m_view, sizeof(m_view));
    load->Get(&m_mapFlags, sizeof(m_mapFlags));
    *load >> m_sound;
    *load >> m_time;
    *load >> m_savedMaxFrameInterval;
    *load >> m_savedDisplay;
    *load >> m_savedWorld;
    m_iconDraw = GetMapIconDraw();
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapIngameMapInstance, "IngameMap", 0);
    return true;
}

void CIngameMap::ReassignCurrentMapAfterLoad()
{
    if (m_savedDisplay && m_savedWorld)
    {
        REFTAB* groups = &m_groups;
        if (groups)
        {
            RefRun run;
            REH2_FOR_EACH_REF_PTR(groups, run, key)
            {
                SMapGroup* group = MapGroupEntry(key);
                if (group->displayGroup == m_savedDisplay && group->worldGroup == m_savedWorld)
                {
                    SetCurrentMap(group, false);
                    m_savedDisplay = m_savedWorld = 0;
                    return;
                }
            }
        }
    }
}

void CIngameMap::Load2()
{
    m_view.offsetY = m_view.offsetX = 0.0f;
}

void CIngameMap::Load3()
{
    ScaleSubs();
}

static inline void MapPointerOffset(CIngameMap* map, const float* mouse)
{
    map->m_view.offsetX = (mouse[0] / g_pSysInterface->m_displayWidth - 0.5f) * 640.0f;
    map->m_view.offsetY = (mouse[1] / g_pSysInterface->m_displayHeight - 0.5f) * -480.0f;
}

static inline void HideMapPointers(CIngameMap* map)
{
    map->GetSystem()->SetShowMouse(false);
    ZGEOM* pan = g_pSysInterface->m_engine->GeomRefToPtr(map->m_input.panCursor);
    ZGEOM* zoom = g_pSysInterface->m_engine->GeomRefToPtr(map->m_input.zoomCursor);
    pan->Hide(true);
    zoom->Hide(true);
}

static inline void SetZoomBoxTransform(CIngameMap* map, ZGEOM* root, float* matrix, const float* position)
{
    float scale = (map->m_view.scaleTo - map->m_view.scaleFrom) * map->m_view.zoomProgress + map->m_view.scaleFrom;
    mcpy(matrix, map->m_view.matrix);
    vsetlen(matrix + 6, scale);
    vsetlen(matrix + 3, scale);
    vsetlen(matrix, scale);
    root->SetMatPos(matrix, position);
}

void CIngameMap::FrameUpdate()
{
    if (g_pSysInterface->m_actions->CheckAction("Menu", 0))
    {
        GetSystem()->PopWindow();
        return;
    }
    unsigned int hitman = ReadSceneCom("HitmanGround");
    ZGEOM* player = g_pSysInterface->m_engine->GeomRefToPtr(hitman);
    if (player && player->IsDerivedFrom(ZHITMAN2::TypeID) && g_pSysInterface->m_enableP5 &&
        static_cast<ZHITMAN2*>(player)->m_useP5)
    {
        HideMapPointers(this);
        P5InputData* glove = g_pSysInput->GetP5Input();
        if (!m_mapFlags.overview && !glove->clutch)
        {
            float dx = glove->delta[0], dz = glove->delta[1];
            float step = m_view.zoomDistance * 0.025f;
            float x = dx * step * -0.05f;
            float z = dz * step * 0.05f;
            UpdateMapPosition(m_view.x + x, m_view.z + z, m_view.zoomDistance, true);
            m_view.zoomProgress = 0.99999f;
            if (g_pSysInterface->m_actions->CheckAction("MapLegend", 0))
                OnCommand(MapCommand::Legend);
        }
        if (g_pSysInterface->m_actions->CheckAction("MapMoveUp", 0))
        {
            m_view.zoomDistance *= 2.0f;
            UpdateMapPosition(m_view.x, m_view.z, m_view.zoomDistance, true);
        }
        else if (g_pSysInterface->m_actions->CheckAction("MapMoveDown", 0))
        {
            m_view.zoomDistance *= 0.5f;
            UpdateMapPosition(m_view.x, m_view.z, m_view.zoomDistance, true);
        }
    }
    else if (g_pSysInterface->m_useGameController)
    {
        HideMapPointers(this);
        if (!m_mapFlags.overview)
        {
            float step = m_view.zoomDistance * 0.025f;
            float z = (g_pSysInterface->m_actions->CheckActionAnalog("MapCameraUp", 0) -
                g_pSysInterface->m_actions->CheckActionAnalog("MapCameraDown", 0)) * step;
            float x = (g_pSysInterface->m_actions->CheckActionAnalog("MapCameraRight", 0) -
                g_pSysInterface->m_actions->CheckActionAnalog("MapCameraLeft", 0)) * step;
            float zoom = (g_pSysInterface->m_actions->CheckActionAnalog("MapMoveUp", 0) -
                g_pSysInterface->m_actions->CheckActionAnalog("MapMoveDown", 0)) * step;
            UpdateMapPosition(m_view.x + x, m_view.z + z, m_view.zoomDistance - zoom, true);
            m_view.zoomProgress = 0.99999f;
        }
        if (g_pSysInterface->m_actions->CheckAction("MapLegend", 0))
            OnCommand(MapCommand::Legend);
        else if (g_pSysInterface->m_actions->CheckAction("MapSelect", 0))
            OnCommand(MapCommand::Select);
    }
    else
    {
        float mouse[2];
        GetSystem()->GetMousePos(mouse);
        REF pan = m_input.panCursor;
        REF zoom = m_input.zoomCursor;
        ZGEOM* pointer = g_pSysInterface->m_engine->GeomRefToPtr(pan);
        g_pSysInterface->m_engine->GeomRefToPtr(zoom)->Hide(true);
        ZGEOM* cursor = g_pSysInterface->m_engine->GeomRefToPtr(GetSystem()->GetMouseGeom());
        if (m_mapFlags.dragging)
        {
            float previous[2] = {m_view.offsetX, m_view.offsetY};
            if (v2dist(&m_view.dragX, &m_view.offsetX) > 1.0f)
            {
                if (!m_mapFlags.moved)
                    g_pSysInterface->m_engine->GeomRefToPtr(m_input.zoomBox)->Hide(true);
                m_mapFlags.moved = true;
                MapPointerOffset(this, mouse);
                float x = (m_view.offsetX - previous[0]) * m_view.zoomDistance * (-1.0f / 420.0f);
                float z = (m_view.offsetY - previous[1]) * m_view.zoomDistance * (-1.0f / 420.0f);
                UpdateMapPosition(m_view.x + x, m_view.z + z, m_view.zoomDistance, true);
            }
        }
        GetSystem()->SetShowMouse(true);
        if (!m_mapFlags.overview &&
            (m_mapFlags.moved || !IsOutsideFrame(mouse[0], mouse[1], m_mapFlags.selecting)))
        {
            GetSystem()->SetShowMouse(true);
            pointer->Hide(false);
            cursor->Hide(true);
            float position[3];
            pointer->m_pBaseGeom->GetPos(position);
            position[2] = 0.0f;
            MapPointerOffset(this, mouse);
            position[0] = m_view.offsetX;
            position[1] = m_view.offsetY;
            pointer->SetPos(position);
            m_mapFlags.open = true;
        }
        else
        {
            GetSystem()->SetShowMouse(true);
            cursor->Hide(false);
            pointer->Hide(true);
            m_mapFlags.open = false;
        }
    }

    float height = mapCameraScale * m_view.zoomDistance;
    if (m_view.zoomProgress != 1.0f)
    {
        if (m_mapFlags.playZoomSound)
        {
            PlaySound(m_zoom);
            m_mapFlags.playZoomSound = false;
        }
        ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(m_input.mapCamera);
        float matrix[9], position[3], current[3], target[3];
        camera->GetRootTM(matrix, current);
        vset(target, m_view.x, height, m_view.z);
        m_view.zoomProgress += g_pSysInterface->m_displayDelta * 3.0f;
        if (m_view.zoomProgress > 1.0f || vdist(current, target) < 1.0f)
        {
            m_mapFlags.playZoomSound = !g_pSysInterface->m_useGameController;
            m_view.zoomProgress = 1.0f;
            g_pSysInterface->m_engine->GeomRefToPtr(m_input.zoomBox)->Hide(true);
        }
        vpul(position, m_view.cameraPoint, target, m_view.zoomProgress);
        height = position[1];
        camera->SetRootTM(matrix, position);
        if (m_reference)
            g_pSysInterface->m_engine->GeomRefToPtr(m_input.referenceCamera)->SetRootTM(matrix, position);

        vset(target, 0.0f, 0.0f, 0.0f);
        vpul(position, m_view.rootPosition, target, m_view.zoomProgress);
        ZGEOM* root = g_pSysInterface->m_engine->GeomRefToPtr(m_input.zoomBox);
        root->m_pBaseGeom->GetMat(matrix);
        SetZoomBoxTransform(this, root, matrix, position);
    }
    float scale = SignedPower(height, 0.65f) * (1.0f / 12.0f);
    UpdateIconPositions(scale / mapCameraScale);
}

SMapGroup* CIngameMap::GetDefaultMap()
{
    static const char* szDefaultMaps[] =
    {
        "C2-1/IngameMap/Subway_Platform",
        "C2-3/IngameMap/StreetLevel",
        "C2-3/IngameMap/Sewer",
        "C2-4/IngameMap/Street_01",
        "C3-1/IngameMap/Outside",
        "C3-2a/IngameMap/Snowscape",
        "C3-2b/IngameMap/C3-2b_Outside",
        "C3-3/IngameMap/C3-3_Wings",
        "C4-1/IngameMap/GroundFloor",
        "C5-1/IngameMap/Outside",
        "C5-3/IngameMap/Outside",
        "C6-2/IngameMap/TempleGarden",
        "C6-3/IngameMap/C6-3_Hospital_Island",
        "C7-1/IngameMap/Subway_Platform",
        "C8-1/IngameMap/Outside"
    };

    REFTAB* groups = &m_groups;
    if (groups)
    {
        RefRun run;
        REH2_FOR_EACH_REF_PTR(groups, run, key)
        {
            SMapGroup* group = MapGroupEntry(key);
            for (unsigned int i = 0; i < sizeof(szDefaultMaps) / sizeof(*szDefaultMaps); ++i)
                if (!stricmp(group->name, szDefaultMaps[i]))
                    return group;
        }
    }
    return MapGroupEntry(groups->GetRefPtrNr(0));
}

static inline ZCAMERA* AddMapCamera(const unsigned int& ref)
{
    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    AddRenderCamera(g_pSysInterface->m_currentRender, camera);
    return camera;
}

bool CIngameMap::OnWindowOpen(unsigned int sender, bool opening)
{
    if (opening)
    {
        unsigned int cui = ReadSceneCom("CUI");
        m_geom->SendCommand(cui, REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 984), (void*)"");
        m_savedMaxFrameInterval = g_pSysInterface->m_currentRender->SetMaxFrameInterval(1);
        m_view.savedMouseDelta[0] = g_pSysInterface->m_mousePosition[0];
        m_view.savedMouseDelta[1] = g_pSysInterface->m_mousePosition[1];
        ZCAMERA* camera = GetSystem()->GetCamera();
        if (camera)
            camera->ActivateCam();
        InitZoomPanLimits();
        m_mapFlags.selecting = false;
        unsigned int hitmanRef = ReadSceneCom("HitmanGround");
        ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(hitmanRef));
        if (hitman)
        {
            if (!hitman->IsSneaking())
                hitman->m_forceCrouch = true;
            hitman->DisableControls();
            g_pSysInterface->m_actions->DeActivateMap("HitmanControl");
            ZGEOM* parent = hitman->Parent();
            SMapGroup* group = FindMapGroup(parent);
            if (group)
            {
                g_pSysInterface->m_engine->GeomRefToPtr(group->displayGroup);
                SetCurrentMap(group, false);
            }
            else
            {
                SMapGroup* first = MapGroupEntry(m_groups.GetRefPtrNr(0));
                SetCurrentMap(first, false);
            }
        }
        else
        {
            SMapGroup* first = GetDefaultMap();
            SetCurrentMap(first, false);
        }

        m_mapFlags.savedOverlayView = g_pSysInterface->m_currentRender->m_overlayView;
        g_pSysInterface->m_currentRender->m_overlayView = true;
        REF osd = ReadSceneCom("rOSD");
        SetMenuCUIDisabled(m_geom, osd, true, 1036);
        bool hide = true;
        SetMenuOSDHidden(m_geom, osd, hide, 1038);
        m_view.zoomProgress = 0.1f;
        g_pSysInterface->m_actions->DeActivateMap("GeneralActions");
        GetSystem()->SetShowMouse(true);

        camera = AddMapCamera(m_input.backgroundCamera);
        ExcludeCameraRootFromParent(m_input.backgroundRoot);
        camera->SetCameraRoot(m_input.backgroundRoot);
        camera->ActivateCam();
        camera->m_flags &= ~ZCAMERA::SkipClear;
        camera->m_flags |= ZCAMERA::SkipPlaneCulling;
        camera->m_clearMode = ZCAMERA::ClearScene;
        if (m_reference)
        {
            camera = AddMapCamera(m_input.referenceCamera);
            camera->SetCameraRoot(m_reference);
            camera->ActivateCam();
            camera->m_flags &= ~ZCAMERA::SkipClear;
            camera->m_clearMode = ZCAMERA::PreserveColor;
        }
        camera = AddMapCamera(m_input.mapCamera);
        camera->ActivateCam();
        camera->m_flags &= ~ZCAMERA::SkipClear;
        camera->m_clearMode = ZCAMERA::PreserveColor;
        camera->SetFOV(90.0f / mapCameraScale);
        camera->SetNear(100.0f);
        m_view.zoomProgress = 0.99999f;

        camera = AddMapCamera(m_input.overlayCamera);
        camera->SetCameraRoot(m_input.overlayRoot);
        camera->ActivateCam();
        camera->m_flags |= ZCAMERA::SkipClear;
        ZCAMERA* main = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(
            ReadSceneCom("MainCamera")));
        if (main)
        {
            main->DeactivateCam();
            main->SendCommand(REH2_REGISTER_MESSAGE("MainCameraControl_DectivateCamera", 1089), 0, 0);
        }
        else
            GetSystem()->SetClearScreen(false);
        m_mapFlags.restoreScope = false;
        ZGEOM* scope = g_pSysInterface->m_engine->GeomRefToPtr(ReadSceneCom("ScopeCamera"));
        if (scope)
        {
            float quality;
            scope->SendCommand(REH2_REGISTER_MESSAGE("Camera_RequestQuality", 1098), &quality, 0);
            if (quality == 6666.666f)
            {
                scope->SendCommand(REH2_REGISTER_MESSAGE("MainCameraControl_DeactivateCamera", 1103), 0, 0);
                m_mapFlags.restoreScope = true;
            }
        }
        ZHM2NightvisionCamera* night = static_cast<ZHM2NightvisionCamera*>(
            g_pSysInterface->m_engine->GeomRefToPtr(
                ReadSceneCom("rNightVisionCamera")));
        if (night)
            night->m_disabled = true;
        GetSystem()->AddSubscriber(ZWM_KEY_DOWN, unsigned(VK_LBUTTON), m_geom, 10.0f, true);
        GetSystem()->AddSubscriber(ZWM_KEY_DOWN, unsigned(VK_RBUTTON), m_geom, 10.0f, true);
        GetSystem()->AddSubscriber(ZWM_KEY_DOWN, unsigned(VK_SPACE), m_geom, 10.0f, true);
        GetSystem()->AddSubscriber(ZWM_KEY_DOWN, unsigned(ZWK_CANCEL), m_geom, 10.0f, true);

        float mouse[2];
        mouse[0] = (float)(g_pSysInterface->m_displayWidth >> 1);
        mouse[1] = (float)(g_pSysInterface->m_displayHeight >> 1);
        GetSystem()->SetMousePos(mouse);
        // Both centering branches use their own point. VC6 merges the two call tails.
        if (hitman)
        {
            float pos[3];
            pos[0] = pos[1] = pos[2] = 0;
            hitman->GetRootPoint(pos);
            UpdateMapPosition(pos[0], pos[2], 10000.0f, true);
        }
        else
        {
            float pos[3];
            SMapGroup* const& current = m_current;
            ZGEOM* group = g_pSysInterface->m_engine->GeomRefToPtr(current->displayGroup);
            CenterInRoot(pos, group);
            UpdateMapPosition(pos[0], pos[2], 10000.0f, true);
        }
        m_geom->SendCommand((unsigned int)ReadSceneCom("LevelControl"),
            REH2_REGISTER_MESSAGE("IngameMapOpened", 1135), (void*)1);
        m_mapFlags.dragging = false;
        Activate(EventType::FrameUpdate);

        ZHITMAN2* player = GetHitmanGround();
        if (g_pSysInterface->m_useGameController ||
            (g_pSysInterface->m_enableP5 && player && player->m_useP5))
        {
            g_pSysInterface->m_actions->ActivateMap("IngameMap");
            for (ZBaseGeom* geom = m_geom->m_first; geom; geom = geom->Next)
            {
                if (geom->IsDerivedFrom(ZBUTTON::TypeID))
                {
                    ZCONTROL* control = static_cast<ZCONTROL*>(geom->m_pExtraGeom);
                    int id = control->GetControlId();
                    if (id >= 2 && id <= 4)
                    {
                        control->Disable();
                        control->Hide(true);
                    }
                }
            }
        }
        ZGEOM* button = g_pSysInterface->m_engine->GeomRefToPtr(m_input.mapNameButton);
        if (button)
            button->Hide(false);
        ZGEOM* first = g_pSysInterface->m_engine->GeomRefToPtr(m_input.mapFrame1);
        if (first)
            first->Hide(false);
    }
    ActivateIcons(true);
    return false;
}

void CIngameMap::ActivateIcons(bool active)
{
    unsigned short command = active ? CameraCommand::Enter : CameraCommand::Leave;
    ZGROUP* root = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_input.iconRoot));
    if (active)
        root->MakeActive();
    else
        root->MakeInactive();
    for (ZBaseGeom* geom = root->m_first; geom; geom = geom->Next)
    {
        if (geom->ChkEvents())
        {
            geom->CallEvents(EventType::Init, 0, 0, 0);
            geom->CallEvents(EventType::Init2, 0, 0, 0);
        }
        if (geom->WantCameraMsg())
            geom->m_pExtraGeom->SendCommand(command, 0, 0);
    }
}

static inline void RemoveMapCamera(const unsigned int& ref)
{
    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    g_pSysInterface->m_currentRender->RemoveCamera(camera);
    camera->DeactivateCam();
}

bool CIngameMap::OnWindowClose(unsigned int sender, bool closing)
{
    if (closing)
    {
        if (m_savedMaxFrameInterval)
            g_pSysInterface->m_currentRender->SetMaxFrameInterval(m_savedMaxFrameInterval);
        m_savedMaxFrameInterval = 0;
        ZHITMAN2* hitman = GetHitmanGround();
        if (hitman)
        {
            g_pSysInterface->m_actions->ActivateMap("HitmanControl");
            hitman->EnableControls();
            if (!hitman->IsSneaking())
                hitman->m_forceCrouch = false;
            hitman->ResetAllAnimBones();
        }
        g_pSysInterface->m_currentRender->m_cameraChanged = true;
        g_pSysInterface->m_currentRender->m_overlayView = m_mapFlags.savedOverlayView;
        REF osd = ReadSceneCom("rOSD");
        SetMenuCUIDisabled(m_geom, osd, false, 1229);
        bool hide = false;
        SetMenuOSDHidden(m_geom, osd, hide, 1231);
        g_pSysInterface->m_actions->ActivateMap("GeneralActions");
        GetSystem()->SetShowMouse(false);
        g_pSysInterface->m_actions->ResetActionMap("GeneralActions");
        g_pSysInterface->m_actions->ResetActionMap("ActionSelectionClosed");
        g_pSysInterface->m_actions->ResetActionMap("InventorySelectionClosed");
        ZCAMERA* menu = GetSystem()->GetCamera();
        if (menu)
            menu->DeactivateCam();
        ZHM2NightvisionCamera* night = static_cast<ZHM2NightvisionCamera*>(
            g_pSysInterface->m_engine->GeomRefToPtr(
                ReadSceneCom("rNightVisionCamera")));
        if (night)
            night->m_disabled = false;
        RemoveMapCamera(m_input.backgroundCamera);
        RemoveMapCamera(m_input.mapCamera);
        RemoveMapCamera(m_input.overlayCamera);
        if (m_reference)
            RemoveMapCamera(m_input.referenceCamera);
        ZCAMERA* main = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(
            ReadSceneCom("MainCamera")));
        if (main)
            main->ActivateCam();
        else
            GetSystem()->SetClearScreen(true);
        if (m_mapFlags.restoreScope)
        {
            ZGEOM* scope = g_pSysInterface->m_engine->GeomRefToPtr(ReadSceneCom("ScopeCamera"));
            if (scope)
                scope->SendCommand(REH2_REGISTER_MESSAGE("MainCameraControl_ActivateCamera", 1286), 0, 0);
        }
        GetSystem()->RemoveSubscriber(ZWM_KEY_DOWN, unsigned(VK_LBUTTON), m_geom);
        GetSystem()->RemoveSubscriber(ZWM_KEY_DOWN, unsigned(VK_RBUTTON), m_geom);
        GetSystem()->RemoveSubscriber(ZWM_KEY_DOWN, unsigned(VK_SPACE), m_geom);
        GetSystem()->RemoveSubscriber(ZWM_KEY_DOWN, unsigned(ZWK_CANCEL), m_geom);
        m_geom->SendCommand((unsigned int)ReadSceneCom("LevelControl"),
            REH2_REGISTER_MESSAGE("IngameMapOpened", 1307), 0);
        Deactivate(EventType::FrameUpdate, false);
        HideAll();
        g_pSysInterface->m_mousePosition[1] = m_view.savedMouseDelta[1];
        g_pSysInterface->m_mouseDelta[0] = 0;
        g_pSysInterface->m_mouseDelta[1] = 0;
        g_pSysInterface->m_actions->DeActivateMap("IngameMap");
        m_iconDraw->Hide(true);
    }
    ActivateIcons(false);
    return false;
}

static inline void ShowMapSelection(CIngameMap* map, bool selecting)
{
    ZGEOM* browse = g_pSysInterface->m_engine->GeomRefToPtr(map->m_input.mapFrame1);
    ZGEOM* select = g_pSysInterface->m_engine->GeomRefToPtr(map->m_input.mapFrame2);
    browse->Hide(selecting);
    select->Hide(!selecting);
}

bool CIngameMap::OnCommand(unsigned int command)
{
    m_mapFlags.dragging = false;
    switch (command)
    {
    case MapCommand::Select:
    {
        InitMapButtons();
        ShowMapSelection(this, true);
        int index = 0;
        bool focus = true;
        REFTAB* buttons = &m_input.buttons;
        if (buttons)
        {
            RefRun run;
            REH2_FOR_EACH_REF(buttons, run, ref)
            {
                ZCONTROL* button = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
                if (index >= m_groups.Count())
                {
                    button->Hide(true);
                    button->Disable();
                }
                else
                {
                    button->Hide(false);
                    button->Enable();
                    if (focus && index < m_groups.Count() && button->IsDerivedFrom(ZCONTROL::TypeID))
                    {
                        GetSystem()->SetFocusedControl(button);
                        focus = false;
                    }
                }
                ++index;
            }
        }
        ZGEOM* label = g_pSysInterface->m_engine->GeomRefToPtr(m_input.mapNameButton);
        if (label)
            label->Hide(true);
        m_mapFlags.selecting = true;
        break;
    }
    case MapCommand::Legend:
        PlaySound(m_cursor);
        if (m_mapFlags.overview && m_previous)
        {
            SetCurrentMap(m_previous, false);
            m_previous = 0;
        }
        else
        {
            m_previous = m_current;
            SetCurrentMap(&m_input.legend, true);
        }
        break;
    case MapCommand::Close:
        GetSystem()->PopWindow();
        break;
    case MapCommand::FirstGroup: case 102: case 103: case 104: case 105: case 106:
    case 107: case 108: case 109: case 110: case 111:
    {
        ShowMapSelection(this, false);
        REFTAB* buttons = &m_input.buttons;
        if (buttons)
        {
            RefRun run;
            REH2_FOR_EACH_REF(buttons, run, ref)
                g_pSysInterface->m_engine->GeomRefToPtr(ref)->Hide(true);
        }
        REFTAB* groups = &m_groups;
        if (groups)
        {
            RefRun run;
            REH2_FOR_EACH_REF_PTR(groups, run, key)
            {
                SMapGroup* group = MapGroupEntry(key);
                if (group->index == (int)command - MapCommand::FirstGroup)
                {
                    SetCurrentMap(group, false);
                    break;
                }
            }
        }
        m_mapFlags.selecting = false;
        ZGEOM* label = g_pSysInterface->m_engine->GeomRefToPtr(m_input.mapNameButton);
        if (label)
            label->Hide(false);
        break;
    }
    }
    return false;
}

bool CIngameMap::OnKeyDown(unsigned int key)
{
    if (key == ZWK_UP)
    {
        PlaySound(m_cursor);
        return false;
    }
    if (key == ZWK_DOWN)
    {
        PlaySound(m_cursor);
        return false;
    }
    if (key == VK_LBUTTON)
    {
        m_mapFlags.moved = false;
        m_mapFlags.dragging = true;
        m_view.dragX = m_view.offsetX;
        m_view.dragY = m_view.offsetY;
        if (m_mapFlags.open)
            GetSystem()->AddSubscriber(ZWM_KEY_UP, unsigned(VK_LBUTTON), m_geom, 10.0f, true);
        return true;
    }
    if (key == VK_RBUTTON)
    {
        if (m_mapFlags.open && m_view.maximum[1] - REH2_MATH_EPSILON > m_view.zoomDistance)
        {
            UpdateMapPosition(m_view.x + m_view.offsetX * m_view.zoomDistance * mapCursorScale,
                              m_view.z + m_view.offsetY * m_view.zoomDistance * mapCursorScale,
                              m_view.zoomDistance * 2.0f, true);
        }
        return true;
    }
    if (key == VK_SPACE)
        return true;
    if (key == ZWK_CANCEL)
    {
        PlaySound(m_exit);
        GetSystem()->PopWindow();
        return true;
    }
    return false;
}

bool CIngameMap::OnKeyUp(unsigned int key)
{
    if (key == VK_LBUTTON)
    {
        m_mapFlags.dragging = false;
        if (!m_mapFlags.moved && m_mapFlags.open && m_view.minimum[1] + REH2_MATH_EPSILON < m_view.zoomDistance)
        {
            UpdateMapPosition(m_view.x + m_view.offsetX * m_view.zoomDistance * mapCursorScale,
                              m_view.z + m_view.offsetY * m_view.zoomDistance * mapCursorScale,
                              m_view.zoomDistance * 0.5f, true);
        }
        m_mapFlags.moved = false;
        return true;
    }
    return false;
}

void CIngameMap::AddMapGroup(REF displayRef, const char* name, REF worldRef)
{
    if (!stricmp(name, "REFERENCE"))
    {
        m_reference = displayRef;
        return;
    }
    int index = m_displayCount++;
    REFTAB* groups = &m_groups;
    RefRun run;
    if (groups)
    {
        REH2_FOR_EACH_REF_PTR(groups, run, key)
        {
            SMapGroup* group = MapGroupEntry(key);
            if (group->displayGroup == displayRef)
            {
                index = group->index;
                --m_displayCount;
                break;
            }
        }
    }
    g_pSysInterface->m_engine->GeomRefToPtr(displayRef);
    // Add returns the payload immediately after the reference word.
    SMapGroup* entry = MapGroupEntry(groups->Add(worldRef) - 1);
    entry->displayGroup = displayRef;
    entry->index = index;
    entry->name = name;
}

void CIngameMap::OpenMap()
{
    GetSystem()->PushWindow(m_geom);
}

void CIngameMap::CloseMap()
{
    GetSystem()->PopWindow();
}

void CIngameMap::UpdateMapPosition(float x, float z, float distance, bool centerMouse)
{
    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(m_input.mapCamera);
    ZGEOM* reference = g_pSysInterface->m_engine->GeomRefToPtr(m_input.referenceCamera);
    if (!m_mapFlags.overview)
    {
        if (x < m_view.minimum[0])
            x = m_view.minimum[0];
        if (z < m_view.minimum[2])
            z = m_view.minimum[2];
        if (x > m_view.maximum[0])
            x = m_view.maximum[0];
        if (z > m_view.maximum[2])
            z = m_view.maximum[2];
        if (distance < m_view.minimum[1])
            distance = m_view.minimum[1];
        if (distance > m_view.maximum[1])
            distance = m_view.maximum[1];
    }
    float matrix[9] = {0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f};
    float position[3] = {x, mapCameraScale * distance, z};
    camera->SetMat(matrix);
    if (m_reference)
        reference->SetMat(matrix);
    m_view.x = x;
    m_view.z = z;
    if (distance != m_view.zoomDistance)
    {
        camera->GetLocalPoint(position);
        vset(m_view.cameraPoint, 0.0f, 0.0f, 0.0f);
        camera->GetRootPoint(m_view.cameraPoint);
        if (centerMouse)
        {
            float mouse[2];
            mouse[0] = (float)(g_pSysInterface->m_displayWidth >> 1);
            mouse[1] = (float)(g_pSysInterface->m_displayHeight >> 1);
            GetSystem()->SetMousePos(mouse);
        }
        ZGEOM* root = g_pSysInterface->m_engine->GeomRefToPtr(m_input.zoomBox);
        m_view.rootPosition[0] = root->m_pBaseGeom->Cen()[0] + m_view.offsetX;
        m_view.rootPosition[1] = root->m_pBaseGeom->Cen()[1] + m_view.offsetY;
        m_view.rootPosition[2] = root->m_pBaseGeom->Pos()[2];
        root->Hide(false);
        root->SetPos(m_view.rootPosition);
        m_view.zoomProgress = 0.0f;
        m_view.scaleFrom = 0.0f;
        m_view.scaleTo = 5.75999975f; // 0x40b851eb, one float below 5.76f.
        if (distance > m_view.zoomDistance)
        {
            swapValue(m_view.scaleFrom, m_view.scaleTo);
        }
        m_view.zoomDistance = distance;
    }
    else
    {
        camera->SetPos(position);
        if (m_reference)
            reference->SetPos(position);
        m_view.zoomProgress = 1.0f;
    }
}

void CIngameMap::AddIcon(REF objectRef)
{
    m_mapObjectRefs.AddUnique(objectRef);
}

void CIngameMap::RemoveIcon(REF objectRef)
{
    m_mapObjectRefs.RemoveIfExists(objectRef);
}

void CIngameMap::InitMapButtons()
{
    int index = 0;
    REFTAB32 seen;
    REFTAB* groups = &m_groups;
    RefRun run;
    if (groups)
    {
        REH2_FOR_EACH_REF_PTR(groups, run, key)
        {
            SMapGroup* group = MapGroupEntry(key);
            if (!seen.Find(group->displayGroup))
            {
                seen.Add(group->displayGroup);
                unsigned int ref = m_input.buttons.GetRefNr(index);
                if (!ref)
                    break;
                ZGROUP* button = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
                for (ZBaseGeom* geom = button->m_first; geom; geom = geom->Next)
                    static_cast<ZCHAROBJ*>(geom->m_pExtraGeom)->SetTextId("", group->name);
                ++index;
            }
        }
    }
    for (; index < m_input.buttons.Count(); ++index)
        g_pSysInterface->m_engine->GeomRefToPtr(m_input.buttons.GetRefNr(index))->Hide(true);
}

void CIngameMap::UpdateIconPositions(float scale)
{
    m_iconDraw->m_scale = scale;
    m_iconDraw->m_icons.Clear();
    SMapGroup* current = m_current;
    REFTAB* objects = &m_mapObjectRefs;
    if (objects)
    {
        RefRun run;
        REH2_FOR_EACH_REF(objects, run, ref)
        {
            CMapObject* object = static_cast<CMapObject*>(ResolveReference(ref));
            if (!object)
            {
                objects->RunDelRef(&run);
                continue;
            }
            if (!object->m_geom->m_pBaseGeom->Active())
                continue;
            SMapGroup* group = FindMapGroup(object->m_geom);
            if (!group || group->displayGroup != current->displayGroup)
                continue;
            ZGROUP* root = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_input.iconRoot));
            if (root)
            {
                ZGEOM* icon = root->FindGeom(object->m_iconName, 0);
                m_iconDraw->AddIcon(g_pSysInterface->m_engine->GeomPtrToRef(icon),
                    g_pSysInterface->m_engine->GeomPtrToRef(object->m_geom));
            }
        }
    }
}

void CIngameMap::SetCurrentMap(SMapGroup* map, bool overview)
{
    m_current = map;
    ZGROUP* group = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(map->displayGroup));
    group->AttachGeom(m_iconDraw, false, true);
    m_iconDraw->Hide(false);
    float center[3], size[3];
    CenterInRoot(center, group);
    group->m_pBaseGeom->GetSize(size);
    group->GetRootVect(size);
    if (map->displayGroup)
    {
        ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(m_input.mapCamera));
        camera->SetCameraRoot(map->displayGroup);
    }
    ZCAMERA* reference = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(m_input.referenceCamera));
    bool previous = m_mapFlags.overview;
    m_mapFlags.overview = overview;
    if (overview)
    {
        reference->DeactivateCam();
        UpdateMapPosition(center[0], center[2], vlen(size) * 1.3f, false);
    }
    else
    {
        reference->ActivateCam();
        UpdateMapPosition(center[0], center[2], vlen(size) * 2.0f, false);
    }
    if (overview != previous)
        m_view.zoomProgress = 0.99999f;
    SetButtonTextId(m_input.mapNameButton, map->name);
}

void CIngameMap::SetButtonTextId(unsigned int ref, const char* text)
{
    ZGROUP* button = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (button)
    {
        for (ZBaseGeom* geom = button->m_first; geom; geom = geom->Next)
        {
            if (geom->IsDerivedFrom(ZCHAROBJ::TypeID))
                static_cast<ZCHAROBJ*>(geom->m_pExtraGeom)->SetTextId("", text);
        }
    }
}

SMapGroup* CIngameMap::FindMapGroup(ZGEOM* geom)
{
    ZROOM* room = geom->m_pBaseGeom->GetOwnerRoom();
    ZGEOM* start = room == g_pSysInterface->m_engine->m_pRoot ? geom->Parent() : room;
    for (ZGEOM* parent = start; parent; parent = parent->Parent())
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(parent);
        REFTAB* groups = &m_groups;
        if (groups)
        {
            RefRun run;
            REH2_FOR_EACH_REF_PTR(groups, run, key)
            {
                SMapGroup* group = MapGroupEntry(key);
                if (ref == group->displayGroup || ref == group->worldGroup)
                    return group;
            }
        }
    }
    REH2_UPRINTF("Unable to find appropriate room for map icon of object %s",
        (char*)geom->CalcTotalName(true));
    return 0;
}
