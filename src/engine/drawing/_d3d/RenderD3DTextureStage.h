#ifndef RENDER_D3D_TEXTURE_STAGE_H
#define RENDER_D3D_TEXTURE_STAGE_H

#include "RenderD3DStateCache.h"

static __forceinline void SetStageState(unsigned int stage, D3DTEXTURESTAGESTATETYPE type,
    DWORD value, DWORD* cache)
{
    if (cache[stage] != value)
    {
        cache[stage] = value;
        g_pRenderDevice->SetTextureStageState(stage, type, value);
    }
}

static inline void BindStageTexture(unsigned int stage, IDirect3DBaseTexture8* resource)
{
    if (g_renderState.boundTextures[stage] != resource)
    {
        g_renderState.boundTextures[stage] = resource;
        g_pRenderDevice->SetTexture(stage, resource);
    }
}

static __forceinline void SetStageColor(unsigned int stage, DWORD operation, DWORD first, DWORD second)
{
    SetStageState(stage, D3DTSS_COLOROP, operation, g_renderState.stageColorOp);
    SetStageState(stage, D3DTSS_COLORARG1, first, g_renderState.stageColorArg1);
    SetStageState(stage, D3DTSS_COLORARG2, second, g_renderState.stageColorArg2);
}

static __forceinline void SetStageAlpha(unsigned int stage, DWORD operation, DWORD first, DWORD second)
{
    SetStageState(stage, D3DTSS_ALPHAOP, operation, g_renderState.stageAlphaOp);
    SetStageState(stage, D3DTSS_ALPHAARG1, first, g_renderState.stageAlphaArg1);
    SetStageState(stage, D3DTSS_ALPHAARG2, second, g_renderState.stageAlphaArg2);
}

#endif
