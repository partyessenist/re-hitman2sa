#ifndef REH2_ZHITMAN2ACTIONS_H
#define REH2_ZHITMAN2ACTIONS_H

#include "engine/geomsextend/zlnkwhandsactions.h"
#include "engine/ref.h"

class ZLNKWHANDS;
class ZActor;
class ZGROUP;
class ZItemWeapon;
class ZItem;
class ZGEOM;
struct AnimHeader;
struct ZBoneAnim;

// Queue IDs inferred from the constructor arguments on both platforms.
// Keep the lower hand-action IDs and this game-specific range distinct.
struct HitmanAction
{
    enum
    {
        Punch = 0x10000001,
        Poison = 0x10000003,
        AttachBomb = 0x10000004,
        TakeSuit = 0x10000005,
        ChangeClothes = 0x10000006,
        Stab = 0x10000007,
        ReadyWire = 0x10000008,
        Strangulate = 0x10000009,
        ReloadItem = 0x1000000a,
        PlaceItem = 0x1000000c,
        SedateTarget = 0x1000000d,
        PickLock = 0x1000000f,
        Generic = 0x10000010,
        TriggerRemoteBomb = 0x10000011,
        TakePicture = 0x10000012,
        RetrieveSniper = 0x10000014,
        DestroyRightItem = 0x10000015,
        DestroyLeftItem = 0x10000016,
        ChargeHit = 0x10000017,
        UpdateWeaponInfo = 0x10000018,
        GuiAddItemInHands = 0x10000019,
        GuiAddItemInInventory = 0x1000001a,
        GuiDropItem = 0x1000001b,
        GuiDropOnSwap = 0x1000001c,
        GuiPickupItem = 0x1000001d,
        ChargeHitPunch = 0x1000001e  // SLUS 0x15cf18.
    };
};

// PS2 zhitman2actions.cpp. Field names, return types and access are provisional.
#pragma pack(push, 1)
template<class Action> struct HeldTargetAction;

class ZHitmanBaseAction : public ZLnkAction
{
public:
    typedef bool (ZHitmanBaseAction::*Impact)(ZLNKWHANDS*, const float*, const float*, float);
    bool TestImpactCallBack(ZActor*, const float*, const float*, float);
    bool CheckEnemyImpact(const float*, const float*, float, Impact, const ZLNKWHANDS*);
    unsigned int GetListOfActorsWithinBox(ZActor**, ZActor**, const float*, const float*,
                                           const float*, const ZLNKWHANDS*) const;
    explicit ZHitmanBaseAction(unsigned int id);
    virtual void PostAction() {}
    virtual ZBoneAnim* GetBoneAnimation() { return 0; }
};

class ZHitmanActionBite : public ZHitmanBaseAction
{
public:
    ZHitmanActionBite(unsigned int, ZLNKWHANDS*, AnimHeader*, float, float);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);
    virtual void SendDamage(ZGEOM*, float*);

private:
    ZLNKWHANDS* m_owner;
    AnimHeader* m_anim;
    float m_damage;
    float m_frame;
};

class ZHitmanActionPunch : public ZHitmanBaseAction
{
public:
    ZHitmanActionPunch(unsigned int, ZLNKWHANDS*, AnimHeader*, float, float);
    virtual ~ZHitmanActionPunch();
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);
    virtual void SendDamage(ZGEOM*, float*, float*);

private:
    bool ImpactCallback(ZLNKWHANDS*, const float*, const float*, float);

    ZLNKWHANDS* m_owner;
    AnimHeader* m_anim;
    int m_callbacks;
    float m_frame;
    float m_damage;
    float m_hand[3];
};

class ZHitmanActionPunchWeapon : public ZHitmanBaseAction
{
public:
    ZHitmanActionPunchWeapon(unsigned int, ZLNKWHANDS*, AnimHeader*, float, ZItemWeapon*, float);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);
    virtual void SendDamage(ZGEOM*, float*, float*);

private:
    bool ImpactCallback(ZLNKWHANDS*, const float*, const float*, float);

    ZItemWeapon* m_weapon;
    ZLNKWHANDS* m_owner;
    AnimHeader* m_anim;
    int m_callbacks;
    float m_frame;
    float m_damage;
    float m_hand[3];
};

class ZHitmanActionSlash : public ZHitmanBaseAction
{
public:
    ZHitmanActionSlash(unsigned int, ZLNKWHANDS*, AnimHeader*, ZItemWeapon*, float, int*, float, float);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);

private:
    void Damage(float*, float*);
    bool HitLocation(float*);
    void GetWeaponFromTo(float*, float*);
    bool ImpactCallback(ZLNKWHANDS*, const float*, const float*, float);

    AnimHeader* m_anim;
    ZLNKWHANDS* m_owner;
    float m_start;
    float m_end;
    float m_scale;
    ZBoneAnim* m_track;
    ZItemWeapon* m_weapon;
    ZLNKWHANDS* m_target;
    bool m_hit;
    float m_direction[3];
};
class ZItemContainer;

class ZHitmanActionRetrieveSniper : public ZHitmanBaseAction
{
public:
    ZHitmanActionRetrieveSniper(unsigned int id, ZLNKWHANDS*, AnimHeader*, ZItem*, ZItemContainer*, int);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void PostAction();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);

private:
    void PackSniper();
    void UnpackSniper();
    void PlaceSuitcase();

    ZItem* m_item;
    ZItemContainer* m_container;
    ZLNKWHANDS* m_owner;
    AnimHeader* m_anim;
    int m_mode;
    int m_state;
};

class ZHitmanActionDestroyItem : public ZHitmanBaseAction
{
public:
    ZHitmanActionDestroyItem(unsigned int id, ZLNKWHANDS*, ZItem*);
    virtual bool Execute();

private:
    ZItem* m_item;
    ZLNKWHANDS* m_owner;
};

class ZHITMAN2;
class ZIKHAND;

class ZHitmanActionPoison : public ZHitmanBaseAction
{
public:
    ZHitmanActionPoison(unsigned int, ZLNKWHANDS*, AnimHeader*, REF);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);
    virtual void ShowPoison();
    virtual void HidePoison();

private:
    ZLNKWHANDS* m_owner;
    AnimHeader* m_anim;
    REF m_item;
    int m_stage;
};

class ZHitmanActionAttachBomb : public ZHitmanBaseAction
{
public:
    ZHitmanActionAttachBomb(unsigned int, ZHITMAN2*, AnimHeader*, REF, float);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);
    virtual bool CanDo();
    virtual float GetDistanceToCar();
    virtual bool CalcBombAttachPosition();

private:
    void NotifyActors();

    ZHITMAN2* m_owner;
    AnimHeader* m_anim;
    ZGROUP* m_car;
    REF m_item;
    float m_position[3];
    ZGEOM* m_box;
    float m_distance;
    bool m_ladder;
};

class ZHitmanActionSedateTarget : public ZHitmanBaseAction
{
    friend struct HeldTargetAction<ZHitmanActionSedateTarget>;
public:
    ZHitmanActionSedateTarget(unsigned int, ZHITMAN2*, ZLNKWHANDS*, AnimHeader*, ZItemWeapon*);
    virtual bool Execute();
    virtual bool Update();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);
    virtual void PostAction();
    virtual ZBoneAnim* GetBoneAnimation() { return m_link; }

private:
    bool TargetInFront();
    void SnapTargetToPos();
    void StopTarget();
    void Release();
    void SendSedationEvent();

    AnimHeader* m_anim;
    ZHITMAN2* m_owner;
    ZLNKWHANDS* m_target;
    ZItemWeapon* m_weapon;
    float m_dose;
    unsigned int m_stage;
    ZBoneAnim* m_link;
    float m_interval;
    float m_frame;
    bool m_stopped;
    float m_pelvis[3];
};

class ZHitmanActionGeneric : public ZHitmanBaseAction
{
public:
    ZHitmanActionGeneric(unsigned int, ZLNKWHANDS*, AnimHeader*, float, const char*, ZGEOM*, bool);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);

private:
    AnimHeader* m_anim;
    ZLNKWHANDS* m_owner;
    float m_frame;
    const char* m_message;
    ZGEOM* m_target;
    bool m_flag;
};

class ZHitmanActionTakePicture : public ZHitmanBaseAction
{
public:
    ZHitmanActionTakePicture(unsigned int, ZHITMAN2*, AnimHeader*);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);

private:
    AnimHeader* m_anim;
    ZHITMAN2* m_owner;
};

class ZHitmanActionTriggerRemoteBomb : public ZHitmanBaseAction
{
public:
    ZHitmanActionTriggerRemoteBomb(unsigned int, ZHITMAN2*, ZGEOM*, AnimHeader*);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);

private:
    ZGEOM* m_bomb;
    ZHITMAN2* m_owner;
    AnimHeader* m_anim;
    unsigned short m_activate;
};

class ZHitmanActionUpdateWeaponInfo : public ZHitmanBaseAction
{
public:
    explicit ZHitmanActionUpdateWeaponInfo(unsigned int);
    virtual bool Execute();
};

class ZHitmanActionGuiAddItemInHands : public ZHitmanBaseAction
{
public:
    ZHitmanActionGuiAddItemInHands(unsigned int, ZHITMAN2*, ZItem*);
    virtual bool Execute();

private:
    ZItem* m_item;
    ZHITMAN2* m_owner;
};

class ZHitmanActionGuiAddItemInInventory : public ZHitmanBaseAction
{
public:
    ZHitmanActionGuiAddItemInInventory(unsigned int, ZItem*);
    virtual bool Execute();

private:
    ZItem* m_item;
};

class ZHitmanActionGuiDropItem : public ZHitmanBaseAction
{
public:
    ZHitmanActionGuiDropItem(unsigned int, ZItem*);
    virtual bool Execute();

private:
    ZItem* m_item;
};

class ZHitmanActionPickLock : public ZHitmanBaseAction
{
public:
    ZHitmanActionPickLock(unsigned int, ZHITMAN2*, ZGEOM*, AnimHeader*, int);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);
    virtual void PostAction();
    virtual ZBoneAnim* GetBoneAnimation() { return m_link; }

private:
    void SendPickLockRequest();

    AnimHeader* m_anim;
    ZHITMAN2* m_owner;
    ZGEOM* m_lock;
    int m_mode;
    ZBoneAnim* m_link;
};

class ZHitmanActionStab : public ZHitmanBaseAction
{
public:
    ZHitmanActionStab(unsigned int, int, ZHITMAN2*, ZLNKWHANDS*, AnimHeader*, AnimHeader*);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);

private:
    bool TryCutThroat();
    void StabSegment(float start, float end, float impact);
    void ExecuteStabNoEnemy();
    void ExecuteStabCloseDistance();
    void ExecuteStabLongDistance();
    void ExecuteCutThroat();
    void ExecuteStabFirstPersonMode();
    void Damage(float*, float*);
    bool HitLocation(float*);
    bool ImpactCallback(ZLNKWHANDS*, const float*, const float*, float);
    void SnapTargetToPos();
    void PlaySound(ZLNKWHANDS*, char*, float, float);

    AnimHeader* m_stab;
    AnimHeader* m_cut;
    ZHITMAN2* m_owner;
    ZLNKWHANDS* m_target;
    int m_sequence;
    int m_mode;
    float m_hand[3];
};

class ZHitmanActionTakeSuit : public ZHitmanBaseAction
{
public:
    ZHitmanActionTakeSuit(unsigned int, ZGEOM*, ZLNKWHANDS*, AnimHeader*);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);

private:
    ZHITMAN2* m_owner;
    AnimHeader* m_anim;
    ZGEOM* m_skin;
};

class ZHitmanActionChangeClothes : public ZHitmanBaseAction
{
public:
    ZHitmanActionChangeClothes(unsigned int, ZGEOM*, ZGEOM*, ZLNKWHANDS*, AnimHeader*);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);

private:
    ZHITMAN2* m_owner;
    AnimHeader* m_anim;
    ZGEOM* m_bundle;
    ZGEOM* m_skin;
};

class ZHitmanActionPlaceItem : public ZHitmanBaseAction
{
public:
    ZHitmanActionPlaceItem(unsigned int, ZLNKWHANDS*, ZIKHAND*, AnimHeader*, ZItemContainer*);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);

private:
    ZItemContainer* m_container;
    ZLNKWHANDS* m_owner;
    ZIKHAND* m_hand;
    AnimHeader* m_anim;
};

class ZHitmanActionStrangulate : public ZHitmanBaseAction
{
    friend struct HeldTargetAction<ZHitmanActionStrangulate>;
public:
    ZHitmanActionStrangulate(unsigned int, unsigned int, ZHITMAN2*, ZIKLNKOBJ*, AnimHeader*, AnimHeader*, AnimHeader*);
    virtual bool Execute();
    virtual bool CallBack();
    virtual bool Update();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);
    virtual void PostAction();

private:
    bool TargetInFront();
    void SendDamageCommand();
    void SnapTargetToPos();
    void StopTarget();

    ZHITMAN2* m_owner;
    ZIKLNKOBJ* m_target;
    AnimHeader* m_strangle;
    AnimHeader* m_tighten;
    AnimHeader* m_miss;
    unsigned int m_mode;
    ZBoneAnim* m_link;
    bool m_stopped;
    float m_pelvis[3];
};

class ZHitmanActionChargeHit : public ZHitmanBaseAction
{
public:
    ZHitmanActionChargeHit(unsigned int, ZHITMAN2*, AnimHeader*, AnimHeader*, AnimHeader*);
    virtual ~ZHitmanActionChargeHit();
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);
    virtual int GetDamageType() const;
    virtual void GetHitFromToSize(float*, float*, float*) const = 0;
    virtual void AdjustForStatus(float*, float*, float*);
    virtual float CalcImpactFrame() const = 0;
    virtual void OnReleaseChargeHit() const {}
    virtual AnimHeader* GetChargeHitAnim() { return m_swing; }
    virtual AnimHeader* GetChargeHitMiss() { return m_miss; }

private:
    bool ImpactCallBack(ZLNKWHANDS*, const float*, const float*, float);
    void PlaySound(ZLNKWHANDS*, char*, float, float);

protected:
    ZHITMAN2* m_owner;
    ZLNKWHANDS* m_target;
    float m_impactFraction;
    AnimHeader* m_tighten;
    AnimHeader* m_swing;
    AnimHeader* m_miss;
    unsigned char m_unknown_0020[4];
    ZBoneAnim* m_link;
    bool m_hit;
    float m_from[3];
    float m_to[3];
};

class ZHitmanActionChargeHitAxe : public ZHitmanActionChargeHit
{
public:
    ZHitmanActionChargeHitAxe(unsigned int, ZHITMAN2*, AnimHeader*, AnimHeader*, AnimHeader*);
    virtual void GetHitFromToSize(float*, float*, float*) const;
    virtual float CalcImpactFrame() const;
};

class ZHitmanActionChargeHitClub : public ZHitmanActionChargeHit
{
public:
    ZHitmanActionChargeHitClub(unsigned int, ZHITMAN2*, AnimHeader*, AnimHeader*, AnimHeader*);
    virtual int GetDamageType() const;
    virtual void GetHitFromToSize(float*, float*, float*) const;
    virtual float CalcImpactFrame() const;
};

// SLUS retains this sibling of the axe and club actions. The retail
// player uses ZHitmanActionPunch directly.
class ZHitmanActionChargeHitPunch : public ZHitmanActionChargeHit
{
public:
    ZHitmanActionChargeHitPunch(unsigned int, ZHITMAN2*, AnimHeader*, AnimHeader*, AnimHeader*);
    virtual int GetDamageType() const;
    virtual void GetHitFromToSize(float*, float*, float*) const;
    virtual float CalcImpactFrame() const;
    virtual void OnReleaseChargeHit() const;
    virtual AnimHeader* GetChargeHitAnim();
    virtual AnimHeader* GetChargeHitMiss();
};

struct HitmanReloadInfo
{
    const char* weapon;
    float times[5];
    const char* anim;
    unsigned int sounds[5];
};

class ZHitmanActionReloadItem : public ZActionReloadItem
{
    enum { ReloadCount = 24 };
    static HitmanReloadInfo m_StaticLookupTable[ReloadCount];
    static HitmanReloadInfo* m_pLookupTable;

public:
    static bool m_bTableInitialized;

    ZHitmanActionReloadItem(unsigned int, ZLNKWHANDS*, ZIKHAND*, AnimHeader*);
    virtual bool Execute();
    virtual bool Update();
    virtual void Save(ZSaveGame&);
    virtual void Load(ZLoadGame&);
    virtual AnimHeader* GetReloadAnim(ZItemTemplateWeapon*);
    static const char* __fastcall GetAnimFor(const char* weapon);

private:
    static void InitLookupTable();
    bool CheckSound(int index, unsigned int& sound);
    struct
    {
        HitmanReloadInfo info;
        unsigned char played;
    } m_reload;
    AnimHeader* m_anim;
};

#pragma pack(pop)

#endif
