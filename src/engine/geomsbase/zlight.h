#ifndef REH2_ZLIGHT_H
#define REH2_ZLIGHT_H

#include "zgeom.h"

// The Windows registration at 0x442560 specifies ZGEOM and size 0x1c.
// PS2 has an additional destructor slot before Enable.
class ZLIGHT : public ZGEOM
{
public:
    enum { TypeID = 0x80800004 };

    // Inferred LightCon bits from the SLUS methods and the ParentBound option.
    enum
    {
        Disabled = 1,
        Effect = 2,
        ParentBound = 4,
        AttributeChanged = 8,
        StaticShadows = 0x10
    };

    ZLIGHT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZLIGHT();
    virtual void CalcCenSize();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Activate(bool active);
    virtual eGlobalTreeType GetBoundTreeType();
    virtual bool DisableParentBoundAdjust();
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);

    virtual void Enable();
    virtual void Disable();
    virtual unsigned int LightCon() const;
    virtual void SetLightAttributeChanged(bool changed);
    virtual void SetEffectLight(bool effect);
    virtual void SetLightStaticShadows(bool enabled);
    virtual bool LightAttributeChanged() const;
    virtual bool EffectLight() const;
    virtual bool LightStaticShadows() const;
    virtual void SetMultiplier(float value);
    virtual void SetDiffuseColor(unsigned int color);
    virtual void MakeLightUnique();

protected:
    unsigned int m_lightCon;
};

class ZSPOTLIGHT : public ZLIGHT
{
public:
    enum { TypeID = 0x800023 };

    ZSPOTLIGHT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZSPOTLIGHT();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void CalcCenSize();
    virtual void Draw(ZRender* render, ZCAMERA* view, const float* matrix, const float* position);
    virtual void SetMultiplier(float value);
    virtual void SetDiffuseColor(unsigned int color);
    virtual float GetHotSpotAngle() const;
    virtual float GetFallOffAngle() const;
    virtual float GetNearRange() const;
    virtual float GetFarRange() const;
};

class ZSPOTLIGHTSQUARE : public ZLIGHT
{
public:
    enum { TypeID = 0x800020 };

    ZSPOTLIGHTSQUARE(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZSPOTLIGHTSQUARE();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void CalcCenSize();
    virtual void Draw(ZRender* render, ZCAMERA* view, const float* matrix, const float* position);
    virtual void SetMultiplier(float value);
    virtual void SetDiffuseColor(unsigned int color);
};

class ZOMNILIGHT : public ZLIGHT
{
public:
    enum { TypeID = 0x800024 };

    ZOMNILIGHT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZOMNILIGHT();
    virtual void CopyDataBlock(DBLK* block);
    virtual void Draw(ZRender* render, ZCAMERA* view, const float* matrix, const float* position);
    virtual void SetMultiplier(float value);
    virtual void SetDiffuseColor(unsigned int color);
    virtual void SetNearRange(float value);
    virtual void SetFarRange(float value);
    virtual float GetNearRange() const;
    virtual float GetFarRange() const;
};

struct SPrimLightOmni;
struct SPrimLightSpot;

class ZUSERLIGHT : public ZLIGHT
{
public:
    enum { TypeID = 0x8000e6 };

    ZUSERLIGHT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZUSERLIGHT();
    virtual void CopyDataBlock(DBLK* block);
    virtual void CalcCenSize();
    virtual void Draw(ZRender* render, ZCAMERA* view, const float* matrix, const float* position);

private:
    void SetLightData(SPrimLightOmni& data) const;
    void SetSpotAngles(SPrimLightSpot& data) const;

    // The Type parameter gives the order. The C++ names are inferred.
    enum { Omni, Spot, SpotSquare, Environment };
    unsigned int m_type, m_diffuseColor, m_colorEnvBack;
    float m_multiplier, m_nearRange, m_farRange;
    float m_hotSpot, m_fallOff, m_aspect;
};

class ZGateLightOmni : public ZOMNILIGHT
{
public:
    enum { TypeID = 0x8000f5 };

    ZGateLightOmni(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZGateLightOmni();
    virtual void CopyDataBlock(DBLK* block);
    virtual void MakeLightUnique();

private:
    REF m_masterLight;
    REF m_gate;
};

class ZGateLightSpot : public ZSPOTLIGHT
{
public:
    enum { TypeID = 0x8000f9 };

    ZGateLightSpot(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZGateLightSpot();
    virtual void CopyDataBlock(DBLK* block);
    virtual void MakeLightUnique();

private:
    REF m_masterLight;
    REF m_gate;
};

class ZGateLightSquareSpot : public ZSPOTLIGHTSQUARE
{
public:
    enum { TypeID = 0x8000f2 };

    ZGateLightSquareSpot(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZGateLightSquareSpot();
    virtual void CopyDataBlock(DBLK* block);
    virtual void MakeLightUnique();

private:
    REF m_masterLight;
    REF m_gate;
};

class ZGateLightMaster : public ZOMNILIGHT
{
public:
    enum { TypeID = 0x8000f3 };

    ZGateLightMaster(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZGateLightMaster();
    virtual void CopyDataBlock(DBLK* block);
    virtual void SetMultiplier(float value);
    virtual void Enable();
    virtual void Disable();

private:
    REFTAB* m_gateLights;
};

class ZGateLightSpotMaster : public ZSPOTLIGHT
{
public:
    enum { TypeID = 0x8000f8 };

    ZGateLightSpotMaster(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZGateLightSpotMaster();
    virtual void CopyDataBlock(DBLK* block);
    virtual void SetMultiplier(float value);
    virtual void Enable();
    virtual void Disable();

private:
    REFTAB* m_gateLights;
};

class ZGateLightSquareSpotMaster : public ZSPOTLIGHTSQUARE
{
public:
    enum { TypeID = 0x8000f7 };

    ZGateLightSquareSpotMaster(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZGateLightSquareSpotMaster();
    virtual void CopyDataBlock(DBLK* block);
    virtual void SetMultiplier(float value);
    virtual void Enable();
    virtual void Disable();

private:
    REFTAB* m_gateLights;
};

inline void ZLIGHT::SetMultiplier(float value)
{
}

inline void ZLIGHT::SetDiffuseColor(unsigned int color)
{
}

inline void ZLIGHT::SetLightAttributeChanged(bool changed)
{
    if (changed)
        m_lightCon |= AttributeChanged;
    else
        m_lightCon &= ~AttributeChanged;
}

inline void ZLIGHT::SetEffectLight(bool effect)
{
    if (effect)
        m_lightCon |= Effect;
    else
        m_lightCon &= ~Effect;
}

inline void ZLIGHT::SetLightStaticShadows(bool enabled)
{
    if (enabled)
        m_lightCon |= StaticShadows;
    else
        m_lightCon &= ~StaticShadows;
}

inline bool ZLIGHT::LightAttributeChanged() const
{
    return (m_lightCon & AttributeChanged) ? true : false;
}

inline bool ZLIGHT::EffectLight() const
{
    return (m_lightCon & Effect) ? true : false;
}

inline bool ZLIGHT::LightStaticShadows() const
{
    return (m_lightCon & StaticShadows) ? true : false;
}

#endif
