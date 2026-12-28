#ifndef ZBITMAP_OPACITY_H
#define ZBITMAP_OPACITY_H
#include "zbitmap_palette.h"
// PALO extends the palette bitmap with a per-pixel opacity plane.
#pragma pack(push,1)
class ZRenderD3DOpacityPaletteBitmap : public ZRenderD3DPaletteBitmap
{
public:
    ZRenderD3DOpacityPaletteBitmap();
    explicit ZRenderD3DOpacityPaletteBitmap(unsigned int format);
    ZRenderD3DOpacityPaletteBitmap(unsigned char* pixels, int width, int height, unsigned int* palette, int count, const char* opacity,
        unsigned int red, unsigned int green, unsigned int blue, unsigned int alpha, bool invert);
    virtual ~ZRenderD3DOpacityPaletteBitmap();
    virtual void ReadPixels(void* output, int x, int y, unsigned int width, unsigned int height, int pitch, unsigned int level);
    virtual unsigned int GetSerializedSize();
    virtual char* Serialize(char* output);
    virtual char* Deserialize(char* input);
    char* m_opacity;
    bool m_ownsOpacity;
};
#pragma pack(pop)
#endif
