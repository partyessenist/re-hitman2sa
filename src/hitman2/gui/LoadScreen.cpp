#include "engine/geomsbase/baseevent.h"
#include "engine/zwindows/zwinpic.h"
#include "engine/zstdlib/zstring.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/zwindows/interface.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/ccom.h"
#include "hitman2/gui/saveinv.h"
#include <string.h>

#pragma pack(push, 1)
class CLoadScreen : public CBaseEvent<ZWINGROUP>
{
public:
    virtual void Init(ZWINGROUP* group, DBREAD& input);
    virtual void Init2();
    virtual void FrameUpdate();

    struct ZipFile
    {
        const char* title;
        const char* scene;
    };
    static ZipFile s_asZipFiles[21];

    MYSTR m_scene;
};
#pragma pack(pop)

CLoadScreen::ZipFile CLoadScreen::s_asZipFiles[21] = {
    { "C0-1", "C0-1\\C0-1__MAIN" },
    { "C1-1", "C1-1\\C1-1__MAIN" },
    { "C2-1", "C2-1\\C2-1__MAIN" },
    { "C2-2", "C2-2\\C2-2__MAIN" },
    { "C2-3", "C2-3\\C2-3__MAIN" },
    { "C2-4", "C2-4\\C2-4__MAIN" },
    { "C3-1", "C3-1\\C3-1__MAIN" },
    { "C3-2a", "C3-2a\\C3-2a__MAIN" },
    { "C3-2b", "C3-2b\\C3-2b__MAIN" },
    { "C3-3", "C3-3\\C3-3__MAIN" },
    { "C4-1", "C4-1\\C4-1__MAIN" },
    { "C4-2", "C4-2\\C4-2__MAIN" },
    { "C4-3", "C4-3\\C4-3__MAIN" },
    { "C5-1", "C5-1\\C5-1__MAIN" },
    { "C5-2", "C5-2\\C5-2__MAIN" },
    { "C5-3", "C5-3\\C5-3__MAIN" },
    { "C6-1", "C6-1\\C6-1__MAIN" },
    { "C6-2", "C6-2\\C6-2__MAIN" },
    { "C6-3", "C6-3\\C6-3__MAIN" },
    { "C7-1", "C7-1\\C7-1__MAIN" },
    { "C8-1", "C8-1\\C8-1__MAIN" }
};

// SLUS global. Windows type and placement are inferred from storage order.
int Link_LoadScreen = 0;

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_LoadScreen_ClassInfo(
    "ZWINGROUP_LoadScreen", sizeof(CLoadScreen), 0, "LoadScreen", "ZWINGROUP",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CLoadScreen>::AllocOne);

void CLoadScreen::Init(ZWINGROUP*, DBREAD&)
{
    float position[3];
    position[0] = position[1] = position[2] = 0;
    m_geom->SetPos(position);
}

void CLoadScreen::Init2()
{
    ZWINOBJ* background = 0;
    ZCHAROBJ* title = 0;
    g_pSysInterface->m_renderer->SetPopSceneFade(0, 0);
    float vector[3];
    for (const ZBaseGeom* geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
        geom; g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZWINPIC::TypeID))
            background = static_cast<ZWINOBJ*>(geom->m_pExtraGeom);
        else if (geom->IsDerivedFrom(ZCHAROBJ::TypeID))
        {
            ZCHAROBJ* label = static_cast<ZCHAROBJ*>(geom->m_pExtraGeom);
            if (!stricmp("text_01", geom->Name()))
                title = label;
            label->m_pBaseGeom->GetPos(vector);
            vector[0] = g_pSysInterface->m_displayWidth * 0.5f;
            vector[1] = g_pSysInterface->m_displayHeight * vector[1] / 480.0f;
            label->SetPos(vector);
        }
    }
    m_geom->AttachGeom(background, false, true);
    background->m_pBaseGeom->GetSize(vector);
    vscalar(vector, 2.0f);
    float scale[2];
    scale[0] = g_pSysInterface->m_displayWidth / vector[0];
    scale[1] = g_pSysInterface->m_displayHeight / vector[1];
    background->SetScale(scale, false);
    if (g_pSysInterface->m_displayWidth == 512)
    {
        float position[3];
        background->m_pBaseGeom->GetPos(position);
        position[1] = position[1] - 0.2f - 0.3f;
        background->SetPos(position);
    }
    MYSTR name = objectName(background);
    // The original lookup assumes that one of the 21 entries matches.
    unsigned int index;
    for (index = 0; index < 21; ++index)
        if (stristr(s_asZipFiles[index].scene, name))
            break;
    title->SetTextId("AllLevels/Titles", s_asZipFiles[index].title);
    m_scene = s_asZipFiles[index].scene;
    if (!memicmp("C7-1", m_scene, 4))
    {
        CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
        MYSTR value;
        bool keep = global->GetVal("strNoWeaponClr", (char*)value) != 0;
        if (!keep)
        {
            global->RemoveVal("strNoWeaponClr", 0);
            CSaveInv inventory;
            inventory.ClearLoadout();
        }
    }
}

void CLoadScreen::FrameUpdate()
{
    // SLUS and Windows keep both calls with the same four arguments.
    if (g_pSysInterface->m_displayHeight == 448)
        g_pSysInterface->SetProgressBarRect(0.30625f, 0.06875f, 0.3734375f, 0.025f);
    else
        g_pSysInterface->SetProgressBarRect(0.30625f, 0.06875f, 0.3734375f, 0.025f);
    g_pSysInterface->m_engine->PopScene();
    g_pSysInterface->m_engine->PushScene(m_scene);
}
