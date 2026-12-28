#ifndef ZBITMAP_PALETTE_H
#define ZBITMAP_PALETTE_H
// PALN bitmap layout recovered from its constructor and vtable.
#include "zbitmap.h"
#pragma pack(push,1)
class ZRenderD3DPaletteBitmap : public ZBitmap
{
protected:
    ZRenderD3DPaletteBitmap(unsigned int format);
public:
    ZRenderD3DPaletteBitmap();
    ZRenderD3DPaletteBitmap(unsigned char* pixels, int width, int height, unsigned int* palette, int count,
        unsigned int red, unsigned int green, unsigned int blue, unsigned int alpha, bool invert);
    virtual ~ZRenderD3DPaletteBitmap();
    virtual void CopyFrom(ZBitmap* source, bool generateMips);
    virtual void ReadPixels(void* output, int x, int y, unsigned int width, unsigned int height, int pitch, unsigned int level);
    virtual void CopyTo(ZRenderD3DBitmapRegion* output, unsigned int level) const;
    virtual unsigned int GetSerializedSize();
    virtual char* Serialize(char* output);
    virtual char* Deserialize(char* input);
    virtual void Swizzle();
    virtual void StorePixels(unsigned int, unsigned int, unsigned int, void*) {}
    virtual unsigned int GetPaletteCount() { return m_paletteCount; }
    virtual unsigned int* GetPalette() { return m_palette; }
    virtual void SetPalette(unsigned int* palette, unsigned int count, bool copy);
    unsigned int* m_palette;
    bool m_ownsPalette;
    unsigned int m_paletteCount;
};
#pragma pack(pop)

#endif
