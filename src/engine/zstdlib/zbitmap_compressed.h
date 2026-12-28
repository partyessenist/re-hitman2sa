#ifndef ZBITMAP_COMPRESSED_H
#define ZBITMAP_COMPRESSED_H
// Recovered DXT bitmap interfaces; compressor helper names are provisional.
#include "zbitmap.h"
#pragma pack(push,1)
struct ZRenderD3DDxt1Block { unsigned short color0,color1; int selectors; };
struct ZRenderD3DDxt3Block { int alpha0,alpha1; unsigned short color0,color1; int selectors; };
#pragma pack(pop)
template<class Bitmap, class Block> struct DxtCopy;

class ZRenderD3DDxt1Bitmap : public ZBitmap
{
public:
    ZRenderD3DDxt1Bitmap();
    explicit ZRenderD3DDxt1Bitmap(unsigned int format);
    virtual void CopyTo(ZRenderD3DBitmapRegion* output, unsigned int level) const;
    virtual void StorePixels(unsigned int level,unsigned int width,unsigned int height,void* pixels);
private:
    friend struct DxtCopy<ZRenderD3DDxt1Bitmap, ZRenderD3DDxt1Block>;
    void DecodeMip(unsigned int* output, unsigned int level) const;
    void DecodeBlock(unsigned int* output,const ZRenderD3DDxt1Block* block,int stride) const;
};
int __fastcall CompressDxt1Block(unsigned int transparent,int stride,int x,int y,unsigned int* pixels,unsigned int* work,unsigned int* output);

class ZRenderD3DDxt3Bitmap : public ZBitmap
{
public:
    ZRenderD3DDxt3Bitmap();
    explicit ZRenderD3DDxt3Bitmap(unsigned int format);
    virtual void CopyTo(ZRenderD3DBitmapRegion* output,unsigned int level) const;
    virtual void StorePixels(unsigned int level,unsigned int width,unsigned int height,void* pixels);
private:
    friend struct DxtCopy<ZRenderD3DDxt3Bitmap, ZRenderD3DDxt3Block>;
    void DecodeMip(unsigned int* output, unsigned int level) const;
    void DecodeBlock(unsigned int* output,const ZRenderD3DDxt3Block* block,int stride) const;
};
int __fastcall CompressDxt3Block(unsigned int flags,int stride,int x,int y,unsigned int* pixels,unsigned int* work,unsigned int* output);

#endif
