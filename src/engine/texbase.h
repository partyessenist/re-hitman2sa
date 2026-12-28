#ifndef REH2_TEXBASE_H
#define REH2_TEXBASE_H

#include "engine/zstdlib/zmath_types.h"
#include <string.h>

// A primitive's texture ID indexes the draw buckets directly. Both
// halves select the same texture slots. Strip passes visit the last
// 64 slots of each half after the sprite pass.
namespace TextureId
{
    enum { Count = 2048, Mask = Count - 1, LateBegin = Count - 64 };
}

enum ZPFORMAT
{
    ZPF1555 = 0,
    ZPF4444,
    ZPF0888,
    ZPF8888,
    ZPFABGR,
    ZPFP256,
    ZPFP16,
    ZPF_FORCE_LONG = 0x7fffffff
};

#pragma pack(push, 1)
class ZTextureBase
{
protected:
    unsigned short m_lTextureId;
    unsigned char m_lTextypeTypeId;
    unsigned char m_lMipLevels;
    ZPFORMAT m_Format;
    unsigned int m_dwDataSize;
    unsigned short m_usSize[2];
    V2 m_fOffset;
    V2 m_fMoveSpeed;
    char m_szName[24];
    void* m_pUserData;

public:
    void SetTextureId(unsigned int id) { m_lTextureId = static_cast<unsigned short>(id); }
    unsigned int GetTextureId() const { return m_lTextureId; }
    void SetTextureTypeId(unsigned int id) { m_lTextypeTypeId = static_cast<unsigned char>(id); }
    unsigned char GetTextureTypeId() const { return m_lTextypeTypeId; }
    void SetFormat(ZPFORMAT format) { m_Format = format; }
    ZPFORMAT GetFormat() const { return m_Format; }
    void SetMipLevels(unsigned char levels) { m_lMipLevels = levels; }
    unsigned char GetMipLevels() const { return m_lMipLevels; }
    void SetSizeX(unsigned int x) { m_usSize[0] = static_cast<unsigned short>(x); }
    void SetSizeY(unsigned int y) { m_usSize[1] = static_cast<unsigned short>(y); }
    unsigned int GetSizeX() const { return m_usSize[0]; }
    unsigned int GetSizeY() const { return m_usSize[1]; }
    void SetMoveSpeedX(float speed) { m_fMoveSpeed[0] = speed; }
    void SetMoveSpeedY(float speed) { m_fMoveSpeed[1] = speed; }
    void SetOffsetX(float offset) { m_fOffset[0] = offset; }
    void SetOffsetY(float offset) { m_fOffset[1] = offset; }
    float GetOffsetX() const;
    float GetOffsetY() const;
    void SetDataSize(unsigned int size) { m_dwDataSize = size; }
    unsigned int GetDataSize() const { return m_dwDataSize; }

    void SetName(const char* name)
    {
        if (strlen(name) + 1 > sizeof(m_szName))
            name += strlen(name) - (sizeof(m_szName) - 1);
        strncpy(m_szName, name, sizeof(m_szName));
        m_szName[sizeof(m_szName) - 1] = 0;
    }

    const char* GetName() const { return m_szName; }
    void SetUserData(void* data) { m_pUserData = data; }
    void* GetUserData() const { return m_pUserData; }
};
#pragma pack(pop)

#endif
