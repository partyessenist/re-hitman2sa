#ifndef ZBITMAP_H
#define ZBITMAP_H

// ZRenderBaseDll::UpdateTexture takes const ZBitmap*. Concrete Windows
// types, method names and the layout below come from the D3D implementation.
// Mip allocation ownership and dimensions follow the native 20-byte record.
struct ZRenderD3DBitmapMip
{
    unsigned int bytes;
    unsigned int width;
    unsigned int height;
    bool ownsPixels;
    void* pixels;
};
struct ZRenderD3DBitmapRegion
{
    int x, y;
    unsigned int width, height;
    int pitch;
    unsigned int red, green, blue, alpha;
    unsigned int bits;
    bool flipped;
    void* pixels;
};
#pragma pack(push,1)
class ZBitmap
{
public:
    enum { BumpMap = 0x10, Animated = 0x80 };

    ZBitmap(unsigned int format);
    virtual ~ZBitmap();
    virtual char* GetName() { return m_name; }
    virtual unsigned int GetFormat() { return m_format; }
    virtual void CopyFrom(ZBitmap* source, bool generateMips);
    virtual void ReadPixels(void*, int, int, unsigned int, unsigned int, int, unsigned int) {}
    virtual void CopyTo(ZRenderD3DBitmapRegion*, unsigned int) const {}
    virtual void AssignName(char* name);
    virtual unsigned int GetWidth() { return m_width; }
    virtual unsigned int GetHeight() { return m_height; }
    virtual void SetTileChecksum(unsigned int value) { m_tileChecksum = value; }
    virtual unsigned int GetTileChecksum() { return m_tileChecksum; }
    virtual void SetTextureTypeId(unsigned int value) { m_textureTypeId = value; }
    virtual unsigned int GetTextureTypeId() { return m_textureTypeId; }
    virtual unsigned int GetMipCount() { return m_mipCount; }
    virtual ZRenderD3DBitmapMip* GetMip(unsigned int level) const { return &m_mips[level]; }
    virtual unsigned int GetSerializedSize();
    virtual char* Serialize(char* output);
    virtual char* Deserialize(char* input);
    virtual unsigned int GetBitmapFlags() { return m_flags; }
    virtual void SetBitmapFlags(unsigned int value) { m_flags = value; }
    virtual unsigned int GetTextureId() { return m_textureId; }
    virtual void SetTextureId(unsigned int value) { m_textureId = value; }
    virtual void SetMipData(void* pixels, unsigned int bytes, unsigned int width, unsigned int height, unsigned int level, bool copy);
    virtual void SetMipCount(unsigned int count);
    virtual void ConfigureMips(unsigned int width, unsigned int height, bool generateMips);
    virtual void Swizzle();
    virtual void GenerateMipData(unsigned int level, unsigned int width, unsigned int height, void* pixels);
    virtual void StorePixels(unsigned int level, unsigned int width, unsigned int height, void* pixels) = 0;
    virtual void SetWidth(unsigned int value) { m_width = value; }
    virtual void SetHeight(unsigned int value) { m_height = value; }
    unsigned int m_format;
    unsigned int m_width;
    unsigned int m_height;
    unsigned int m_mipCount;
    ZRenderD3DBitmapMip* m_mips;
    char* m_name;
    // Texture upload narrows these two 32-bit properties to a
    // 16-bit ID and an 8-bit type in ZTextureBase.
    unsigned int m_textureId;
    unsigned int m_flags;
    // Provisional from the Adler-32 values in the Windows picture tiles.
    unsigned int m_tileChecksum;
    bool m_ownsName;
    unsigned int m_textureTypeId;
};
#pragma pack(pop)

class ZRenderD3DRgbaBitmap : public ZBitmap
{
public:
    ZRenderD3DRgbaBitmap();
    explicit ZRenderD3DRgbaBitmap(unsigned int format);
    ZRenderD3DRgbaBitmap(unsigned int* pixels, int width, int height, unsigned int red, unsigned int green, unsigned int blue, unsigned int alpha, bool invert);
    virtual void ReadPixels(void* output, int x, int y, unsigned int width, unsigned int height, int pitch, unsigned int level);
    virtual void CopyTo(ZRenderD3DBitmapRegion* output, unsigned int level) const;
    virtual void StorePixels(unsigned int level, unsigned int width, unsigned int height, void* pixels);
};

#endif
