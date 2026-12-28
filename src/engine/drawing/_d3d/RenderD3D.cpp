#include "RenderD3DPch.h"
#include "RenderD3D.h"
#include "engine/drawing/_wintel/renderd3d/renderwinteld3ddraw.h"
#include "RenderD3DMeshVertex.h"
#include "engine/system/sysinterface.h"
#include "zprimcontrold3d.h"
#include "engine/zstdlib/zbitmap.h"
#include "engine/drawing/_wintel/renderd3d/renderwinteld3dtex.h"
#include "RenderD3DDevice.h"
#include "RenderD3DStateCache.h"

// VC6 lays out these uninitialized definitions in reverse order.
ZRenderD3DDefaultTextures g_defaultTextures;

// The Windows span to the next texture record holds 12,288 transforms.
ZRenderD3DResourceParent::BoneTransformBuffer ZRenderD3DResource::g_skinTransforms;
ZRenderD3DMeshVertex ZRenderD3DResource::g_skinnedVertices[LightingBatchSize];
unsigned int ZRenderD3DResource::g_shadowCount;
float ZRenderD3DResource::g_vertexColors[LightingBatchSize][3];
float ZRenderD3DResource::g_lightColors[LightingBatchSize][4];
ZRenderD3DMeshVertex ZRenderD3DResource::g_interpolatedVertices[LightingBatchSize];
ZRenderD3D* g_renderD3D;

ZRenderD3DStateCache g_renderState = {0};
bool g_renderSceneDisabled = false;
IDirect3D8* g_direct3D = 0;
IDirect3DDevice8* g_pRenderDevice = 0;
unsigned int g_textureStageCount = 0;

// AssignName takes a writable name. The array declaration is inferred.
static char runtimeTextureName[] = "runtime";

#include "shaders.h"
#include "RenderD3DFogDefaults.h"

unsigned int g_zBufferEnabled = 0;
DWORD g_vertexShader = 0;

// Initial texture-filter settings used by CreateDrawingState.
// Values correspond to D3DTEXF_LINEAR, D3DTEXF_LINEAR, D3DTEXF_POINT, and 1x.
unsigned int g_magFilter = 2;
unsigned int g_minFilter = 2;
unsigned int g_mipFilter = 1;
unsigned int g_maxAnisotropy = 1;

static const unsigned int white = 0xffffffff;

unsigned int g_cursorPixels[16][16] =
{
    { 0, 0, 0, 0, 0, 0, 0, white, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, white, white, white, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, white, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, white, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, white, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, white, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, white, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, white, 0, 0 },
    { white, white, white, white, white, white, 0, 0, 0, white, white, white, white, white, white, 0 },
    { 0, white, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, white, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, white, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, white, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, white, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, white, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, white, white, white, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, white, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
};

// All three allocations call the out-of-line module operator.
extern "C" __declspec(dllexport) ZDllBase* __cdecl Create()
{
    g_renderD3D = new ZRenderD3D;
    return g_renderD3D;
}

ZRenderD3D::ZRenderD3D()
{
}

ZRenderD3D::~ZRenderD3D()
{
}

void ZRenderD3D::Init()
{
    ZRenderBaseDll::Init();
    SetTextureLevel(1);
}

ZRender* ZRenderD3D::SetupWindow(void* value)
{
    HWND window = static_cast<HWND>(value);
    ZRenderD3DResource* resource = new ZRenderD3DResource(
        g_pSysInterface->m_context, window, m_textureManager);
    resource->SetupDeviceWindow(window);
    m_textureManager = resource->GetTextureManager();
    return 0;
}

void ZRenderD3D::End() {}
void ZRenderD3D::VirtualA0() {}

void ZRenderD3D::AllocSequenceStart()
{
}

void ZRenderD3D::InstallPrimBuffer(void* first, unsigned int second)
{
    if (m_frame == 0)
    {
        m_frame = new ZPrimControlD3D(false);
    }
    ZRenderBaseDll::InitPrimPack();
    ZRender* state = g_pSysInterface->m_currentRender;
    if (state != 0)
    {
        static_cast<ZRenderD3DResource*>(state)->RecreateDrawingState();
    }
    ZRenderBaseDll::InstallPrimBuffer(first, second);
}

void ZRenderD3D::InstallTextureBuffer(void* buffer, unsigned int size)
{
    ZRenderBaseDll::InstallTextureBuffer(buffer, size);
    ZRenderD3DResource* renderer = static_cast<ZRenderD3DResource*>(g_pSysInterface->m_currentRender);
    renderer->GetTextureManager()->LoadTextureSet(static_cast<char*>(buffer));
}

unsigned int ZRenderD3D::ReserveTexture(unsigned int width, unsigned int height)
{
    ZRenderD3DTextureManager* manager = static_cast<ZRenderD3DTextureManager*>(m_textureManager);
    unsigned int texture = manager->ReserveRecord();
    unsigned int pixels[256 * 256];
    for (unsigned int y = 0; y < 256; ++y)
    {
        for (unsigned int x = 0; x < 256; ++x)
        {
            pixels[y * 256 + x] = ((static_cast<unsigned char>(x) ^ static_cast<unsigned char>(y)) & 1)
                ? 0xff00ff00 : 0xffff0000;
        }
    }
    ZRenderD3DRgbaBitmap bitmap(pixels, width, height, 0xff0000, 0xff00, 0xff, 0xff000000, 0);
    bitmap.m_textureId = texture;
    bitmap.AssignName(runtimeTextureName);
    ZTextureWintel* record = manager->GetRecord(texture, 0);
    manager->UploadBitmap(&bitmap, record);
    return texture;
}

void ZRenderD3D::UpdateTexture(unsigned int texture, const ZBitmap* bitmap)
{
    ZRenderD3DTextureManager* manager = static_cast<ZRenderD3DTextureManager*>(m_textureManager);
    ZTextureWintel* record = manager->GetRecord(texture, 0);
    manager->CopyBitmap(bitmap, record);
}
