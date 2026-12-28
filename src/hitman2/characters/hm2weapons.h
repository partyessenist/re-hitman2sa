#ifndef REH2_HM2WEAPONS_H
#define REH2_HM2WEAPONS_H

#include "engine/geomsextend/zitem.h"
#include "engine/geomsbase/zstdobj.h"

#pragma pack(push, 1)
class ZHM2ItemTemplateWeapon : public ZItemTemplateWeapon
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x100429 };

    ZHM2ItemTemplateWeapon(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual const char* GetItemClassName() const { return "ZHM2ItemWeapon"; }
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
};

class ZHM2ItemWeapon : public ZItemWeapon
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x10042a };

    ZHM2ItemWeapon(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual void CopyData(const ZGEOM*);
    void SetPrecision(float);
    void CalcRandomVector();
    virtual bool GetTarget(float*) const;

private:
    float m_precision;
    float m_random[3];
};

class ZExplosive : public ZSTDOBJ
{
public:
    ZExplosive(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZExplosive();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void ClassInit();
    virtual void ClassFrameUpdate();
    virtual int ClassCommand(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void Explode();
    void HandleDamage();
    void SendExplodeDamage(ZGEOM*, float);
    void SendExplodeDeathEvent(ZGEOM*, float*);
    void SendExplodeBombEvent();
    void ActivateEffect();
    void DeactivateEffect();
    void InitData();
    unsigned int PlaySound(unsigned int);

private:
    bool m_armed;
    bool m_exploded;
    bool m_remove;
    bool m_started;
    unsigned char m_unknown_001c;
    bool m_forced;
    float m_range;
    float m_damage;
    float m_delay;
    float m_duration;
    TIMETYPE m_stop;
    TIMETYPE m_trigger;
    unsigned int m_effectRef;
    ZGEOM* m_effect;
    unsigned short m_activate;
    unsigned short m_startEffect;
    unsigned short m_instantDeath;
    unsigned short m_bombExplode;
    unsigned short m_damageMsg;
    unsigned short m_explode;
    unsigned short m_setDamage;
    unsigned short m_setRange;
    unsigned short m_force;
    unsigned short m_setDuration;
    unsigned short m_stopEffect;
    int m_sound;
};

class ZPianoWirePart : public ZSTDOBJ
{
public:
    ZPianoWirePart(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZPianoWirePart();
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    void SetActive();
    virtual int ClassCommand(unsigned short, void*);
    virtual bool HasOwnerDraw() { return true; }
    virtual void OwnerDraw(ZBaseGeom*, unsigned int, ZRender*, ZCAMERA*, const float*, const float*, const void*);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

private:
    bool m_active;
    int m_part;
    unsigned short m_activate;
    unsigned short m_deactivate;
};

#pragma pack(pop)

#endif
