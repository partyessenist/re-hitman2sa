#ifndef REH2_LEVELCONTROL_H
#define REH2_LEVELCONTROL_H

#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/binarytrees.h"

#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/reftab.h"

class ZBoxPrimitive;
class ZItem;
class ZItemWeapon;
class ZItemAmmo;
class ZItemTemplateAmmo;
class ZHITMAN2;

// The timed entry uses the general member pointer representation.
// Complete its layout while the controller type is still incomplete.
class CLevelControl;
typedef void (CLevelControl::*LevelFunction)();
#pragma pack(push, 1)
struct TimedFunction
{
    TIMETYPE time;
    LevelFunction function;
};
#pragma pack(pop)
class ZItem;

// Partial event interface from the PS2 CBaseEvent<ZBoxPrimitive> table.
#pragma pack(push, 1)
class CLevelControl : public CBaseEvent<ZBoxPrimitive>
{
public:
    // Names inferred from the harm and kill counters. Unscored still sends the kill event.
    enum ECharacterType { Unscored = 0, Innocent = 1, Enemy = 2 };

    // The three string fields and the record type have provisional names.
    struct NextLevel
    {
        const char* scene;
        const char* briefing;
        const char* main;
    };

    static const NextLevel* __fastcall GetNextLevel(const char* scene);
    static const NextLevel* __fastcall GetNextLevelName(const char* scene);

    CLevelControl();
    void LoadInit();
    unsigned int IsInInventory(const char*);
    unsigned int AddAmmoFor(ZItemWeapon*);
    unsigned int AddAmmo(ZItemTemplateAmmo*);
    int NumBulletsToAdd(ZItemWeapon*);
    void GiveProjectiles(ZHITMAN2*, ZItemWeapon*, ZItemAmmo*);
    unsigned int AddItem(unsigned int);
    unsigned int AddItem(const char*);
    unsigned int AddItem(unsigned int, const char*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    virtual void PushPopScene(bool);
    virtual int Command(unsigned short, void*);
    virtual void Init2();
    virtual void End();
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void OnHitmanPickupItem(ZItem*) {}
    virtual void OnHitmanUseItem(ZItem*) {}
    virtual void OnHitmanChangeClothes(const char*) {}
    virtual void SetActorAnger(unsigned int, int);
    virtual int GetCollectiveAnger();
    virtual void IncHeadshots();
    virtual void IncAlerts();
    virtual void IncAlerts(float);
    virtual void IncCloseEncounters();
    virtual void OnPushScene();
    virtual void OnPopScene();
    virtual ECharacterType GetCharacterType(REF) const = 0;
    virtual void CharacterKilled(REF, ECharacterType);
    virtual void CharacterHarmed(REF, ECharacterType);
    virtual REF FindActor(const char*);
    virtual void MissionFailed();
    virtual void MissionCompleted();
    virtual void TerminateScene();

    virtual bool IsRunningFromIntro() const;
    virtual void AddTimedFunction(float delay, LevelFunction function);
    virtual void ForceToggleMenu();
    virtual void ToggleMenu();
    virtual void HitmanDied();
    virtual void HitmanChangedClothes();
    virtual void SendCommandToLevelControl(void* data);
    virtual void SendScriptEvent(char* name);
    virtual void SendScriptEvent_r(char* name, unsigned int ref);
    virtual void RestartLevelCleanup();
    virtual const char* MayNotSave() const;

    void ToggleBriefing();
    void ToggleMap(int mode);
    void BlankScreen();
    void AddAggression(float value);
    void AddStealth(float value);
    void AddSaveGame();
    void SetRemainingSaves(int saves) { m_saveGames = saves; }
    int RemainingSaves() const { return m_saveGames; }

protected:
    void AddInitialItems();
    void LoadInventory(REFTAB32& weapons, REFTAB32& ammo, char* file, int line);
    void InitScene(const char* scene, bool skipSelection);
    void CompleteScene(const char* scene, const char* next);
    void TerminateWithCutscene(const char* cutscene, const char* next);
    ZHITMAN2* GetPlayer();
    bool SaveActor(ZSaveGame*, const REF&);
    bool LoadActor(ZLoadGame*, REF&);
    void ScalePlayerValues(float factor);
    void ScalePlayerValues(ZHITMAN2* const& player, float factor);
    void SetSkin(ZHITMAN2*, const REF&);
    int HandleSkinCommand(unsigned short, void*, char*, int);

    unsigned short m_scriptEvent;
private:
    static const NextLevel s_asNextLevel[];
    static unsigned int FindLevelIndex(const char* scene);

    unsigned short m_msgCharacterKilled;
    unsigned short m_msgCharacterHarmed;
    unsigned short m_msgMissionFailed;
    unsigned short m_msgMissionCompleted;
    unsigned short m_msgIngameMenuOpened;
    unsigned short m_msgBriefingMenuOpened;
    unsigned short m_msgIngameMapOpened;
    unsigned short m_msgStatDone;
    unsigned short m_msgRestartLevel;
    unsigned short m_msgToggleBriefing;
    unsigned short m_msgToggleMap;
    unsigned short m_msgIngameInventoryOpened;
    unsigned short m_msgUseItem;
    unsigned short m_msgPickupItem;
    unsigned short m_msgChangeClothes;
    unsigned short m_msgSetLoadSaveMenuCancelEnabled;
    unsigned int m_player;
protected:
    REFTAB32 m_initialItems;
private:
    unsigned int m_actionMenu;
    unsigned int m_actionBriefing;
    unsigned int m_actionMap;
    unsigned int m_actionCompleteLevel;
protected:
    MYSTR m_nextScene;
private:
    LINKSORTREFTAB m_timedFunctions;
    float m_stealth;  // SLUS and earlier Windows place this immediately before aggression.
    float m_aggression;
    unsigned int m_headshots;
    unsigned int m_enemiesHarmed;
    unsigned int m_enemiesKilled;
    unsigned int m_innocentsHarmed;
    unsigned int m_innocentsKilled;
    unsigned int m_alerts;
    unsigned int m_closeEncounters;
    ZValTree m_harmed;
    int m_saveGames;
    int m_savesUsed;
    int m_collectiveAnger;
    TIMETYPE m_lastToggle;
protected:
    bool m_loadInventory;
    bool m_failed;
private:
    bool m_menu;
public:
    bool m_mapMode;
private:
    bool m_briefing;
    bool m_showingStats;
    bool m_inventory;
    bool m_menuEnabled;
    TIMETYPE m_nextAlert;
};
#pragma pack(pop)

#endif
