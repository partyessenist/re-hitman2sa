#ifndef REH2_SPRITEARRAY_H
#define REH2_SPRITEARRAY_H

#include "engine/zstdlib/zmath_types.h"

// PS2 SSpriteArrayElement and SSpriteArray, also present in FDR 1752.
struct SSpriteArrayElementRaw
{
    V3 p;
    float uv[8];
    V2 fScale;
    unsigned int lColor[4];
};

struct SSpriteArrayElementUV
{
    V3 p;
    V2 u, v;
    V2 fScale;
    unsigned int lColor;
};

struct SSpriteArrayElementBox
{
    V3 p;
    float fScale;
    float fULeft, fURight;
    unsigned int lMask1, lMask2;
};

struct SSpriteArrayElementBoxDirection : SSpriteArrayElementBox
{
    V3 vDirection;
    float lUnused;
};

struct SSpriteClipPlanes
{
    unsigned int lNrClipPlanes;
    float ClipPlanes[24];
};

struct SSpriteArrayElement
{
    V3 p;
    float fScale;
    float fAngle;
    unsigned int lColor;
};

struct SSpriteArray
{
    unsigned int lNumSprites;
    union
    {
        SSpriteArrayElement* pSprites;
        SSpriteArrayElementUV* pSpritesUV;
        SSpriteArrayElementRaw* pSpritesRaw;
    };
};

struct SSpriteArrayBox : SSpriteArray
{
    unsigned int lMask1, lMask2;
    V3 vCornerBot0, vCornerBot1;
    V3 vCornerTop0, vCornerTop1;
    V3 vDirectionBot0, vDirectionBot1;
    V3 vDirectionTop0, vDirectionTop1;
    SSpriteClipPlanes* pSpriteClipPlanes;
    unsigned int lColor;
    float fDirectionScale;
    float fNear;

    // The box variants share pSprites. The selected stride depends
    // on whether the array carries a direction per sprite.
    SSpriteArrayElementBox* BoxSprites() const
    {
        return reinterpret_cast<SSpriteArrayElementBox*>(pSprites);
    }

    SSpriteArrayElementBoxDirection* DirectionSprites() const
    {
        return reinterpret_cast<SSpriteArrayElementBoxDirection*>(pSprites);
    }
};

enum SPRITETYPE
{
    SPRITETYPE_ARRAY = 1,
    SPRITETYPE_ARRAY_BOX = 3,
    SPRITETYPE_ARRAY_UV = 4,
    SPRITETYPE_ARRAY_RAW = 5
};

#endif
