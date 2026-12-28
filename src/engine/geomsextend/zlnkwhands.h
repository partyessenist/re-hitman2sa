#ifndef REH2_ZLNKWHANDS_H
#define REH2_ZLNKWHANDS_H

#include "zctrliklnkobj.h"
#include "zitem.h"

class CInventory;

// The PS2 signatures give both type names. Enumerator names are provisional.
enum HANDPICKUP { HANDPICKUP_0 };
enum HANDSPICKUP { HANDSPICKUP_0 };

#pragma pack(push, 1)
// Class and method identities come from the PS2 table. Member names are provisional.
class ZIKHAND
{
public:
    ZIKHAND(unsigned int bone, const ZIKLNKOBJ* owner);
    virtual bool Save(ZSaveGame* game, const ZIKLNKOBJ* owner);
    virtual bool Load(ZLoadGame* game, const ZIKLNKOBJ* owner);
    virtual REF AttachItem(ZIKLNKOBJ* owner, REF item);
    virtual void SlipItem(ZIKLNKOBJ* owner);
    virtual ZItem* GetItem() const;
    virtual int GetItemType() const;
    virtual void Reset();
    void GetOffset(float* offset, ZItem* item);
    void PlaceItem(ZIKLNKOBJ* owner, ZItem* item);
    virtual void SetTarget(ZIKLNKOBJ* owner, const float* matrix, const float* position,
                           float time, ZTARGET::CallBack callback);

private:
    friend class ZLNKWHANDS;
    friend class ZActionGetItem;
    friend class ZActionPutItem;
    friend class ZActionPickupItem;
    friend class ZHitmanActionPlaceItem;
    friend class ZActionDropItem;
    friend class ZActionSwapItems;
    friend class ZActionPushButton;
    ZTARGET m_target;
    REF m_item;
    bool m_attached;
    unsigned int m_bone;
    float m_offset[3];
    unsigned short m_message;
};

// Inferred queue selectors. Chamber and reload use opposite hand orders.
struct HandAction
{
    enum
    {
        PushLeft = 1,
        PushRight = 2,
        PickupLeft = 3,
        PickupRight = 4,
        PutLeft = 5,
        PutRight = 6,
        GetLeft = 7,
        GetRight = 8,
        DropLeft = 9,
        DropRight = 10,
        SwapItems = 11,
        ReloadLeft = 12,
        ReloadRight = 13,
        ChamberRight = 14,
        ChamberLeft = 15
    };
};

// Windows registration size and inherited dispatch range.
class ZLNKWHANDS : public ZCTRLIKLNKOBJ
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x200073 };

    ZLNKWHANDS(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZLNKWHANDS();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void ClassInit();
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void CopyDataBlock(DBLK* block);
    virtual unsigned int BoneAnimCallBackToId(BoneAnimCallBack);
    virtual BoneAnimCallBack BoneAnimIdToCallBack(unsigned int);
    virtual void Reset();
    virtual void UpdateTargets();
    virtual void ResetTargets();
    virtual void RemoveTargets();
    virtual ZLnkAction* CreateLnkAction(unsigned int id);
    void ActionPickupItem(ZItem* item, unsigned int id, ZLNKWHANDS* owner,
                          ZIKHAND* hand, AnimHeader* anim, bool full);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual void Load2();
    virtual void ClassInit2();
    virtual void CalcAnimRemapNames();
    virtual bool CheckRHandFireTarget();
    virtual unsigned int GetRHandFireTarget();
    virtual void SetAimInPosition(bool enabled);
    bool IsAimInPosition() const { return m_aimInPosition; }
    virtual void AddAction(int action, unsigned int geom);
    virtual const char* GetAnimNameFromCollision(SIKBoneCollision* collision, bool big,
                                                 ZItemTemplateWeapon* info);
    float GetDamageMultForBone(unsigned char part) const;
    void SetDamageMultForBone(unsigned char part, float value);
    virtual CInventory* GetInventoryList() const;
    virtual void ReloadItem(ZItem* item);
    virtual void LetItemFall(ZItem* item);
    // Inferred results consumed by ClassCommand. PickupNoQueue also
    // covers actions that ControlPickup has already added itself.
    enum PickupPlan
    {
        PickupNoQueue = 0,
        PickupLeft = 1,
        PickupRight = 2,
        PickupBySide = 3,
        PickupLeftThenPut = 4,
        PickupRightThenPut = 5,
        PickupRightThenSwap = 6
    };
    virtual int ControlPickup(ZItem* item);
    virtual void ControlUseOneExtra(unsigned int);
    virtual void ControlUseOneAlone(unsigned int ref);
    virtual void ControlUseTwo(unsigned int, unsigned int);
    virtual void ControlDrop(ZItem* item);
    virtual void ControlPushButton(ZGEOM* button);
    virtual int GetPickupAction(HANDPICKUP&, HANDPICKUP&, HANDSPICKUP&, ITEMHANDS, ITEMHANDS, ITEMHANDS, bool) const;
    virtual void ModifyPickupAction(ITEMHANDS&, ITEMHANDS&, ITEMHANDS&, ZItemTemplate*) const;
    virtual AnimHeader* GetAimAnim() const;
    virtual bool OnlyVerticalAim() const;
    virtual void RemoveLHandIKTarget(float time, ZTARGET::CallBack callback);
    virtual void RemoveRHandIKTarget(float time, ZTARGET::CallBack callback);
    virtual bool UpdateAimTarget();
    virtual void SetAimTarget(const float* position, float time, ZTARGET::CallBack callback);
    virtual void SetAimTarget(unsigned int geom, const float* position, float time, ZTARGET::CallBack callback);
    virtual void RemoveAimTarget(float time, ZTARGET::CallBack callback);
    virtual void FreezeAimTarget();
    virtual void DisableAim();
    virtual void EnableAim();
    virtual bool GetAimTarget(float* position);
    void SetWeaponPrecision(float degrees);
    virtual bool IsAiming() const;
    virtual void FireShotNotify();
    virtual void SetHitAnimation(const char* name);
    virtual void UseItem(ZItem* item, int type);
    virtual void DropItem(ZItem* item);
    virtual void PickupItem(ZItem* item);
    virtual void PushButton(ZGEOM* button);
    virtual void Reload(ZItem* item);
    virtual void Chamber(ZItem* item);
    virtual void PerformDrop(ZItem* item);
    virtual ZIKHAND* GetRHand();
    virtual ZIKHAND* GetLHand();
    unsigned int GetAttachedItemBoneId(ZItem* item);
    virtual ZItem* GetLHandItem() const;
    virtual ZItem* GetRHandItem() const;
    virtual ZItemWeapon* GetLHandWeapon() const;
    virtual ZItemWeapon* GetRHandWeapon() const;
    virtual int GetRHandItemType() const;
    virtual int GetLHandItemType() const;
    virtual void SetRHandItemState(ITEMSTATE state);
    virtual void SetLHandItemState(ITEMSTATE state);
    virtual void AttachRHandItem(unsigned int ref);
    virtual void AttachLHandItem(unsigned int ref);
    virtual void SetDialog(bool dialog);
    virtual bool GetDialog() const;
    virtual void DialogListen(int index);
    virtual void DialogTalk(int index);
    virtual void SlipRHandItem();
    virtual void SlipLHandItem();
    virtual void ForceLHandItem(ZItem* item, bool flag);
    virtual void ForceRHandItem(ZItem* item, bool flag);
    virtual void DestroyRHandItem();
    virtual void DestroyLHandItem();
    virtual void EmptyHands();
    virtual ZItemAmmo* GetInventoryAmmoFor(ZItemWeapon* item);
    virtual int GetAmmoFor(ZItemWeapon* item);
    virtual void SetAmmoFor(ZItemWeapon* item, int count);
    virtual void SetLHandIKTarget(const float*, const float*, float, ZTARGET::CallBack);
    virtual void SetRHandIKTarget(const float*, const float*, float, ZTARGET::CallBack);
    virtual void UpdateItemActions();
    virtual void CallBackItemAction();

protected:
    // Selector shared by the reconstructed hand helpers.
    enum HandSide { LeftHand, RightHand };
    inline void AttachForcedItem(ZItem* item, HandSide side);

private:
    inline void ReleaseRightItem();
    ZIKHAND& HandForDrop(HandSide side) { return side == RightHand ? m_right : m_left; }
    inline void DropPreviousItem(HandSide side);
    friend class ZHM2Camera1stp;
    float m_recoil;
protected:
    const char* m_hitAnimation;
private:
    AnimHeader* m_pullItem[2];
    AnimHeader* m_pullGun[2];
    AnimHeader* m_putGunA[2];
    AnimHeader* m_putGunB[2];
protected:
    AnimHeader* m_dropItem[2];
    AnimHeader* m_pickUp[2];
private:
    AnimHeader* m_action[2];
    AnimHeader* m_swapHands;
    AnimHeader* m_reload[4];
    AnimHeader* m_listen[4];
    AnimHeader* m_talk[4];
protected:
    AnimHeader* m_reloadPumpgun;
private:
    AnimHeader* m_reloadRpg;
protected:
    AnimHeader* m_pointRight;
private:
    unsigned short m_calcMats;
protected:
    unsigned short m_pushButton;
    unsigned short m_drop;
    unsigned short m_use;
    unsigned short m_pickup;
    unsigned short m_canPickup;
    unsigned short m_reloadMessage;
    ZTARGET m_aim;
private:
    AnimHeader* m_chamber[6];
    AnimHeader* m_getItem;
    AnimHeader* m_aimAnims[4];
    ZIKHAND m_left;
    ZIKHAND m_right;
    bool m_dialog;
    float m_aimPosition[3];
    float m_aimTarget[3];
    float m_targetVelocity[3];
    float m_lastAimTime;
    float m_muzzleVelocity;
    float m_extraPrecision;
    bool m_aimDisabled;
    bool m_aimInPosition;
protected:
    // GetInventoryAmmoFor calls CInventory::GetItemFromItemTemplate
    // through this pointer. The getter returns it unchanged.
    CInventory* m_inventoryList;
    float m_damageMult[10];
};
#pragma pack(pop)

inline CInventory* ZLNKWHANDS::GetInventoryList() const
{
    return m_inventoryList;
}

inline bool ZLNKWHANDS::IsAiming() const
{
    return m_aim.IsEnabled() && !m_aim.Removing();
}

inline void ZLNKWHANDS::SetHitAnimation(const char* name)
{
    m_hitAnimation = name;
}

inline ZIKHAND* ZLNKWHANDS::GetRHand()
{
    return &m_right;
}

inline ZIKHAND* ZLNKWHANDS::GetLHand()
{
    return &m_left;
}

inline bool ZLNKWHANDS::GetDialog() const
{
    return m_dialog;
}

inline bool ZLNKWHANDS::OnlyVerticalAim() const
{
    return false;
}

#endif
