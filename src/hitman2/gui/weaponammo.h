#ifndef REH2_WEAPON_AMMO_H
#define REH2_WEAPON_AMMO_H

#include "engine/zwindows/winevents.h"
#include "hitman2/gui/displayframe.h"

class ZItem;

class ZItemWeapon;
class ZOnScreenDisplay;

#pragma pack(push, 1)
class CWeaponAmmo : public CWinEvent<ZWINGROUP>
{
public:
    CWeaponAmmo();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void Load3();
    virtual void FrameUpdate();
    virtual void Init2();
    virtual void End();
    virtual void Init(ZWINGROUP*, DBREAD&);
    virtual void Show(bool);
    virtual void SetItem(ZItem*);
    virtual void UpdateSpare();
    virtual void Clear();
    virtual void HideName(bool);
    virtual bool Active();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void SetModified(bool);

    void ReadInput(DBREAD&);
    void UpdateDisplay();
    void DisplaySpare(int spare);
    void SetupBulletDisplay();
    void UpdateBullets();
    int GetInventoryAmmoFor(ZItemWeapon*);
    void InitLocations();

    REF m_fontRef;
    ZItem* m_item;
    MYSTR m_name;
    ZCHAROBJ* m_nameLabel;
    ZCHAROBJ* m_spareLabel;
    ZCHAROBJ* m_countLabel;
    int m_count;
    // The text buffer starts at +0x10a. Its exact bound is provisional.
    char m_buffer[15];
    bool m_largeClip;
    bool m_noAmmo;
    bool m_hideName;
    bool m_updated;
    bool m_active;
    unsigned int m_unknown_011e;
    int m_capacity;
    float m_namePos[3], m_weaponFramePos[3];
    float m_sparePos[3], m_spareAmmoFramePos[3];
    float m_countPos[3], m_largeClipsFramePos[3];
    ZOnScreenDisplay* m_display;
    DisplayFrame m_weaponFrame;
    DisplayFrame m_spareAmmoFrame;
    DisplayFrame m_largeClipsFrame;
};
#pragma pack(pop)

#endif
