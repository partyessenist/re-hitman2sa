#ifndef REH2_ZLNKWHANDSACTIONS_H
#define REH2_ZLNKWHANDSACTIONS_H

#include "ziklnkobjactions.h"
#include "engine/timetype.h"

class ZLNKWHANDS;
class ZIKHAND;
class ZItem;
class ZItemWeapon;
class ZItemTemplateWeapon;
class ZGEOM;
struct AnimHeader;

class ZActionGetItem : public ZLnkAction
{
public:
    ZActionGetItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand,
                   AnimHeader* first, AnimHeader* second);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame& game);
    virtual void Load(ZLoadGame& game);
    void SetItem(ZItem* item);

private:
    ZItem* m_item;
    ZLNKWHANDS* m_owner;
    ZIKHAND* m_hand;
    AnimHeader* m_first;
    AnimHeader* m_second;
};

class ZActionPutItem : public ZLnkAction
{
public:
    ZActionPutItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand,
                   AnimHeader* first, AnimHeader* second);
    virtual bool Execute();
    virtual bool CallBack();

private:
    ZLNKWHANDS* m_owner;
    ZIKHAND* m_hand;
    AnimHeader* m_first;
    AnimHeader* m_second;
};

#pragma pack(push, 1)
class ZActionPickupItem : public ZLnkAction
{
public:
    ZActionPickupItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand, AnimHeader* anim, bool full);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame& game);
    virtual void Load(ZLoadGame& game);
    void SetItem(ZItem* item);

private:
    ZItem* m_item;
    ZLNKWHANDS* m_owner;
    ZIKHAND* m_hand;
    ZGEOM* m_previousOwner;
    bool m_full;
    AnimHeader* m_anim;
};
#pragma pack(pop)

class ZActionDropItem : public ZLnkAction
{
public:
    ZActionDropItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand, AnimHeader* anim);
    virtual bool Execute();
    virtual bool CallBack();

private:
    ZLNKWHANDS* m_owner;
    ZIKHAND* m_hand;
    AnimHeader* m_anim;
};

class ZActionSwapItems : public ZLnkAction
{
public:
    ZActionSwapItems(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* first,
                     ZIKHAND* second, AnimHeader* anim);
    virtual bool Execute();
    virtual bool CallBack();

private:
    ZLNKWHANDS* m_owner;
    ZIKHAND* m_first;
    ZIKHAND* m_second;
    AnimHeader* m_anim;
};

class ZActionPushButton : public ZLnkAction
{
public:
    ZActionPushButton(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand, AnimHeader* anim);
    virtual bool Execute();
    virtual bool CallBack();
    virtual void Save(ZSaveGame& game);
    virtual void Load(ZLoadGame& game);
    void SetItem(ZItem* item);

private:
    ZItem* m_item;
    ZLNKWHANDS* m_owner;
    ZIKHAND* m_hand;
    AnimHeader* m_anim;
};

// Both actions store the pump gun before the shotgun. Constructor
// arguments and saved selection IDs instead put the shotgun first.
class ZActionReloadItem : public ZLnkAction
{
public:
    ZActionReloadItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand,
                      AnimHeader* gun, AnimHeader* rifle, AnimHeader* shotgun,
                      AnimHeader* pumpgun, AnimHeader* rpg);
    virtual bool Execute();
    virtual bool Update();
    virtual void Save(ZSaveGame& game);
    virtual void Load(ZLoadGame& game);
    virtual AnimHeader* GetReloadAnim(ZItemTemplateWeapon* info);
    virtual unsigned int GetReloadAnimId(AnimHeader* anim);
    virtual AnimHeader* GetReloadAnimFromId(unsigned int id);
    virtual float GetStartTime() { return m_start.secs * (1.0f / 1024.0f); }
    virtual ZIKHAND* GetHand() { return m_hand; }

private:
    friend class ZHitmanActionReloadItem;
    void ReloadWeapon(ZItemWeapon* item);

    ZLNKWHANDS* m_owner;
    ZIKHAND* m_hand;
    AnimHeader* m_gun;
    AnimHeader* m_rifle;
    AnimHeader* m_pumpgun;
    AnimHeader* m_shotgun;
    AnimHeader* m_rpg;
    AnimHeader* m_selected;
    TIMETYPE m_start;
};

class ZActionChamberItem : public ZLnkAction
{
public:
    ZActionChamberItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand,
                       AnimHeader* gun, AnimHeader* rifle, AnimHeader* shotgun,
                       AnimHeader* pumpgun, AnimHeader* rpg, AnimHeader* grenade);
    virtual bool Execute();
    virtual bool Update();
    virtual void Save(ZSaveGame& game);
    virtual void Load(ZLoadGame& game);

private:
    AnimHeader* GetChamberAnim(ZItemTemplateWeapon* info);
    void ChamberWeapon(ZItemWeapon* item);

    ZLNKWHANDS* m_owner;
    ZIKHAND* m_hand;
    AnimHeader* m_gun;
    AnimHeader* m_rifle;
    AnimHeader* m_pumpgun;
    AnimHeader* m_shotgun;
    AnimHeader* m_rpg;
    AnimHeader* m_grenade;
    AnimHeader* m_selected;
    TIMETYPE m_start;
};

#endif
