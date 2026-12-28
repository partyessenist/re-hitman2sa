#ifndef RENDER_D3D_TEXTURE_OBJECT_H
#define RENDER_D3D_TEXTURE_OBJECT_H
#include <d3dx8math.h>
#pragma pack(push, 1)
class ZRenderD3DTextureObject
{
public:
    ZRenderD3DTextureObject(IDirect3DDevice8* device, D3DFORMAT format, unsigned int width, unsigned int height);
    virtual ~ZRenderD3DTextureObject();
    IDirect3DTexture8* GetTexture() const { return m_texture; }
private:
    friend class ZRenderD3DResource;
    unsigned int m_width;
    unsigned int m_height;
    IDirect3DDevice8* m_device;
    // AddShadow writes these in the light pass. SetShadowTexture
    // reuses the bias for both stages and projects only the first.
    D3DXMATRIX m_bias;
    D3DXMATRIX m_projection;
    D3DXMATRIX m_view;
    D3DXMATRIX m_sideView;
    IDirect3DTexture8* m_texture;
    unsigned int m_value;
    D3DVECTOR m_position;
    float m_range;
};
#pragma pack(pop)

#endif
