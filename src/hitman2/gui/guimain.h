#ifndef REH2_GUI_MAIN_H
#define REH2_GUI_MAIN_H

#include "engine/ref.h"
#include "engine/zwindows/winevents.h"
#include "hitman2/gui/ZOnScreenDisplay.h"
#include "hitman2/gui/invdetails.h"
#include "engine/zstdlib/ztreftab.h"

class ZItem;
class ZItemTemplateAmmo;
class CCom;
class CInventory;
class CSelectListDraw;
class ZLINEOBJ;
class ZCAMERA;
class ZWINPIC;

// Member names and packed Windows offsets are provisional.
#pragma pack(push, 1)
struct SUserAction
{
    int type;
    int priority;
    REF notifyGeom;
    unsigned int message;
    REF dataRef;
    char name[64];
};

class CGuiMain : public CWinEvent<ZWINGROUP>
{
public:
    CGuiMain();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void Load3();
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual void Init2();
    virtual void End();
    virtual void Init(ZWINGROUP*, DBREAD&);
    virtual void LoadInit();
    virtual void ActionDroppedItem(ZItem*);
    virtual void ActionRightHandItem(ZItem*);
    virtual void ActionInventoryItem(ZItem*);
    virtual void EquippingDualWeapon(ZItem*);
    virtual void UnEquippingDualWeapon(ZItem*);

    void AddAction(const char* name, int type, int priority, REF notifyGeom, unsigned short message, char* data);
    bool RemoveAction(int type);
    void RemoveAction(SUserAction* action);
    void RemoveActionFromCom(CCom* com);
    void RemoveAction(char* name, char* data, int type);
    bool AddAction(CCom* com);
    bool ActionExists(CCom* com);
    bool ValidAction(CCom* com);
    REF HasItemInHands();
    REF HasItemInRHand();
    REF HasItemInLHand();
    REF HasWeaponInHands();
    REF HasWeaponInLHand();
    REF HasWeaponInRHand();
    REF HasItem(const char* name, bool exact);
    void UseItemIfAvailable(const char* name, bool);
    void EquipBinoculars(ZItem*);
    void EquipNightvisionScope();
    bool CanPickupAmmo(ZItemTemplateAmmo*);
    void OpenMapMenu();
    void FillWeapon(ZGEOM*, bool);

    void UpdateWeaponDisplay(ZItem* item)
    {
        if (item)
            m_osd->AmmoSetItem(item);
        else
            m_osd->AmmoClear();
    }

    unsigned int UpdateInventory();
    void LoadAllInventory(REFTAB32* weapons, REFTAB32* ammo);
    ZItem* FindWeapon(REFTAB32* weapons, REFTAB32* ammo, char* name);
    void SaveCurrentInventory(bool init);
    void LoadSelectedInventory();
    void OpenInventory();
    void CloseInventory();
    void CloseActionSelection();
    void CloseMapMenu();
    void UpdateActionList();
    void ToggleWeapon(const char* type);
    void OpenQuickInv();
    void CloseQuickInv();
    void SwapActive();
    void DropItemInHand();
    void DeleteActions();
    void MakeASActionsExclusive(bool);
    void MakeISActionsExclusive(bool);
    void MakeQIActionsExclusive(bool);
    void WriteSubTitle(const char*);
    void ShowWeaponsDisplay(bool);
    void AllignDisplays();
    void HideOSD(bool);
    void SniperScope(bool);
    void NightvisionMode(bool);

    REF m_hitman;
    CInventory* m_inventory;
    REFTAB32 m_owners;
    ZCAMERA* m_camera;
    unsigned int m_enter;
    unsigned int m_exit;
    unsigned int m_cursor;
    unsigned int m_osdOwner;
    unsigned short m_OSDCancel;
    unsigned short m_OSDAddOwner;
    unsigned short m_GETTARGET;
    unsigned short m_HIDEOSD;
    unsigned short m_DISABLEFRAMEUPD;
    unsigned short m_MapMenuIsOpened;
    unsigned short m_ShowBlack;
    unsigned short m_HideInventory;
    unsigned short m_ISOSDVISIBLE;
    ZGEOM* m_player;
    ZLINEOBJ* m_subtitle;
    ZCHAROBJ* m_outline;
    REF m_subtitleRef;
    REF m_titleFont;
    REF m_textFont;
    REF m_buttonsRef;
    REF m_actionsRef;
    ZStackArray<32, SUserAction> m_actions;
    REF m_quickInventoryRef;
    REF m_heldItem;
    REF m_activeList;
    REF m_itemListRef;
    unsigned int m_equipmentCount;
    REF m_weaponsList;
    unsigned int m_weaponCount;
    REF m_backBlackRef;
    REF m_backgroundCameraRef;
    REF m_backgroundGroupRef;
    ZWINPIC* m_backBlack;
    ZCAMERA* m_backgroundCamera;
    CSelectListDraw* m_actionList;
    CSelectListDraw* m_quickInventory;
    ZOnScreenDisplay* m_osd;
    REF m_mapMenuRef;
    unsigned short m_ADDACTION;
    unsigned short m_REMOVEACTION;
    unsigned short m_addOwner;
    unsigned short m_removeOwner;
    unsigned short m_DROPITEM;
    unsigned short m_LOADSELECTEDINV;
    unsigned short m_SAVECURRENTINV;
    unsigned short m_INITSAVEINV;
    unsigned short m_FIRSTSAVEINV;
    unsigned short m_LOADALLINV;
    unsigned short m_WRITESUBTITLE;
    unsigned short m_WEAPONSDISPLAYSHOW;
    unsigned short m_SETHITPOINTS;
    unsigned short m_DisableCUI;
    unsigned short m_EnableCUI;
    unsigned short m_SNIPERMODE;
    unsigned short m_STATSHIDEOSD;
    unsigned short m_LASTACCOMPLISHED;
    unsigned short m_SETLEVELSTATS;
    unsigned short m_DISPLAYINFO;
    unsigned short m_DISPLAYWARNING;
    unsigned short m_DISPLAYHINT;
    unsigned short m_MISSIONFAILED;
    unsigned short m_NIGHTVISIONMODE;
    unsigned short m_DisableAS_Open;
    unsigned int m_actDropItem;
    unsigned int m_actCloseCombat;
    unsigned int m_actPistols;
    unsigned int m_actSMG;
    unsigned int m_actRifles;
    unsigned int m_actBinoculars;
    unsigned int m_actNightvision;
    unsigned int m_actLighter;  // Corresponding SLUS slot. Windows skips this action.
    unsigned int m_actLockpick;
    unsigned int m_actKeyArrowUp;
    unsigned int m_actKeyArrowDown;
    unsigned int m_actSelectForward;
    unsigned int m_actSelectBackward;
    unsigned int m_actSelectRight;
    unsigned int m_actSelectLeft;
    unsigned int m_actSelectNext;
    unsigned int m_actSelectPrev;
    unsigned int m_actOSDCancel;
    unsigned int m_actMapMenu;
    unsigned int m_actMapMenuSelect;
    unsigned int m_actQI_OpenQuickInv;
    unsigned int m_actAS_OpenSelection;
    unsigned int m_actIS_OpenSelection;
    unsigned int m_actIS_CloseSelection;
    unsigned int m_actIS_CloseSelection2;
    unsigned int m_actIS_DropItem;
    unsigned int m_actIS_Equip;
    unsigned int m_actIS_Toggle;
    int m_ref;
    int m_disableCount;
    CInvDetails m_details;
    struct
    {
        unsigned char actionOpen : 1;
        unsigned char equipmentActive : 1;
        unsigned char weaponsActive : 1;
        unsigned char quickOpen : 1;  // Provisional name from QuickInvOpen.
        unsigned char displayWeapons : 1;
        unsigned char isExclusive : 1;
        unsigned char asExclusive : 1;
        unsigned char qiExclusive : 1;
        unsigned char statsHide : 1;
        unsigned char unknown2 : 1;
        unsigned char skipAmmo : 1;
        unsigned char noWeaponSelection : 1;
        unsigned char dualWeapon : 1;
        unsigned char cutscene : 1;  // Provisional name from IsInCutsequence().
        unsigned char subtitle : 1;
        unsigned char mapOpen : 1;
        unsigned char disableAS : 1;
        unsigned char mapMenu : 1;
        unsigned char skipRefill : 1;
        unsigned char missionFailed : 1;
        unsigned char chooseInitialWeapon : 1;
        unsigned char unknown4 : 3;
    } m_flags;
    TIMETYPE m_restoreOsdAt;
    char m_weaponType[64];
    REF m_lastWeapon[4];
};
#pragma pack(pop)

#endif
