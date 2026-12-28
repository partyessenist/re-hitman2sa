#ifndef REH2_PRIMS_H
#define REH2_PRIMS_H

#include "engine/drawing/spritearray.h"
#include "engine/zstdlib/zmath_types.h"

// The first two words of the primitive pack. GetBasePrim resolves the
// handle table through GetPrimData. Dynamic records start at dataEndOffset.
// This descriptive prefix is distinct from the four-byte ZPrimBufferPackInfo.
struct SPrimPackPrefix
{
    unsigned int basePrimTableOffset;
    unsigned int dataEndOffset;
};

// PS2 type records in zbasegeom.cpp, FDR 1761.
struct SPrimHeader
{
    // Provisional names from the flush callbacks and primitive size dispatch.
    enum { Strip = 0, Bones = 1, Sprite = 2, LineStrip = 3, Spline = 4, Light = 6 };

    unsigned short lPackType, lType;
};

struct SPrimHeaderStrip : SPrimHeader
{
    P4 Plane0, Plane1;
    V3 vMax, vMin;
};

struct SPrims : SPrimHeader
{
    unsigned short lTextureId, lSubPrimNr;
    unsigned int lNextPrim, lColiPrimTable, lDrawPrimTable;
};

// Stop on the handle, as a nonzero handle must resolve to a record.
// Read lNextPrim after the loop body, including calls that can alter it.
#define REH2_FOR_EACH_PRIM(control, type, record, head) \
    for (type* record; (head) && (record = static_cast<type*>((control)->GetPrimData(head)), true); \
        (head) = record->lNextPrim)

class ZOctreeCompiled;
class ZPrimControlBase;

struct SPrimStrips : SPrims
{
    unsigned short lNrStrips, lNrEntries;
    unsigned int lTempHeader, lVertices, lColors, lKeys, lDrawMode;
    unsigned int lInsideCheckData, lColiId, lColiBits, lLODControl, lLODArray;

    void CheckBoundsHeader() const;
    SPrimHeaderStrip* Bounds(unsigned char* base) const;
    SPrimHeaderStrip* Bounds(const ZPrimControlBase* frame) const;
    ZOctreeCompiled* PackedTree(char* base) const;
    ZOctreeCompiled* CollisionTree(char* base) const;
    ZOctreeCompiled* CollisionTree() const;
};

struct SPrimSprites : SPrims
{
    unsigned int lSpriteType, lNrSprites, lVertices, lNrActiveSprites;
};

struct SPrimSpritesArray : SPrimSprites
{
    unsigned int lDrawMode;
};

// Both the primitive factory and the free-list path set these eight fields.
inline void InitSpriteArray(SPrimSpritesArray& sprite, unsigned int texture,
    unsigned int mode, SPRITETYPE type)
{
    sprite.lNextPrim = 0;
    sprite.lType = SPrimHeader::Sprite;
    sprite.lNrSprites = 0;
    sprite.lSpriteType = type;
    sprite.lNrActiveSprites = 0;
    sprite.lTextureId = static_cast<unsigned short>(texture);
    sprite.lDrawMode = mode;
    sprite.lPackType = 1;
}

// FDR 1778 preserves the inheritance chain and field offsets.
// The Windows pack places some of these records two bytes off a
// four-byte boundary. Names of inlined operations are provisional.
#pragma pack(push, 2)
struct SPrimLight : SPrims
{
    enum { Spot = 0, Omni = 1, SpotSquare = 2, Directional = 3 };

    unsigned char lLightType, lControl;
    unsigned short lLightControl;
    unsigned int lDiffuseColor;
    float fMultiplier;

    void CopyColor(const SPrimLight* input)
    {
        lDiffuseColor = input->lDiffuseColor;
        fMultiplier = input->fMultiplier;
    }
};

struct SPrimLightOmni : SPrimLight
{
    float fNearRange, fFarRange, fInverseFarMinusNear;

    float InverseRange() const { return 1.0f / (fFarRange - fNearRange); }
    float Attenuation(float distance) const { return (fFarRange - distance) * fInverseFarMinusNear; }
};

struct SPrimLightSpot : SPrimLightOmni
{
    float fFallOff, fHotSpot, fCosFallOff, fCosHotSpot, fLConst1;

    float InverseCosRange() const { return 1.0f / (fCosHotSpot - fCosFallOff); }
};

struct SPrimLightSpotSquare : SPrimLightSpot
{
    float fAspect;
};

struct SPrimLightDirectional : SPrimLight
{
    unsigned int lDiffuseColorBack;
};
#pragma pack(pop)

#endif
