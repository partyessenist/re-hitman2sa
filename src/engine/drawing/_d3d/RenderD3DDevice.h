#ifndef RENDER_D3D_DEVICE_H
#define RENDER_D3D_DEVICE_H

#include <d3d8.h>

extern bool g_renderSceneDisabled;
extern IDirect3D8* g_direct3D;
extern IDirect3DDevice8* g_pRenderDevice;
extern unsigned int g_textureStageCount;
extern DWORD g_vertexShader;

#endif
