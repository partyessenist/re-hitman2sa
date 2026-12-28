#ifndef RENDER_D3D_SPRITE_QUAD_H
#define RENDER_D3D_SPRITE_QUAD_H

// Both scratch layouts and all three array formats submit at most this many quads.
enum { SpriteBatchSize = 2048 };

struct ZRenderD3DScaledSprite
{
    float p[3];
    float fScale;
    float fULeft;
    float fURight;
};

struct ZRenderD3DSpriteQuad
{
    float p[4][3];
    float fULeft;
    float fURight;
};

#endif
