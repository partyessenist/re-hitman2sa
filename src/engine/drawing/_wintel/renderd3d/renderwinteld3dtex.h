#ifndef RENDER_D3D_TEXTURE_MANAGER_H
#define RENDER_D3D_TEXTURE_MANAGER_H

#include <d3d8.h>
#include "engine/drawing/_wintel/ztexturewintel.h"

class ZBitmap;

// The four built-in bitmaps are uploaded and released as device resources.
// The grouping and member names are provisional.
struct ZRenderD3DDefaultTextures
{
    ZTextureWintel white;
    ZTextureWintel shadow;
    ZTextureWintel cursor;
    ZTextureWintel font;
};

extern ZRenderD3DDefaultTextures g_defaultTextures;

#pragma pack(push, 1)
class ZRenderD3DTextureManager : public ZTextureManagerWintel
{
public:
    ZRenderD3DTextureManager(IDirect3DDevice8* device);
    virtual ~ZRenderD3DTextureManager();
    virtual ZTextureWintel* GetRecord(unsigned int index, unsigned int frame);
    virtual void LoadTextureSet(char* data);
    virtual void Clear();
    virtual void UploadBitmap(ZBitmap* bitmap, ZTextureWintel* output);
    virtual unsigned int ReserveRecord();
    virtual void CopyBitmap(const ZBitmap* bitmap, ZTextureWintel* record);
    virtual void SelectFormats(D3DFORMAT adapterFormat);
    virtual bool HasBumpFormat() { return m_bump != 0; }
    virtual bool HasLuminanceBumpFormat()
    {
        return m_bump == D3DFMT_L6V5U5 || m_bump == D3DFMT_X8L8V8U8;
    }
    virtual bool HasDXT1Format() { return m_dxt[0] != 0; }
private:
    IDirect3DTexture8* UploadCompressed(ZBitmap* bitmap);
    IDirect3DTexture8* UploadConverted(ZBitmap* bitmap);
    IDirect3DTexture8* UploadNormal(ZBitmap* bitmap);
    ZTextureWintel m_records[TextureId::Count];
    IDirect3DDevice8* m_device;
    // SelectFormats clears these groups separately. Each 32-bit color
    // preference has its own 16-bit fallback. ZPF1555 and ZPF4444 name
    // the two packed layouts. Slot +0x2001c is only cleared.
    D3DFORMAT m_dxt[5];
    unsigned int m_unknown_2001c;
    D3DFORMAT m_preferred[2];
    D3DFORMAT m_packed[2];
    D3DFORMAT m_bump;
    unsigned int m_maxWidth;
    unsigned int m_maxHeight;
};
#pragma pack(pop)

#endif
