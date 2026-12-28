#ifndef REH2_ZONSCREENDISPLAY_H
#define REH2_ZONSCREENDISPLAY_H

#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsextend/zitem.h"

#include "engine/drawing/spritearray.h"
#include "hitman2/gui/displayframe.h"

class ZWINDOWS;
class CStressMeter;
class CWeaponAmmo;
class CSelectListDraw;
class ZCAMERA;
class CInfoDisplay;
class ZLINEOBJ;
class ZCHAROBJ;

// Slot name and member names are provisional. Windows uses a 44-byte stride.
struct OSDDisplaySlot
{
    enum { Count = 23, AmmoCapacity = 15 };

    SSpriteArray* display;
    unsigned int capacity;
    float pos[3];
    float depth;
    float scale[2];
    float distance[3];
};

#pragma pack(push, 1)
class ZOnScreenDisplay : public ZSTDOBJ
{
public:
    // The enum type survives on PS2. Its value names are provisional.
    enum CHTYPE { Hidden, Shape1, Shape2, Shape3, Shape4, Active1, Active2, Active3, Active4 };

    ZOnScreenDisplay(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZOnScreenDisplay();
    virtual void CopyDataBlock(DBLK*);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void ClassFrameUpdate();
    virtual bool Load(ZLoadGame*);
    virtual bool Save(ZSaveGame*);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void Load2();
    virtual void Load3();
    void LoadInit();
    void LoadInit3();
    ZWINDOWS* GetSystem() const;
    void InitLocations();
    void SetAllModified();
    void InitCompass();
    void CalcAll(ZCAMERA*);
    void CalcScreenPosition(ZCAMERA*, float, float, float*, float);
    void CalcScreenDistance(ZCAMERA*, float, float, float*, float);

    bool IsVisible();
    void Show(bool);
    void SetHealth(int);
    void WriteSubtitle(const char*);
    void ShowHealth(bool);
    void ShowStress(bool);
    bool AmmoActive();
    void ShowAmmo(bool);
    void AmmoSetItem(ZItem*);
    void AmmoUpdateSpare();
    void AmmoClear();
    void AmmoHideName(bool);
    void SetAmmoType(ZItemTemplateAmmo::AMMOTYPE, bool, int);
    void SetAmmoNum(int);
    void DisableInfos(bool);
    void DisplayInfo(const char*);
    void DisplayWarning(const char*);
    void DisplayHint(const char*);
    void MissionFailed();
    void SniperScope(bool enabled, bool nightvision);
    void AmmoTypeLarge(bool);
    void ShowCrossHair(bool show);
    void SetCrossHair(CHTYPE type);

private:
    void SetAmmoSprites(int count);
    void PositionAmmo(float x, float y, float scale);
    unsigned int* m_compassHandle;
    SSpriteArray* m_compass;
    SSpriteArrayElementRaw m_sprite;
    float m_compassUV[8];
    float m_compassPos[3];
    bool m_compassModified;
    float m_fov;
    float m_viewWidth;
    float m_viewHeight;
    float m_compassMatrix[9];
    unsigned char m_unknown_00c1[4];
    union
    {
        int m_lObjs[3 * OSDDisplaySlot::Count];
        struct
        {
            // Static .PRM offsets, then the source texture widths and heights.
            unsigned int m_spriteHandles[OSDDisplaySlot::Count];
            int m_width[OSDDisplaySlot::Count];
            int m_height[OSDDisplaySlot::Count];
        };
    };
    OSDDisplaySlot m_slots[OSDDisplaySlot::Count];
    ZCAMERA* m_camera;
    float m_matrix[9];
    float m_depth;
    float m_screenWidth;
    float m_screenHeight;
    bool m_initialized;
    bool m_visible;
    bool m_showStress;
    bool m_showHealth;
    bool m_showAmmo;
    bool m_unknown_0606;
    bool m_sniper;
    bool m_showInfos;
    bool m_disableInfos;
    bool m_showSubtitle;
    bool m_subtitles;
    bool m_unknown_060c;
    bool m_modified;
    bool m_large;
    bool m_failed;
    bool m_skipDraw;
    int m_ammoIndex;
    int m_ammoCount;
    int m_previousAmmoCount;
    REF m_weaponAmmoRef;
    CWeaponAmmo* m_weaponAmmo;
    REF m_actionListRef;
    CSelectListDraw* m_actionList;
    REF m_quickInvListRef;
    CSelectListDraw* m_quickInvList;
    float m_healthBrdPos[3], m_healthBarPos[3], m_healthIconPos[3];
    DisplayFrame m_healthFrame;
    ZWINPIC* m_healthBar;
    ZWINPIC* m_healthIcon;
    float m_healthHeight;
    float m_healthScale;
    int m_health;
    REF m_healthBrdRef;
    REF m_healthBLRef;
    REF m_healthBarRef;
    REF m_healthIconRef;
    REF m_stressRef;
    CStressMeter* m_stress;
    float m_pos[3], m_compassScreenPos[3];
    REF m_compassFrontRef;
    REF m_compassBackRef;
    float m_infoPos[3];
    REF m_subtitleRef;
    ZLINEOBJ* m_subtitle;
    ZCHAROBJ* m_outline;
    REF m_infoRef;
    CInfoDisplay* m_info;
};
#pragma pack(pop)

#endif
