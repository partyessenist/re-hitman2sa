#ifndef RENDER_D3D_RENDER_D3D_H
#define RENDER_D3D_RENDER_D3D_H

#include "engine/drawing/_wintel/renderwinteldll.h"

#pragma pack(push, 1)
class ZRenderD3D : public ZRenderD3DBase
{
public:
    ZRenderD3D();
    virtual ~ZRenderD3D();
    virtual void Init();
    virtual void End();
    virtual ZRender* SetupWindow(void* value);
    virtual void AllocSequenceStart();
    virtual void InstallPrimBuffer(void* first, unsigned int second);
    virtual void InstallTextureBuffer(void* first, unsigned int size);
    virtual unsigned int ReserveTexture(unsigned int width, unsigned int height);
    virtual void UpdateTexture(unsigned int texture, const ZBitmap* bitmap);
    virtual void VirtualA0();
};
#pragma pack(pop)

extern ZRenderD3D* g_renderD3D;

#endif
