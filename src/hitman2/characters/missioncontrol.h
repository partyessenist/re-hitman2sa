#ifndef REH2_MISSION_CONTROL_H
#define REH2_MISSION_CONTROL_H

#include "levelcontrol.h"
#include "missioninventory.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/geomsbase/zprimitive.h"
#include "zhitman2.h"
#include "hitman2/characters/difficulty.h"

#define REGISTER_LEVEL_CONTROL(id) \
    __declspec(dllexport) ZROUTCLASSINFO ZBoxPrimitive_LevelControl##id##_ClassInfo( \
        "ZBoxPrimitive_LevelControl" #id, sizeof(CLevelControl##id), 0, "LevelControl" #id, "ZBoxPrimitive", \
        0, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate | \
            EventType::Command | EventType::PushPopScene | RoutCase::UpdateWhenPaused, \
        &ZEventBase::DoEvent, 0, ZRoutAllocator<CLevelControl##id>::AllocOne)

// These missions still supply distinct overrides on SLUS and in VC6
// objects. The Windows linker folds their calls to the base handler.
#define DEFINE_LEVEL_COMMAND(id) \
    int CLevelControl##id::Command(unsigned short command, void* data) \
    { \
        return CLevelControl::Command(command, data); \
    }

// Each mission defines a separate GetCharacterType symbol in SLUS.
#define DEFINE_ENEMY_CHARACTER_TYPE(id) \
    CLevelControl::ECharacterType CLevelControl##id::GetCharacterType(REF) const \
    { \
        return Enemy; \
    }

// Shared reconstructions of the repeated scene transitions.
inline void CLevelControl::AddInitialItems()
{
    REFTAB* items = &m_initialItems;
    if (items)
    {
        RefRun it;
        REH2_FOR_EACH_REF(items, it, ref)
            AddItem(ref);
    }
}

static inline REF ReadMissionInventory(DBREAD& input, REFTAB32& weapons, REFTAB32& ammo)
{
    input.GetRefTab(&weapons);
    input.GetRefTab(&ammo);
    return static_cast<REF>(input);
}

inline void CLevelControl::LoadInventory(REFTAB32& weapons, REFTAB32& ammo, char* file, int line)
{
    unsigned short message = g_pSysInterface->m_engine->RegisterZMsg("MSG_LOADALLINV", 0, file, line);
    REF osd = ReadSceneCom("rOSD");
    MissionInventory tables = {&weapons, &ammo};
    m_geom->SendCommand(osd, message, &tables);
}

static inline void DisplayMissionHint(ZBoxPrimitive* const& geom, char* hint, char* file, int line)
{
    CComRead osd = ReadSceneCom("rOSD");
    geom->SendCommand(osd, g_pSysInterface->m_engine->RegisterZMsg("MSG_DISPLAYHINT", 0, file, line), hint);
}

static inline CGlobalCom* SetCurrentScene(const char* scene, bool skipSelection)
{
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    global->SetVal("strCurrentScene", scene);
    if (skipSelection)
        global->SetVal("lNextSceneNoWeaponSelection", 1);
    return global;
}

inline void CLevelControl::InitScene(const char* scene, bool skipSelection)
{
    CLevelControl::Init2();
    SetCurrentScene(scene, skipSelection);
}

inline void CLevelControl::CompleteScene(const char* scene, const char* next)
{
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    global->SetVal("strNextScene", next);
    global->SetVal("strLastCompletedScene", scene);
    CLevelControl::MissionCompleted();
}

inline void CLevelControl::TerminateWithCutscene(const char* cutscene, const char* next)
{
    if (IsRunningFromIntro())
    {
        g_pSysInterface->m_engine->PopScene();
        if (m_failed)
            g_pSysInterface->m_engine->PushScene("MainMenu");
        else
        {
            CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
            if (next)
                global->SetVal("strNextScene", next);
            g_pSysInterface->m_engine->PushScene(cutscene);
        }
    }
}

inline ZHITMAN2* CLevelControl::GetPlayer()
{
    return static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_player));
}

inline void CLevelControl::ScalePlayerValues(float factor)
{
    ScalePlayerValues(GetPlayer(), factor);
}

inline void CLevelControl::ScalePlayerValues(ZHITMAN2* const& player, float factor)
{
    if (player && Difficulty::Get() == Difficulty::Easy)
    {
        float value = player->m_maxHitPoints * factor;
        player->m_maxHitPoints = value;
        player->m_hitPoints = value;
    }
}

inline void CLevelControl::SetSkin(ZHITMAN2* player, const REF& ref)
{
    player->SetPendingSkin(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    player->DisableControls();
}

inline int CLevelControl::HandleSkinCommand(unsigned short command, void* data, char* file, int line)
{
    ZHITMAN2* player = GetPlayer();
    if (command == g_pSysInterface->m_engine->RegisterZMsg("SetSkin", 0, file, line))
        SetSkin(player, reinterpret_cast<REF>(data));
    return CLevelControl::Command(command, data);
}

inline bool CLevelControl::SaveActor(ZSaveGame* save, const REF& actor)
{
    if (!CLevelControl::Save(save))
        return false;
    *save << actor;
    return true;
}

inline bool CLevelControl::LoadActor(ZLoadGame* load, REF& actor)
{
    if (!CLevelControl::Load(load))
        return false;
    *load >> actor;
    return true;
}

#endif
