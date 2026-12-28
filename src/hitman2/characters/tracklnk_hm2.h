#ifndef REH2_TRACKLNK_HM2_H
#define REH2_TRACKLNK_HM2_H

#include "engine/geomsbase/eventtype.h"
#include "engine/geomsextend/zactor.h"
#include "engine/ref.h"
#include "gameentity.h"
#include "actorfuzzystate.h"
#include "statequeue.h"

struct ZHM2HitEvent;
struct ZHM2Damage;

// Class registration 0x509260, table 0x657910. Field names, access,
// dress-state pointer types and unused return types are provisional.
#pragma pack(push, 1)
class ZTRACKLNKHM2 : public ZActor
{
    friend class ZTrackLnkHM2If;
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x2003e9 };

    static bool s_bLethalChargeHit;
    static bool s_bHitmanIsAli;
    static bool s_bHM2Bomb;

    ZTRACKLNKHM2(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZTRACKLNKHM2();
    virtual void CopyDataBlock(DBLK* block);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void ClassFrameUpdate();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual int ClassCommand(unsigned short command, void* data);

    virtual const char* GetAnimNameFromCollision(SIKBoneCollision*, bool, ZItemTemplateWeapon*);
    void OnHitObject(COLI* collision);
    REF CreateWeapon();
    void ResetWeapon();
    virtual void CalcAnimRemapNames();
    virtual AnimHeader* GetCurrentUBAnim() const;
    virtual void OnSound(REFTAB*);
    virtual void Die();
    virtual void DieByForce(const float*, const float*, float, unsigned int);
    virtual int GetAmmoFor(ZItemWeapon*);
    virtual bool IsDead() const;
    virtual REF GetWeapon() const;
    virtual void SetWeaponTemplate(REF);
    virtual REF GetWeaponTemplate() const;
    virtual void FireWeapon(REF, float);
    virtual void Bite(const char*, float, float);
    virtual void Punch();
    virtual int Slash(AnimHeader*, float, float, float);
    virtual void OnDamage(SHitInfo*);
    virtual void OnDamage(ZHM2Damage*);
    virtual void DamageEvent(ZHM2HitEvent*);
    virtual void CalcDamage(ZHM2HitEvent*, ZHM2Damage*);
    virtual void SetDamageAnim(ZHM2HitEvent*, ZHM2Damage*, ZItemTemplateWeapon*);
    virtual void SetBaseForce(float);
    virtual void PostDie();
    virtual void EnableDrag(bool);
    virtual void DisableDrag(bool);
    virtual void StartDrag(REF);
    virtual void EndDrag();
    virtual void ActivateRagdollOrAnim();
    virtual bool IsDragEnabled() const;
    virtual ZItemTemplate* GetItemTemplate(REF);
    virtual ZItem* CreateItemFromItemTemplate(REF);
    virtual bool ActivateItem(REF);
    virtual bool ConcealItem(REF);
    virtual void EnablePickupClothes();
    virtual void DisablePickupClothes();
    virtual bool IsWearingClothes() const;
    virtual void OnHitmanChangedClothes();
    virtual REF GetHitmanAs();
    virtual const char* GetOriginalDress();
    virtual void FreezeActor(bool);
    virtual void AllowDisable(bool);
    virtual bool MayDisable();
    virtual void SetScriptUBAnim(AnimHeader*, bool);
    virtual bool GetAutoAimTarget();
    virtual void SetAutoAimTarget(bool);
    virtual unsigned int GetClosestCoverPoint(unsigned int, float, bool);
    virtual unsigned int GetClosestCoverPoint(float, float, float, float, bool);
    virtual int GetCoverPointType(unsigned int);
    virtual void ReleaseCoverPoint(unsigned int);
    virtual bool CoverPointsExist();
    virtual bool IsCoverValid(unsigned int, unsigned int);
    virtual void SetHeightPenalty(unsigned int, float, float);
    virtual unsigned int GetClosestAlarmPoint(int, float);
    virtual void ReleaseAlarmPoint(unsigned int);
    virtual int GetAlarmPointType(unsigned int);

private:
    ActorFuzzyState m_fuzzy;
    unsigned short m_takeClothes;
    unsigned short m_changedClothes;
    unsigned short m_changeNude;
    unsigned short m_damage;
    unsigned short m_projectileHit;
    unsigned short m_scriptEvent;
    unsigned short m_dragStart;
    unsigned short m_dragEnd;
    unsigned short m_changeMesh;
    unsigned short m_hitObject;
    REF m_hitmanAs;
    REF m_nude;
    unsigned char m_unknown_074e[4];
    char* m_originalDress;
    unsigned char m_unknown_0756[4];
    REF m_weapon;
    REF m_weaponTemplate;
    REF m_dragger;
    int m_dragBone;
    int m_dragParticle;
    PStateQueue m_goals;
    AnimHeader* m_punchHand[2];
    AnimHeader* m_punchRifle[2];
    AnimHeader* m_carryTray;
    AnimHeader* m_holdBox;
    AnimHeader* m_holdPizza;
    AnimHeader* m_dieForward;
    AnimHeader* m_dieBackward;
    AnimHeader* m_scriptUBAnim;
    union
    {
        unsigned char m_flags[2];
        struct
        {
            unsigned char m_useScriptUBAnim : 1;
            unsigned char m_bloodChecked : 1;
            unsigned char m_wearingClothes : 1;
            unsigned char m_takeClothesAction : 1;
            unsigned char m_dragEnabled : 1;
            unsigned char m_pickupClothes : 1;
            unsigned char m_autoAimTarget : 1;
            unsigned char m_lockUBAnim : 1;
            unsigned char m_frozen : 1;
            unsigned char m_allowDisable : 1;
            unsigned char m_bodyReported : 1;
            unsigned char m_bodyUnconscious : 1;
            unsigned char m_weaponCreated : 1;
        };
    };
    float m_baseForce;
    ZBoneAnim* m_deathTrack;
    GameEntity m_bloodEntity;
};
#pragma pack(pop)

inline void ZTRACKLNKHM2::SetBaseForce(float force)
{
    m_baseForce = force;
}

inline bool ZTRACKLNKHM2::IsDead() const
{
    return GetActorState() == Inactive;
}

inline bool ZTRACKLNKHM2::IsDragEnabled() const
{
    return m_dragEnabled;
}

inline bool ZTRACKLNKHM2::IsWearingClothes() const
{
    return m_wearingClothes;
}

inline REF ZTRACKLNKHM2::GetHitmanAs()
{
    return m_hitmanAs;
}

inline const char* ZTRACKLNKHM2::GetOriginalDress()
{
    return m_originalDress;
}

inline void ZTRACKLNKHM2::FreezeActor(bool value)
{
    m_frozen = value;
}

inline void ZTRACKLNKHM2::AllowDisable(bool value)
{
    m_allowDisable = value;
    if (!m_allowDisable)
        EnableClassCall(EventType::FrameUpdate, 0);
}

inline bool ZTRACKLNKHM2::MayDisable()
{
    return m_allowDisable;
}

inline bool ZTRACKLNKHM2::GetAutoAimTarget()
{
    return m_autoAimTarget;
}

inline void ZTRACKLNKHM2::SetAutoAimTarget(bool value)
{
    m_autoAimTarget = value;
}

#endif
