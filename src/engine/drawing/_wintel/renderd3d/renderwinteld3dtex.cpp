#include "engine/drawing/_d3d/RenderD3DPch.h"
#include "renderwinteld3dtex.h"
#include "engine/drawing/texturepack.h"
#include "engine/drawing/_d3d/RenderD3DDevice.h"
#include "engine/zstdlib/zbitmap_opacity.h"
#include "engine/zstdlib/zbitmap_compressed.h"
#include "engine/drawing/_d3d/RenderD3DNormalMap.h"
#include "engine/drawing/packedcolor.h"
#include "engine/system/sysinterface.h"
#include "engine/system/module_debug.h"
#include <string.h>

extern char* __fastcall BitmapFormatName(int format);

// The February D3D texture unit retains this RGB conversion immediately
// before PixelBrightness. The name is provisional.
void __fastcall DecodeNormalRGB(float* out, unsigned int packed)
{
    UnpackRGB(out, packed);
}

unsigned int __fastcall PixelBrightness(unsigned int color)
{
    return ((color & 255) + ((color >> 8) & 255) + ((color >> 16) & 255)) / 3u;
}

// The matching packer follows PixelBrightness in the February DLL.
// Its callers there use a different normal-map format from retail.
unsigned int __fastcall PackNormalRGB(const float* direction)
{
    unsigned int red = direction[0] * 127.0f + 128.0f;
    unsigned int green = direction[1] * 127.0f + 128.0f;
    unsigned int blue = direction[2] * 127.0f + 128.0f;
    if (red > 255) red = 255;
    if (green > 255) green = 255;
    if (blue > 255) blue = 255;
    return 0xff000000 + (red << 16) + (green << 8) + blue;
}

void __fastcall PixelGradient(int* dx, int* dy, unsigned int* alpha,
                              unsigned int topLeft, unsigned int topRight,
                              unsigned int bottomLeft, unsigned int bottomRight)
{
    unsigned int center = PixelBrightness(bottomRight);
    *dx = PixelBrightness(topRight) - center;
    *dy = PixelBrightness(bottomLeft) - center;
    *alpha = topLeft >> 24;
}

void __fastcall ConvertNormalPixels(void* destination, void* source, unsigned int width,
                                    unsigned int height, unsigned int format)
{
    unsigned int step = width * sizeof(unsigned int);
    unsigned int pitch = width * 2;
    if (format == D3DFMT_X8L8V8U8)
        pitch = step;

    unsigned char* dest = static_cast<unsigned char*>(destination);
    const unsigned char* line = static_cast<const unsigned char*>(source);
    for (unsigned int y = 0; y < height; ++y)
    {
        unsigned char* output = dest;
        const unsigned int* row = reinterpret_cast<const unsigned int*>(line);
        // Keep the address unsigned until the first row has been clamped.
        UINT_PTR previous = reinterpret_cast<UINT_PTR>(line) - step;
        if (!y)
            previous = reinterpret_cast<UINT_PTR>(line);
        const unsigned int* top = reinterpret_cast<const unsigned int*>(previous);
        for (unsigned int x = 0; x < width; ++x)
        {
            unsigned int offset = 1;
            if (!x)
                offset = 0;
            unsigned int left = (x - offset) * sizeof(unsigned int);
            int dx, dy;
            unsigned int alpha;
            PixelGradient(&dx, &dy, &alpha,
                *reinterpret_cast<const unsigned int*>(previous + left), top[x],
                *reinterpret_cast<const unsigned int*>(line + left), row[x]);
            switch (format)
            {
            case D3DFMT_V8U8:
                *output++ = dx;
                *output++ = dy;
                break;
            case D3DFMT_L6V5U5:
                *reinterpret_cast<unsigned short*>(output) =
                    (((alpha >> 2) * 32 | ((dy >> 3) & 31)) * 32) | ((dx >> 3) & 31);
                output += 2;
                break;
            case D3DFMT_X8L8V8U8:
                *output++ = dx;
                *output++ = dy;
                *output++ = alpha;
                *output++ = 0;
                break;
            }
        }
        dest += pitch;
        line += step;
    }
}

ZRenderD3DTextureManager::ZRenderD3DTextureManager(IDirect3DDevice8* device) : m_device(device)
{
    memset(m_records, 0, sizeof(m_records));
    D3DCAPS8 caps;
    g_direct3D->GetDeviceCaps(0, D3DDEVTYPE_HAL, &caps);
    m_maxWidth = caps.MaxTextureWidth;
    m_maxHeight = caps.MaxTextureHeight;
}

ZRenderD3DTextureManager::~ZRenderD3DTextureManager()
{
    Clear();
}

// Windows .TEX records can start at any byte. The size includes this
// header. LoadTextureSet dispatches on the second word alone.
#pragma pack(push, 1)
struct PackedTexture
{
    unsigned int size;
    unsigned int format;
};
#pragma pack(pop)

template<class Bitmap>
static inline ZBitmap* LoadPackedBitmap(ZRenderD3DTextureManager* manager,
                                        ZTextureWintel* records, Bitmap& bitmap, char* payload)
{
    bitmap.Bitmap::Deserialize(payload);
    manager->UploadBitmap(&bitmap, &records[bitmap.m_textureId]);
    return &bitmap;
}

void ZRenderD3DTextureManager::LoadTextureSet(char* data)
{
    Clear();
    const STexturePackPrefix* header = reinterpret_cast<const STexturePackPrefix*>(data);
    unsigned int textureOffset = header->textureTableOffset;
    unsigned int animationOffset = header->animationTableOffset;
    const unsigned int* textures = reinterpret_cast<const unsigned int*>(data + textureOffset);
    const unsigned int* animations = reinterpret_cast<const unsigned int*>(data + animationOffset);
    ZRenderD3DRgbaBitmap rgba;
    ZRenderD3DPaletteBitmap palette;
    ZRenderD3DOpacityPaletteBitmap opacity;
    ZRenderD3DDxt1Bitmap dxt1;
    ZRenderD3DDxt3Bitmap dxt3;
    for (unsigned int i = 0; i < TextureId::Count; ++i)
    {
        if (!textures[i])
            continue;
        PackedTexture* entry = reinterpret_cast<PackedTexture*>(data + textures[i]);
        unsigned int tag = entry->format;
        char* payload = reinterpret_cast<char*>(entry + 1);
        ZBitmap* bitmap;
        switch (tag)
        {
        case 'RGBA':
            bitmap = LoadPackedBitmap(this, m_records, rgba, payload);
            break;
        case 'PALN':
            bitmap = LoadPackedBitmap(this, m_records, palette, payload);
            break;
        case 'PALO':
            bitmap = LoadPackedBitmap(this, m_records, opacity, payload);
            break;
        case 'DXT1':
            bitmap = LoadPackedBitmap(this, m_records, dxt1, payload);
            break;
        case 'DXT3':
            bitmap = LoadPackedBitmap(this, m_records, dxt3, payload);
            break;
        default:
            ModuleDebugBreak();
            break;
        }
        if (bitmap->GetBitmapFlags() & ZBitmap::Animated)
        {
            unsigned int offset = animations[bitmap->GetTextureId()];
            const unsigned int* source = reinterpret_cast<const unsigned int*>(data + offset);
            unsigned int* frames = new unsigned int[TextureFrames::Count(source) + 1];
            for (unsigned int frame = 0; frame < TextureFrames::Count(source) + 1; ++frame)
                frames[frame] = source[frame];
            ZTextureWintel* record = &m_records[bitmap->GetTextureId()];
            record->frames = frames;
        }
    }
}

ZTextureWintel* ZRenderD3DTextureManager::GetRecord(unsigned int index, unsigned int frame)
{
    ZTextureWintel* record;
    if (index >= TextureId::Count)
        record = &m_records[index - TextureId::Count];
    else
        record = &m_records[index];
    if (record && record->frames)
        record = &m_records[TextureFrames::TextureId(record->frames, frame)];
    return record;
}

static inline void ReleaseTexture(IUnknown* resource)
{
    if (resource)
        resource->Release();
}

void ZRenderD3DTextureManager::Clear()
{
    for (int i = 0; i < TextureId::Count; ++i)
    {
        ReleaseTexture(static_cast<IUnknown*>(m_records[i].GetUserData()));
        if (m_records[i].frames)
            delete[] m_records[i].frames;
    }
    memset(m_records, 0, sizeof(m_records));
}

static inline HRESULT CheckTextureFormat(D3DFORMAT adapter, D3DFORMAT candidate)
{
    return g_direct3D->CheckDeviceFormat(0, D3DDEVTYPE_HAL, adapter, 0, D3DRTYPE_TEXTURE, candidate);
}

static inline HRESULT AssignFormat(D3DFORMAT* selected, D3DFORMAT adapter, D3DFORMAT candidate)
{
    HRESULT result = CheckTextureFormat(adapter, candidate);
    if (SUCCEEDED(result))
        *selected = candidate;
    return result;
}

void ZRenderD3DTextureManager::SelectFormats(D3DFORMAT adapterFormat)
{
    memset(m_dxt, 0, sizeof(m_dxt));
    memset(&m_unknown_2001c, 0, sizeof(m_unknown_2001c));
    memset(m_preferred, 0, sizeof(m_preferred));
    memset(m_packed, 0, sizeof(m_packed));
    memset(&m_bump, 0, sizeof(m_bump));
    AssignFormat(&m_dxt[0], adapterFormat, D3DFMT_DXT1);
    AssignFormat(&m_dxt[1], adapterFormat, D3DFMT_DXT2);
    AssignFormat(&m_dxt[2], adapterFormat, D3DFMT_DXT3);
    AssignFormat(&m_dxt[3], adapterFormat, D3DFMT_DXT4);
    AssignFormat(&m_dxt[4], adapterFormat, D3DFMT_DXT5);
    AssignFormat(&m_packed[ZPF1555], adapterFormat, D3DFMT_A1R5G5B5);
    AssignFormat(&m_packed[ZPF4444], adapterFormat, D3DFMT_A4R4G4B4);
    if (SUCCEEDED(CheckTextureFormat(adapterFormat, D3DFMT_A8R8G8B8)))
        m_preferred[ZPF1555] = D3DFMT_A8R8G8B8;
    else
        m_preferred[ZPF1555] = m_packed[ZPF1555];
    if (SUCCEEDED(CheckTextureFormat(adapterFormat, D3DFMT_A8R8G8B8)))
        m_preferred[ZPF4444] = D3DFMT_A8R8G8B8;
    else
        m_preferred[ZPF4444] = m_packed[ZPF4444];
    if (SUCCEEDED(AssignFormat(&m_bump, adapterFormat, D3DFMT_X8L8V8U8)))
        return;
    if (SUCCEEDED(AssignFormat(&m_bump, adapterFormat, D3DFMT_L6V5U5)))
        return;
    AssignFormat(&m_bump, adapterFormat, D3DFMT_V8U8);
}

static inline void SelectFirstMip(unsigned int count, unsigned int& first)
{
    first = g_pSysInterface->m_textureMip;
    if (count - 1 < first)
        first = count - 1;
}

static inline void SetArgbFormat(ZRenderD3DBitmapRegion& output)
{
    output.red = 0xff0000;
    output.green = 0xff00;
    output.blue = 0xff;
    output.alpha = 0xff000000;
    output.bits = 32;
    output.flipped = false;
}

IDirect3DTexture8* ZRenderD3DTextureManager::UploadCompressed(ZBitmap* bitmap)
{
    // Serialized bitmap tags and Direct3D FOURCC values use opposite byte orders.
    D3DFORMAT format;
    switch (bitmap->GetFormat())
    {
    case 'DXT1': format = D3DFMT_DXT1; break;
    case 'DXT3': format = D3DFMT_DXT3; break;
    }
    unsigned int count = bitmap->GetMipCount();
    unsigned int first;
    SelectFirstMip(count, first);
    ZRenderD3DBitmapMip* mip = bitmap->GetMip(first);
    IDirect3DTexture8* texture;
    m_device->CreateTexture(mip->width, mip->height, count - first, 0, format, D3DPOOL_MANAGED, &texture);
    unsigned int current = first;
    if (current < count)
    {
        unsigned int level = 0;
        do
        {
            mip = bitmap->GetMip(current);
            D3DLOCKED_RECT locked;
            texture->LockRect(level, &locked, 0, 0);
            memcpy(locked.pBits, mip->pixels, mip->bytes);
            texture->UnlockRect(level);
            ++current;
            ++level;
        } while (current < count);
    }
    return texture;
}

IDirect3DTexture8* ZRenderD3DTextureManager::UploadConverted(ZBitmap* bitmap)
{
    ZRenderD3DRgbaBitmap temporary;
    D3DFORMAT format = m_preferred[ZPF1555];
    unsigned int bits = 32;
    if (bitmap->GetFormat() == 'DXT1')
    {
        format = m_packed[ZPF1555];
        bits = 16;
    }
    else if (bitmap->GetFormat() == 'DXT3')
    {
        format = m_packed[ZPF4444];
        bits = 16;
    }
    if (!format)
    {
        format = m_preferred[ZPF1555];
        bits = 32;
    }
    if (format == D3DFMT_A1R5G5B5 || format == D3DFMT_A4R4G4B4)
        bits = 16;

    unsigned int count = bitmap->GetMipCount();
    unsigned int first;
    SelectFirstMip(count, first);
    ZRenderD3DBitmapMip* mip = bitmap->GetMip(first);
    if (mip->width > m_maxWidth || mip->height > m_maxHeight)
    {
        if (count == 1)
        {
            temporary.ZBitmap::CopyFrom(bitmap, true);
            bitmap = &temporary;
            count = bitmap->GetMipCount();
        }
        for (;;)
        {
            mip = bitmap->GetMip(first);
            if (mip->width <= m_maxWidth && mip->height <= m_maxHeight)
                break;
            ++first;
        }
    }
    unsigned int levels = count - first;
    mip = bitmap->GetMip(first);
    unsigned int width = mip->width;
    unsigned int height = mip->height;
    IDirect3DTexture8* texture;
    m_device->CreateTexture(width, height, levels, 0, format, D3DPOOL_MANAGED, &texture);
    ZRenderD3DBitmapRegion output;
    if (bits == 32)
    {
        output.alpha = 0xff000000; output.red = 0xff0000;
        output.green = 0xff00; output.blue = 0xff; output.bits = 32;
    }
    else
    {
        output.bits = 16;
        if (format == D3DFMT_A1R5G5B5)
        {
            output.alpha = 0x8000; output.red = 0x7c00;
            output.green = 0x3e0; output.blue = 0x1f;
        }
        else
        {
            output.alpha = 0xf000; output.red = 0xf00;
            output.green = 0xf0; output.blue = 0xf;
        }
    }
    output.flipped = false;
    unsigned int current = first;
    if (current < count)
    {
        unsigned int level = 0;
        do
        {
            mip = bitmap->GetMip(current);
            D3DLOCKED_RECT locked;
            texture->LockRect(level, &locked, 0, 0);
            output.pixels = locked.pBits;
            output.pitch = locked.Pitch;
            output.x = 0; output.y = 0;
            output.width = mip->width; output.height = mip->height;
            bitmap->CopyTo(&output, current);
            texture->UnlockRect(level);
            ++current;
            ++level;
        } while (current < count);
    }
    return texture;
}

IDirect3DTexture8* ZRenderD3DTextureManager::UploadNormal(ZBitmap* bitmap)
{
    D3DFORMAT format = m_bump;
    unsigned int count = bitmap->GetMipCount();
    unsigned int first;
    SelectFirstMip(count, first);
    ZRenderD3DBitmapMip* mip = bitmap->GetMip(first);
    IDirect3DTexture8* texture;
    m_device->CreateTexture(mip->width, mip->height, count - first, 0,
                            format, D3DPOOL_MANAGED, &texture);
    unsigned char* source = new unsigned char[bitmap->GetWidth() * bitmap->GetHeight() * sizeof(unsigned int)];
    unsigned char* converted = new unsigned char[bitmap->GetWidth() * bitmap->GetHeight() * sizeof(unsigned int)];
    unsigned int current = first;
    if (current < count)
    {
        unsigned int level = 0;
        do
        {
            mip = bitmap->GetMip(current);
            D3DLOCKED_RECT locked;
            texture->LockRect(level, &locked, 0, 0);
            ZRenderD3DBitmapRegion output;
            output.pixels = source;
            output.pitch = mip->width * sizeof(unsigned int);
            output.x = 0; output.y = 0;
            output.width = mip->width; output.height = mip->height;
            SetArgbFormat(output);
            bitmap->CopyTo(&output, current);
            ConvertNormalPixels(converted, source, mip->width, mip->height, format);
            unsigned int rowBytes = mip->width * 2;
            if (format == D3DFMT_X8L8V8U8)
                rowBytes <<= 1;
            unsigned char* row = converted;
            unsigned char* destination = static_cast<unsigned char*>(locked.pBits);
            for (unsigned int y = 0; y < mip->height; ++y)
            {
                memcpy(destination, row, rowBytes);
                row += rowBytes;
                destination += locked.Pitch;
            }
            texture->UnlockRect(level);
            ++current;
            ++level;
        } while (current < count);
    }
    delete[] source;
    delete[] converted;
    return texture;
}

void ZRenderD3DTextureManager::UploadBitmap(ZBitmap* bitmap, ZTextureWintel* output)
{
    output->SetTextureId(bitmap->GetTextureId());
    output->SetTextureTypeId(bitmap->GetTextureTypeId());
    output->SetName(bitmap->GetName());
    output->SetDataSize(0);
    output->SetFormat(ZPF8888);
    output->SetOffsetX(0.5f / static_cast<int>(bitmap->GetWidth()));
    output->SetOffsetY(0.5f / static_cast<int>(bitmap->GetHeight()));
    output->SetSizeX(bitmap->GetWidth());
    output->SetSizeY(bitmap->GetHeight());
    unsigned int format = bitmap->GetFormat();
    if (bitmap->GetBitmapFlags() & ZBitmap::BumpMap)
        format = 'EMBM';
    switch (format)
    {
    case 'DXT3':
        if (m_dxt[2] == D3DFMT_DXT3 && !g_pSysInterface->m_renderer->m_disableDXT)
        {
            output->SetUserData(UploadCompressed(bitmap));
            return;
        }
        output->SetUserData(UploadConverted(bitmap));
        return;
    case 'DXT1':
        if (m_dxt[0] == D3DFMT_DXT1 && !g_pSysInterface->m_renderer->m_disableDXT)
        {
            output->SetUserData(UploadCompressed(bitmap));
            return;
        }
        output->SetUserData(UploadConverted(bitmap));
        return;
    case 'EMBM':
        if (m_bump && !g_pSysInterface->m_renderer->m_disableEMBM)
        {
            output->SetUserData(UploadNormal(bitmap));
            return;
        }
        output->SetUserData(UploadConverted(bitmap));
        return;
    case 'PALN':
    case 'RGBA':
        output->SetUserData(UploadConverted(bitmap));
        return;
    default:
        bitmap->GetName();
        BitmapFormatName(bitmap->GetFormat());
        return;
    }
}

unsigned int ZRenderD3DTextureManager::ReserveRecord()
{
    for (unsigned int index = 1; index < TextureId::Count; ++index)
    {
        if (!m_records[index].GetUserData())
        {
            m_records[index].SetUserData(reinterpret_cast<IUnknown*>(1));
            return index;
        }
    }
    return 0;
}

void ZRenderD3DTextureManager::CopyBitmap(const ZBitmap* bitmap, ZTextureWintel* record)
{
    ZRenderD3DBitmapMip* mip = bitmap->GetMip(0);
    IDirect3DTexture8* texture = static_cast<IDirect3DTexture8*>(record->GetUserData());
    D3DLOCKED_RECT locked;
    texture->LockRect(0, &locked, 0, 0);
    ZRenderD3DBitmapRegion output;
    output.pixels = locked.pBits;
    output.pitch = locked.Pitch;
    output.x = 0;
    output.y = 0;
    output.width = mip->width;
    output.height = mip->height;
    SetArgbFormat(output);
    bitmap->CopyTo(&output, 0);
    texture->UnlockRect(0);
}

inline ZTextureManagerWintel::~ZTextureManagerWintel()
{
}

inline ZTextureManagerWintel::ZTextureManagerWintel()
{
}
