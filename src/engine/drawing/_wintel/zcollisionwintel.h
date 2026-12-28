#ifndef REH2_ZCOLLISIONWINTEL_H
#define REH2_ZCOLLISIONWINTEL_H

#include "engine/drawing/zcollisionbase.h"

// The earlier renderers share zcollisionwintel.cpp. The class name is
// inferred from ZCollisionPS2. The derived table overrides the eight pure
// slots and appends CheckLineCollision, as in the PS2 platform class.
#pragma pack(push, 1)
class ZCollisionWintel : public ZCollisionBase
{
public:
    ZCollisionWintel(bool);
    virtual ~ZCollisionWintel();
    virtual bool CalcLineCollision(SExtendedImpactInfo*, const STempStripsUniqueId*,
        const float*, const float*, bool, unsigned int) const;
    virtual bool CalcLineCollision(SExtendedImpactInfo*, unsigned int,
        const float*, const float*, bool, unsigned int) const;
    virtual bool CheckSphereCollision(unsigned int, unsigned char, const float*, const float*, const float*) const;
    virtual void CreateSubStripId(STempStripsUniqueId*, const STempStripsUniqueId*, unsigned int) const;
    virtual STempStrips* GetStripsFromPrim(unsigned int);
    virtual unsigned int GetPrimFromStripUniqueId(const STempStripsUniqueId*) const;
    virtual unsigned int GetColiBits(const STempStripsUniqueId*) const;
    virtual ZRawStrip* GetStripVerticesFromId(ZRawStrip*, const STempStripsUniqueId*, unsigned int,
        const float*, const float*, const float*) const;
    virtual bool CheckLineCollision(const STempStripsUniqueId*, const float*, const float*, bool, unsigned int) const;
};
#pragma pack(pop)

#endif
