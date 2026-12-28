#ifndef REH2_ZCTRLIKLNKOBJ_H
#define REH2_ZCTRLIKLNKOBJ_H

#include "ziklnkobj.h"

// Windows registration at 0x46f6a0. Controller value names are provisional.
#pragma pack(push, 1)
class CAction;

class ZCTRLIKLNKOBJ : public ZIKLNKOBJ
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x200074 };

    ZCTRLIKLNKOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZCTRLIKLNKOBJ();
    virtual void CopyDataBlock(DBLK* block);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    enum CONTROLLER { Controller0, Controller1 };
    virtual void SetController(CONTROLLER controller);
    virtual CONTROLLER GetController() const;
    virtual void SetContactGeom(unsigned int geom);
    virtual unsigned int GetContactGeom() const;
    virtual void OperateObject(CAction*);
    virtual bool IsRunning() const;
    virtual bool IsWalking() const;
    virtual bool IsStanding() const;
    virtual bool IsSneaking() const;
    virtual bool IsDead() const;
    virtual void SetLightReceived(float light);
    virtual float LightReceived() const;

private:
    CONTROLLER m_controller;

protected:
    unsigned int m_contactGeom;

private:
    float m_lightReceived;
};
#pragma pack(pop)

inline void ZCTRLIKLNKOBJ::SetContactGeom(unsigned int geom)
{
    m_contactGeom = geom;
}

inline void ZCTRLIKLNKOBJ::OperateObject(CAction*)
{
}

inline bool ZCTRLIKLNKOBJ::IsRunning() const
{
    return false;
}

inline bool ZCTRLIKLNKOBJ::IsWalking() const
{
    return false;
}

inline bool ZCTRLIKLNKOBJ::IsStanding() const
{
    return false;
}

inline bool ZCTRLIKLNKOBJ::IsSneaking() const
{
    return false;
}

inline bool ZCTRLIKLNKOBJ::IsDead() const
{
    return false;
}

inline void ZCTRLIKLNKOBJ::SetLightReceived(float light)
{
    m_lightReceived = light;
}

inline float ZCTRLIKLNKOBJ::LightReceived() const
{
    return m_lightReceived;
}

#endif
