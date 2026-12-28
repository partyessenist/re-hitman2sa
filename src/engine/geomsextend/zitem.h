#ifndef REH2_ZITEM_H
#define REH2_ZITEM_H

#include "engine/geomsbase/zgroup.h"
#include "engine/ref.h"
#include "engine/timetype.h"

class CAction;
class ZItem;
class ZItemState;
class ZItemWeapon;
class LINKSORTREFTAB;
class CCom;

// SLUS signatures name these enum types. Values follow the Hands, State
// and Operation parameter order in both executables. The C++ spellings
// are inferred. For enumbits, the enum values are indices into the mask.
enum ITEMSTATE { IS_NORMAL, IS_HIDE, IS_SHOW, IS_ACTIVATE, IS_ACTIVATE2, IS_EXTRA1, IS_EXTRA2 };
enum WEAPONOPERATION { WO_MANUAL, WO_SEMIAUTO, WO_FULLAUTO, WO_FULLAUTO3 };
enum ITEMHANDS { IH_NONE, IH_ONEHANDED, IH_TWOHANDED };

// TypeID is a provisional name for the geometry type passed to ZGEOMCLASSINFO.
#pragma pack(push, 1)
// Packed Windows template. The state table stores pairs of state and geometry reference.
class ZItemTemplate : public ZGROUP
{
public:
    enum { TypeID = 0x1007d3 };
    enum { Small, Large };

    ZItemTemplate(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZItemTemplate();
    virtual void ClassInit();
    virtual void CopyData(const ZGEOM* source);
    virtual ZItem* CreateItem(ZGROUP* parent);
    virtual const char* GetItemClassName() const;
    virtual REF GetInventoryPicture() const;
    virtual REF GetPointerPicture() const;
    virtual REF GetPointerContextPicture() const;
    virtual void SetInventoryPicture(REF ref);
    virtual void StateNotify(ZGEOM* geom, int mask);
    virtual void SetStates(CCom* params);
    virtual bool ModifyState(CCom* params);
    virtual void SetStateGeometry(ZItem* item, ZGEOM* geom);
    virtual REFTAB* GetAvailableStates() const;
    virtual REFTAB* GetStates() const;
    virtual bool CheckStateExists(ITEMSTATE state, const char* name);
    virtual void FindStateGeoms(REFTAB* result, ITEMSTATE state, const char* name);
    virtual void FindMainState(REFTAB* result);
    virtual ITEMHANDS GetItemHands() const;
    virtual void SetItemHands(ITEMHANDS hands);
    virtual int GetItemSize() const;
    virtual ZGEOM* GetMainPos();
    virtual ZGEOM* GetCenterPos();
    virtual ZGEOM* GetCameraPos();
    virtual unsigned int GetMaterial();
    virtual void CopyDataBlock(DBLK* block);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);

    ITEMHANDS m_hands;
    int m_size;
    REF m_inventoryPicture;
    REF m_pointerPicture;
    REF m_pointerContextPicture;
    REFTAB* m_states;
    unsigned short m_setStateMsg;
    unsigned short m_getAnimNameMsg;
    unsigned int m_material;
};

// Partial Windows layout. Field names are provisional.
class ZItem : public ZGROUP
{
public:
    enum { TypeID = 0x1007d1 };

    ZItem(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZItem();
    virtual bool HasOwnerDraw() { return true; }
    virtual void OwnerDraw(ZBaseGeom* owner, unsigned int id, ZRender* render, ZCAMERA* camera,
        const float* matrix, const float* position, const void* data);
    virtual void ClassInit2();
    CAction* GetAction(unsigned int type);
    void InitPickup();
    ZROOM* FindAttachRoom(ZBaseGeom* geom);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void ClassFrameUpdate();
    virtual ITEMSTATE GetState() const;
    virtual int ClassCommand(unsigned short command, void* data);
    virtual bool SetState(ITEMSTATE state, CCom* data);
    virtual void Place(const float* matrix, const float* position);
    virtual REF SetMain(REF ref);
    virtual ZGEOM* GetMain();
    void GetItemRootTM(float* matrix, float* position);
    void GetMainItemRootTM(float* matrix, float* position);
    virtual void GetMainMatPos(float* matrix, float* position);
    virtual REF SetItemTemplate(REF ref);
    virtual ZItemTemplate* GetItemTemplate() const;
    virtual bool VerifyItemTemplate(const ZItemTemplate* info) const;
    bool RemoveItemFromOwner();
    virtual REF SetItemOwner(REF ref, ZGROUP* parent, bool notify);
    virtual ZGEOM* GetItemOwner();
    virtual void EnablePickup(bool enable);
    virtual SREF PlaySound(unsigned int id);

    virtual void EnableItemFrameUpdate();
    virtual void DisableItemFrameUpdate();
    virtual ZBaseGeom* Clear(const char* type);
    virtual ZGEOM* GetMarkedGeom(const char* name);
    virtual void AddActivate(ZItemState* state, TIMETYPE time);
    virtual void AddDeactivate(REF ref, TIMETYPE time);
    virtual void UpdateActivate();
    virtual void UpdateDeactivate();

    ITEMSTATE m_state;
    REF m_template;
    REF m_owner;
    REF m_main;
    REFTAB* m_autoRemoveGeoms;
    REFTAB* m_reusableGeoms;
    LINKSORTREFTAB* m_deactivate;
    LINKSORTREFTAB* m_activate;
    unsigned short m_setState;
    unsigned short m_availableStates;
    unsigned short m_setItem;
};

class ZItemTemplateContainer : public ZItemTemplate
{
public:
    enum { TypeID = 0x1007d9 };

    ZItemTemplateContainer(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZItemTemplateContainer();
    virtual const char* GetItemClassName() const;
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual bool CanContainItem(const ZItem* item) const;
    virtual REFTAB* GetValidItems();

    REFTAB* m_validItems;
};

class ZItemContainer : public ZItem
{
public:
    enum { TypeID = 0x1007da };

    ZItemContainer(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZItemContainer();
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void ClassInit2();
    virtual REF SetItemOwner(REF ref, ZGROUP* parent, bool notify);
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void ClassFrameUpdate();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual bool HasOwnerDraw() { return true; }
    virtual void OwnerDraw(ZBaseGeom* owner, unsigned int id, ZRender* render, ZCAMERA* camera,
        const float* matrix, const float* position, const void* data);
    virtual bool VerifyItemTemplate(const ZItemTemplate* info) const;
    virtual void InsertItem(REF ref);
    virtual void RemoveItem(REF ref);
    virtual REFTAB* GetContainedItems() const;

    unsigned int m_unknown_0082;
    unsigned short m_removeItem;
    REFTAB* m_containedItems;
    bool m_placeActions;

private:
    void EnableContainedPickup(bool enable);
};

class ZItemButton : public ZItem
{
public:
    enum { TypeID = 0x1007d7 };

    ZItemButton(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZItemButton();
    virtual void CopyDataBlock(DBLK* block);
    virtual int ClassCommand(unsigned short command, void* data);

    REF m_target;
    unsigned short m_message;
};

#pragma pack(pop)

// Partial interfaces used by animation, item actions and audio.
#pragma pack(push, 1)
class ZItemAmmo : public ZItem
{
public:
    enum { TypeID = 0x1007d8 };

    ZItemAmmo(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZItemAmmo();
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual bool VerifyItemTemplate(const ZItemTemplate* info) const;
    virtual int GetNrProjectiles() const;
    virtual void SetNrProjectiles(int count);
    virtual void AddNrProjectiles(int count);
    virtual void SubNrProjectiles(int count);
    virtual void EnableItemFrameUpdate();
    virtual void DisableItemFrameUpdate();

    int m_nrProjectiles;
};

class ZItemTemplateAmmo : public ZItemTemplate
{
public:
    enum { TypeID = 0x1007d5 };

    // SLUS names AMMOTYPE. The inferred C++ names follow the Type parameter.
    enum AMMOTYPE
    {
        AmmoNone, AmmoDart, AmmoPistol, AmmoSMG, Ammo556, Ammo762, AmmoMG,
        AmmoMagnum, AmmoSniper, AmmoShotgun, Ammo50, Ammo22, AmmoDosage
    };

    ZItemTemplateAmmo(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZItemTemplateAmmo();
    virtual const char* GetItemClassName() const;
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual void SetStates(CCom* params);
    virtual int GetDefaultProjectilesPerMagazine() const;
    virtual int GetProjectilesPerShot() const;
    virtual float GetNearDamage() const;
    virtual float GetFarDamage() const;
    virtual unsigned int GetAmmoType() const;
    virtual bool IsHeavyCaliber() const;
    virtual ZGEOM* GetProjectile() const;
    virtual ZGEOM* GetCartridge() const;
    virtual ZGEOM* GetProjectileInstance();
    virtual ZGEOM* GetCartridgeInstance();

    int m_defaultProjectiles;
    int m_projectilesPerShot;
    float m_nearDamage;
    float m_farDamage;
    AMMOTYPE m_ammoType;
    REF m_projectile;
    REF m_cartridge;
    struct Instances
    {
        bool NeedsCopy() const { return !refs[next]; }
        void Duplicate(ZGEOM* geom);
        ZGEOM* Next();

        REF* refs;
        int count;
        int next;
    };

    Instances m_projectiles;
    Instances m_cartridges;
};

class ZItemTemplateWeapon : public ZItemTemplate
{
public:
    enum { TypeID = 0x1007d4 };

    // Values follow the shared Type parameter. C++ names are inferred.
    enum
    {
        Pistol, Revolver, SubMachineGun, MachineGun, Rifle, PumpGun,
        ShotGun, RocketLauncher, Knife, Piano, Other, Grenade
    };

    ZItemTemplateWeapon(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZItemTemplateWeapon();
    virtual void CopyDataBlock(DBLK* block);
    virtual float GetRecoil() const;
    virtual bool CanHaveMagazines() const;
    virtual bool CanFireProjectiles() const;
    virtual bool HasSniperMode() const;
    virtual int GetWeaponType() const;
    virtual unsigned int GetWeaponOperations() const;
    virtual float GetTimeBetweenShots() const;
    virtual int GetPitchChange() const;
    virtual ZItemTemplateAmmo* GetAmmoTemplate(int index) const;
    virtual float GetMuzzleVelocity() const;
    virtual float GetNearRange() const;
    virtual float GetFarRange() const;
    virtual float GetPrecisionDegrees() const;
    virtual int GetDefaultProjectilesPerMagazine() const;
    virtual WEAPONOPERATION SelectNextWeaponOperation(WEAPONOPERATION) const;
    virtual float CalcDamage(ZItemWeapon*, float) const;
    virtual float CalcImpact(ZItemWeapon*, float) const;
    virtual REFTAB* GetWeaponParts();
    virtual ZGEOM* GetMuzzleFire() const;
    virtual ZGEOM* GetMuzzleSmoke() const;
    virtual ZGEOM* GetMuzzleLight() const;

    virtual const char* GetItemClassName() const;
    virtual unsigned int GetSoundPull() const;
    virtual unsigned int GetSoundHolster() const;
    virtual unsigned int GetSoundShot() const;
    virtual unsigned int GetSoundEmpty() const;
    virtual unsigned int GetSoundChamber() const;
    virtual unsigned int GetSoundClipIn() const;
    virtual unsigned int GetSoundClipOut() const;
    virtual unsigned int GetSoundOpen() const;
    virtual unsigned int GetSoundClose() const;
    virtual unsigned int GetSoundLoad() const;
    virtual unsigned int GetSoundHammer() const;
    virtual unsigned int GetSoundChamberClick() const;
    virtual void SetStates(CCom* params);
    virtual bool ModifyState(CCom* params);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual void CopyData(const ZGEOM* source);

    unsigned short m_setQuality;
    unsigned short m_setOrgMatrix;
    unsigned short m_setOrgPosition;
    unsigned short m_setOverlay;
    unsigned int m_soundPull;
    unsigned int m_soundHolster;
    unsigned int m_soundShot;
    unsigned int m_soundEmpty;
    unsigned int m_soundChamber;
    unsigned int m_soundClipIn;
    unsigned int m_soundClipOut;
    unsigned int m_soundOpen;
    unsigned int m_soundClose;
    unsigned int m_soundLoad;
    unsigned int m_soundHammer;
    unsigned int m_soundChamberClick;
    unsigned int m_operations;
    int m_weaponType;
    REFTAB* m_ammo;
    int m_projectiles;
    float m_velocity;
    float m_precision;
    float m_near;
    float m_far;
    float m_damage;
    float m_impact;
    float m_timeBetweenShots;
    bool m_canFireProjectiles;
    bool m_canHaveMagazines;
    bool m_sniper;
    REFTAB* m_weaponParts;
    REF m_muzzle;
    int m_soundSet;
    int m_pitchChange;
    float m_matrix[9];
    float m_pos[3];
    int m_unknown_0123;
    int m_unknown_0127;
};

class ZItemWeapon : public ZItem
{
public:
    enum { TypeID = 0x1007d2 };

    ZItemWeapon(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZItemWeapon();
    virtual bool HasOwnerDraw() { return true; }
    virtual void OwnerDraw(ZBaseGeom* owner, unsigned int id, ZRender* render, ZCAMERA* camera,
        const float* matrix, const float* position, const void* data);
    virtual void ClassInit2();
    virtual void ClassFrameUpdate();
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual bool SetState(ITEMSTATE state, CCom* data);
    virtual SREF PlaySound(unsigned int id);
    virtual int ClassCommand(unsigned short command, void* data);
    virtual bool VerifyItemTemplate(const ZItemTemplate* info) const;
    virtual void SetAmmoTemplate(ZItemTemplateAmmo* ammo);
    virtual ZItemTemplateAmmo* GetAmmoTemplate() const;
    virtual void SetTarget(const float* position);
    virtual bool GetTarget(float* position) const;
    virtual WEAPONOPERATION GetWeaponOperation() const;
    virtual void SetWeaponOperation(WEAPONOPERATION operation);
    virtual void SelectNextWeaponOperation();
    virtual void GetFirePosition(float* matrix, float* position);
    virtual float GetPrecisionDegrees() const;
    virtual void SetExtraPrecisionDegrees(float degrees);
    virtual ZGEOM* GetMuzzleExitPos();
    virtual REF GetMuzzleLight() const;
    virtual ZItemTemplateWeapon* GetWeaponTemplate() const;
    virtual bool GetBulletInChamber() const;
    virtual void SetBulletInChamber(bool enabled);
    virtual int GetProjectilesInMagazine() const;
    virtual void SetProjectilesInMagazine(int count);
    virtual int GetProjectilesPerMagazine() const;
    virtual bool ScopeReady();
    virtual void ScopeFire();
    virtual void PlayHalfVolume(bool half);
    virtual void SetFireBlocked(bool blocked);
    virtual void ReloadStart();
    virtual void ReloadEnd();
    virtual void ChamberStart();
    virtual void ChamberEnd();
    virtual void FireStart();
    virtual void FireEnd();
    virtual void FireRound();
    virtual ZGEOM* CopyGeom(ZGEOM* source, ZGEOM* transform, ZGROUP* parent, bool active);

    float m_extraPrecision;
    float m_target[3];
    REF m_ammo;
    int m_inMagazine;
    int m_unknown_009a;
    int m_rounds;
    TIMETYPE m_lastShot;
    bool m_halfVolume;
    WEAPONOPERATION m_operation;
    REF m_muzzleExit;
    REF m_cartridgeEject;
    REF m_muzzleSmoke;
    SREF m_shotSound;
    REFTAB* m_parts;
    REF m_muzzleFire;
    REF m_smokeController;
    unsigned int m_smokeIndex;
    REF m_muzzleLight;
    float m_lightPosition[3];
    REF m_slide;
    REF m_clip;
    unsigned short m_activate;
    unsigned short m_setPosition;
    unsigned short m_setVelocity;
    unsigned short m_frameStart;
    unsigned short m_frameEnd;
    bool m_unknown_00ed;
    bool m_chamber;
    bool m_reloading;
    bool m_chambering;
    bool m_firing;
    bool m_notReady;
    bool m_unknown_00f3;
    bool m_blocked;
};

#pragma pack(pop)

inline const char* ZItemTemplate::GetItemClassName() const
{
    return "ZItem";
}

inline REFTAB* ZItemTemplate::GetStates() const
{
    return m_states;
}

inline ITEMHANDS ZItemTemplate::GetItemHands() const
{
    return m_hands;
}

inline void ZItemTemplate::SetItemHands(ITEMHANDS hands)
{
    m_hands = hands;
}

inline int ZItemTemplate::GetItemSize() const
{
    return m_size;
}

inline ITEMSTATE ZItem::GetState() const
{
    return m_state;
}

inline const char* ZItemTemplateWeapon::GetItemClassName() const
{
    return "ZItemWeapon";
}

inline REFTAB* ZItemTemplateWeapon::GetWeaponParts()
{
    return m_weaponParts;
}

inline unsigned int ZItemTemplateWeapon::GetSoundPull() const
{
    return m_soundPull;
}

inline unsigned int ZItemTemplateWeapon::GetSoundHolster() const
{
    return m_soundHolster;
}

inline unsigned int ZItemTemplateWeapon::GetSoundShot() const
{
    return m_soundShot;
}

inline unsigned int ZItemTemplateWeapon::GetSoundEmpty() const
{
    return m_soundEmpty;
}

inline unsigned int ZItemTemplateWeapon::GetSoundChamber() const
{
    return m_soundChamber;
}

inline unsigned int ZItemTemplateWeapon::GetSoundClipIn() const
{
    return m_soundClipIn;
}

inline unsigned int ZItemTemplateWeapon::GetSoundClipOut() const
{
    return m_soundClipOut;
}

inline unsigned int ZItemTemplateWeapon::GetSoundOpen() const
{
    return m_soundOpen;
}

inline unsigned int ZItemTemplateWeapon::GetSoundClose() const
{
    return m_soundClose;
}

inline unsigned int ZItemTemplateWeapon::GetSoundLoad() const
{
    return m_soundLoad;
}

inline unsigned int ZItemTemplateWeapon::GetSoundHammer() const
{
    return m_soundHammer;
}

inline unsigned int ZItemTemplateWeapon::GetSoundChamberClick() const
{
    return m_soundChamberClick;
}

inline float ZItemWeapon::GetPrecisionDegrees() const
{
    return GetWeaponTemplate()->GetPrecisionDegrees() + m_extraPrecision;
}

inline void ZItemWeapon::SetExtraPrecisionDegrees(float degrees)
{
    m_extraPrecision = degrees;
}

inline REF ZItemWeapon::GetMuzzleLight() const
{
    return m_muzzleLight;
}

inline ZItemTemplateWeapon* ZItemWeapon::GetWeaponTemplate() const
{
    return static_cast<ZItemTemplateWeapon*>(GetItemTemplate());
}

inline bool ZItemWeapon::GetBulletInChamber() const
{
    return m_chamber;
}

inline void ZItemWeapon::SetFireBlocked(bool blocked)
{
    m_blocked = blocked;
}

inline const char* ZItemTemplateAmmo::GetItemClassName() const
{
    return "ZItemAmmo";
}

inline int ZItemTemplateAmmo::GetProjectilesPerShot() const
{
    return m_projectilesPerShot;
}

inline const char* ZItemTemplateContainer::GetItemClassName() const
{
    return "ZItemContainer";
}

inline REFTAB* ZItemTemplateContainer::GetValidItems()
{
    return m_validItems;
}

// Keep the cast and reference evaluation at the call site. A by-value
// wrapper changes VC6 scheduling on item fields. A const reference
// changes TransferItem and ControlUseOneAlone.
#define REH2_RESOLVE_ITEM(ref) (static_cast<ZItem*>(g_pSysInterface->m_engine->GeomRefToPtr((ref))))

#endif
