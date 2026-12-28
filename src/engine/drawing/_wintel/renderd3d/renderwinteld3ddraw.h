#ifndef RENDER_WINTEL_D3D_DRAW_H
#define RENDER_WINTEL_D3D_DRAW_H

#include "engine/drawing/_wintel/renderwintel.h"
#include <d3d8.h>

#pragma pack(push, 1)
class ZRenderD3DResource : public ZRenderD3DResourceParent
{
public:
    ZRenderD3DResource(HINSTANCE context, HWND parent, void* previous);
    virtual ~ZRenderD3DResource();
    void ReleaseDrawingState();
    void CreateDrawingState();
    virtual void PresentFrame();
    virtual void FlushPrims();
    virtual void DrawTextLayer(char*, int, int);
    virtual void ConsoleDraw();
    virtual void Dump(const char* filename);
    virtual bool BeginScene();
    virtual bool EndScene();
    virtual void DrawCursor(int);
    virtual void SetViewport(float, float, float, float);
    virtual void ClearViewport(unsigned int, unsigned int);
    virtual void SetState();
    virtual void ResetState();
    virtual void PushState();
    virtual void PopState();
    virtual void SetProjection(float, float, float, float, float, float, bool);
    virtual void SetModelView(const float*, const float*, float, float);
    virtual void SetFog(float, float, unsigned int);
    virtual void SetDepthWrite(bool);
    virtual void SetDepthTest(bool);
    virtual const char* GetRenderName() { return "Direct3D8"; }
    virtual void ProgressBar(float percent, unsigned int firstColor, unsigned int secondColor);
    virtual void BeginShadows();
    virtual void AddShadow(ZBaseGeom*, ZBaseGeom*, ZBaseGeom*, ZBaseGeom**, unsigned int);
    virtual void EndShadows();
    virtual void UpdateLight(SDrawOrderList* group);
    void LightVertices(ZRenderD3DMeshVertex*, const ZRenderD3DMeshVertex*, unsigned int,
        ZRenderD3DObjectLight*, unsigned int, unsigned int);
    virtual void FlushPrimsStrip(SDrawOrderList* group);
    virtual void FlushPrimsSprite(SDrawOrderList* group);
    virtual void FlushPrimsLineStrip(SDrawOrderList* group);
    virtual void FlushPrimsSplines(SDrawOrderList* group);
    virtual void FlushPrimsBones(SDrawOrderList* group);
    void FlushLitBones(SDrawOrderList* group);
    void FlushShaderBones(SDrawOrderList* group);
    virtual void FlushDebugGeoms();
    virtual void QueryCapabilities(SRenderCapabilities* result);
    virtual void SetRenderOption(unsigned int, unsigned int);
    virtual bool SetFogEnabled(bool);
    virtual void SetGamma(float gamma);
    virtual void OnPaint(HDC) {}
    virtual void OnSize(int, int);
    virtual void InitializeDevice();
    virtual void ShutdownDevice();
    virtual void ApplyMeshRenderState(unsigned int flags, unsigned int color, unsigned int alphaRef);
    virtual void DrawIndexedMesh(int primitive, ZRenderD3DMeshVertex* vertices,
        unsigned int vertexCount, unsigned short* indices, unsigned int indexCount);
    virtual void DrawSpriteQuads(const ZRenderD3DScaledSprite* input, unsigned int count,
        const float (*corners)[3], unsigned int color);
    // Descriptive names for the Windows device extension.
    virtual void SetupDeviceWindow(HWND window);
    virtual void Reserved348();
    virtual ZRenderD3DTextureManager* GetTextureManager() { return m_textureManager; }
    virtual void RecreateDrawingState();
    virtual void ApplySubmissionLights(ZRenderD3DSubmissionLights* lights);
    virtual void SetSubmissionLighting(bool enabled, SDrawOrderEntryData* submission, bool selectLights);
    virtual void BindBucketTexture(unsigned int texture, unsigned int frame, bool doubleModulate);
    virtual void SetShadowTexture(bool enabled, ZRenderD3DTextureObject* shadow);
    virtual void SetEnvironmentTexture(bool enabled, unsigned int texture, float opacity, unsigned int frame);
    virtual void SetBumpEnvironmentTexture(bool enabled, unsigned int texture,
        unsigned int bumpTexture, float opacity, float matrixScale, float scale, float offset,
        unsigned int frame, unsigned int bumpFrame);
    // Provisional names for the two Windows diagnostics called by EndScene.
    virtual void DrawShadowTextures();
    virtual void DrawFrameRate();
private:
    enum { LightingBatchSize = 16 };

    // Provisional Windows scratch storage shared by instances.
    static ZRenderD3DMeshVertex g_interpolatedVertices[LightingBatchSize];
    static float g_lightColors[LightingBatchSize][4];
    static float g_vertexColors[LightingBatchSize][3];
    static unsigned int g_shadowCount;
    static ZRenderD3DMeshVertex g_skinnedVertices[LightingBatchSize];
    static BoneTransformBuffer g_skinTransforms;

    inline void SetDiagnosticViewport(bool textured);
    BOOL FindDepthStencilFormat(UINT adapter, D3DDEVTYPE type, D3DFORMAT target, D3DFORMAT* result);
    // Provisional SDK names from the earlier renderer. These fields
    // have no observed retail reads or constructor assignments.
    DWORD m_dwMinDepthBits;
    DWORD m_dwMinStencilBits;
    D3DCAPS8 m_caps;
    IDirect3DDevice8* m_device;
    D3DPRESENT_PARAMETERS m_presentParameters;
    D3DSURFACE_DESC m_surface;
    ZRenderD3DTextureManager* m_textureManager;
    ZRenderD3DLegacyVertexBuffer* m_legacySkinnedVertices;
    unsigned char m_inScene;
    unsigned char m_useLegacySkinning;
    unsigned char m_useVertexShader;
    unsigned char m_clearStencil;
    unsigned char m_bumpEnvLuminance;
    unsigned char m_deviceReset;
    ZRenderD3DLegacyVertexBuffer* m_dynamicVertices;
    ZRenderD3DVertexBufferObject** m_meshVertexPages;
    ZRenderD3DVertexBufferObject* m_shaderVertices;
    ZRenderD3DIndexBufferObject* m_meshIndices;
    ZRenderD3DLegacyIndexBuffer* m_dynamicIndices;
    enum { ShadowTextureCount = 16 };
    ZRenderD3DTextureObject* m_shadowTextures[ShadowTextureCount];
    IDirect3DSurface8* m_savedRenderTarget;
    IDirect3DSurface8* m_savedDepthStencil;
    unsigned int m_verticesPerPage;
    unsigned int m_pageCount;
    int m_cachedDrawState;
    inline void SetStripModelView(const ZRenderD3DMeshRecord* record,
        const SDrawOrderEntryData* submission);
    inline void ApplyStripState(const ZRenderD3DMeshRecord* record);
    inline void ApplyEnvironmentState(const ZRenderD3DMeshRecord* record);
    __forceinline void RestoreBucketTexture(const ZRenderD3DMeshRecord* record);
    __forceinline void DrawBucketStrips(bool streamed, ZRenderD3DMeshRecord* record, unsigned int vertexCount,
        ZRenderD3DMeshRanges* mesh, const unsigned short* strips, unsigned int base);
    __forceinline void DrawBucketPasses(bool streamed, SDrawOrderEntry* entry, ZRenderD3DMeshRecord* record,
        ZDrawEntry* draw, unsigned int vertexCount, ZRenderD3DMeshRanges* mesh,
        const unsigned short* strips, unsigned int base);
    inline void DrawBoneStrips(const unsigned char* base, const ZRenderD3DMeshRecord* mesh,
        unsigned int vertexStart, unsigned int vertexCount);
    void DrawBucketEntry(SDrawOrderEntry* entry);
    void DrawQuadIndices(unsigned int count, unsigned int base);
    void DrawStreamedStrips(const unsigned short* strips, unsigned int vertexBase, unsigned int vertexCount,
        unsigned int triangleAdjustment, unsigned int* triangles, unsigned int* adjustmentTotal, unsigned int* calls);
};
#pragma pack(pop)

#endif
