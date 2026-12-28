#ifndef RENDER_D3D_STATE_CACHE_H
#define RENDER_D3D_STATE_CACHE_H

#include "RenderD3DDevice.h"

// The device state replay and reset routines agree on this contiguous
// range. The original grouping and member names remain provisional.
struct ZRenderD3DStateCache
{
    IDirect3DBaseTexture8* boundTextures[8];
    DWORD stageColorOp[8];
    DWORD stageColorArg1[8];
    DWORD stageColorArg2[8];
    DWORD stageAlphaOp[8];
    DWORD stageAlphaArg1[8];
    DWORD stageAlphaArg2[8];

    int sourceBlend;
    int destinationBlend;
    int fogEnabled;
    int alphaBlendEnabled;
    int alphaTestEnabled;
    int depthWriteEnabled;
    int fogBlocked;
    int depthWriteDisabled;
    int lightingEnabled;
    int cullEnabled;
    int fogColor;
    int sceneFogColor;
    int blackFogColor;
    int whiteFogColor;
    float fogStart;
    float fogEnd;
    int depthFunction;
    int alphaFunction;

    IDirect3DVertexBuffer8* streamBuffers[16];
    UINT streamStrides[16];
    IDirect3DIndexBuffer8* boundIndices;
    UINT baseVertexIndex;
    DWORD currentVertexShader;
    DWORD currentPixelShader;
};

extern ZRenderD3DStateCache g_renderState;

static __forceinline void SetCachedState(D3DRENDERSTATETYPE state, int value, int& cached)
{
    if (cached != value)
    {
        cached = value;
        g_pRenderDevice->SetRenderState(state, value);
    }
}

static inline void SetLightingState(int value)
{
    SetCachedState(D3DRS_LIGHTING, value, g_renderState.lightingEnabled);
}

static __forceinline void SetBlendFactors(D3DBLEND source, D3DBLEND destination)
{
    SetCachedState(D3DRS_SRCBLEND, source, g_renderState.sourceBlend);
    SetCachedState(D3DRS_DESTBLEND, destination, g_renderState.destinationBlend);
}

static inline void SetFogState(int value)
{
    if (!g_renderState.fogBlocked)
        SetCachedState(D3DRS_FOGENABLE, value, g_renderState.fogEnabled);
}

static __forceinline void BindStream(UINT stream, IDirect3DVertexBuffer8* buffer, UINT stride)
{
    if (g_renderState.streamBuffers[stream] != buffer || g_renderState.streamStrides[stream] != stride)
    {
        g_renderState.streamBuffers[stream] = buffer;
        g_renderState.streamStrides[stream] = stride;
        g_pRenderDevice->SetStreamSource(stream, buffer, stride);
    }
}

static __forceinline void BindIndices(IDirect3DIndexBuffer8* buffer, UINT base)
{
    if (g_renderState.boundIndices != buffer || g_renderState.baseVertexIndex != base)
    {
        g_renderState.boundIndices = buffer;
        g_renderState.baseVertexIndex = base;
        g_pRenderDevice->SetIndices(buffer, base);
    }
}

static __forceinline void SetCachedVertexShader(DWORD shader)
{
    if (g_renderState.currentVertexShader != shader)
    {
        g_renderState.currentVertexShader = shader;
        g_pRenderDevice->SetVertexShader(shader);
    }
}

#endif
