#include "engine/drawing/_d3d/RenderD3DPch.h"
#include "engine/drawing/renderbase_inline.h"
#include "engine/drawing/_d3d/RenderD3DDevice.h"
#include "engine/drawing/_d3d/RenderD3DTextureStage.h"
#include "engine/drawing/_d3d/RenderD3DException.h"
#include "engine/drawing/_d3d/RenderD3DDrawMode.h"
#include "renderwinteld3ddraw.h"
#include "engine/drawing/_wintel/renderd3d/renderwinteld3dtex.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zmath.h"
#include <string.h>
#include <dxerr8.h>
#ifdef _DEBUG
#include "engine/system/syscom.h"
#endif
#include "engine/zstdlib/zbitmap.h"
#include "engine/drawing/_d3d/RenderD3DGpuBuffers.h"
#include "engine/drawing/_d3d/RenderD3DProjection.h"
#include "engine/system/module_debug.h"
#ifdef _DEBUG
#include "engine/system/uprintf.h"
#endif
#include "engine/zstdlib/zmath_inline.h"
#include "engine/drawing/_d3d/RenderD3DTextureObject.h"
#include "engine/zstdlib/console.h"
#include "engine/drawing/_d3d/RenderD3DText.inl"
#include "engine/geomsbase/zcamera.h"
#include "engine/texbase.inl"
#include "engine/timetype_scale.inl"
#include "engine/drawing/_d3d/RenderD3DStateCache.h"
#include "engine/drawing/_d3d/RenderD3DFrameRecord.h"
#include "engine/drawing/_d3d/RenderD3DFrameAnimation.h"
#include "engine/drawing/_d3d/RenderD3DSubmissionLights.h"
#include "engine/drawing/prims.h"
#include "engine/drawing/packedcolor.h"
#include "engine/drawing/_d3d/RenderD3DSpriteQuad.h"
#include "engine/drawing/_d3d/RenderD3DSkinning.h"
#include "engine/drawing/spritearray.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/ztreftab.h"
#include <math.h>

static inline DWORD FloatBits(float value)
{
    return *(DWORD*)&value;
}

ZRenderD3DTextureObject::ZRenderD3DTextureObject(IDirect3DDevice8* device, D3DFORMAT format, unsigned int width, unsigned int height)
    : m_width(width), m_height(height), m_device(device), m_texture(0), m_value(0)
{
    if (FAILED(m_device->CreateTexture(m_width, m_height, 1, D3DUSAGE_RENDERTARGET, format, D3DPOOL_DEFAULT, &m_texture)))
        m_device->CreateTexture(m_width, m_height, 1, 0, format, D3DPOOL_DEFAULT, &m_texture);
}

ZRenderD3DTextureObject::~ZRenderD3DTextureObject()
{
    if (m_texture)
        m_texture->Release();
}

ZRenderD3DVertexBufferObject::ZRenderD3DVertexBufferObject(unsigned int count, unsigned int stride, unsigned int format, IDirect3DDevice8* device)
    : ZRenderD3DVertexBufferBase(count, stride, format)
{
    device->CreateVertexBuffer(count * stride, 0, format, D3DPOOL_DEFAULT, &m_buffer);
}

ZRenderD3DVertexBufferObject::~ZRenderD3DVertexBufferObject()
{
    m_buffer->Release();
}

void* ZRenderD3DVertexBufferObject::Lock(unsigned int offset, unsigned int size)
{
    BYTE* result;
    m_buffer->Lock(offset, size, &result, 0);
    return result;
}

void ZRenderD3DVertexBufferObject::Unlock()
{
    m_buffer->Unlock();
}

ZRenderD3DIndexBufferObject::ZRenderD3DIndexBufferObject(unsigned int count, unsigned int stride, unsigned int format, IDirect3DDevice8* device)
    : ZRenderD3DIndexBufferBase(count, stride, format)
{
    device->CreateIndexBuffer(count * stride, D3DUSAGE_DONOTCLIP, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &m_buffer);
}

ZRenderD3DIndexBufferObject::~ZRenderD3DIndexBufferObject()
{
    m_buffer->Release();
}

void* ZRenderD3DIndexBufferObject::Lock(unsigned int offset, unsigned int size)
{
    BYTE* result;
    m_buffer->Lock(offset, size, &result, 0);
    return result;
}

void ZRenderD3DIndexBufferObject::Unlock()
{
    m_buffer->Unlock();
}

// Provisional D3D names. The February prototype retains this basis
// calculation immediately after a buffer Unlock method.
// All accessed fields agree with the 52-byte skinning prefix. The
// weights, indices and color in the two unread spans are inferred.
struct TangentVertex
{
    D3DXVECTOR3 pos;
    ZRenderD3DSkinnedVertex::Weights weight;
    unsigned char index[ZRenderD3DSkinnedVertex::MaxInfluences];
    D3DXVECTOR3 normal;
    DWORD color;
    float u, v;
    D3DXVECTOR3 tangent, bitangent, cross;
};

// Solve for one position component as a function of U and V. VC6
// expands the three components separately in the prototype.
#define ADD_TANGENT_AXIS(axis) \
    { \
        D3DXVECTOR3 p(v1.pos.axis - v0.pos.axis, v1.u - v0.u, v1.v - v0.v); \
        D3DXVECTOR3 q(v2.pos.axis - v0.pos.axis, v2.u - v0.u, v2.v - v0.v); \
        D3DXVECTOR3 n; \
        D3DXVec3Cross(&n, &p, &q); \
        if (fast_fabs(n.x) > 1e-12) \
        { \
            float inv = 1.0f / n.x; \
            v0.tangent.axis -= n.y * inv; \
            v0.bitangent.axis -= n.z * inv; \
            v1.tangent.axis -= n.y * inv; \
            v1.bitangent.axis -= n.z * inv; \
            v2.tangent.axis -= n.y * inv; \
            v2.bitangent.axis -= n.z * inv; \
        } \
    }

// The unsigned strip bound assumes at least two indices.
void __fastcall BuildTangentBasis(TangentVertex* verts, unsigned int numVerts,
    const WORD* indices, unsigned int numIndices)
{
    for (unsigned int i = 0; i < numVerts; ++i)
    {
        verts[i].tangent = D3DXVECTOR3(0, 0, 0);
        verts[i].bitangent = D3DXVECTOR3(0, 0, 0);
    }
    for (i = 0; i < numIndices - 2; ++i)
    {
        unsigned int a = indices[i], b, c;
        if (i & 1)
        {
            b = indices[i + 2];
            c = indices[i + 1];
        }
        else
        {
            b = indices[i + 1];
            c = indices[i + 2];
        }
        if (a == b || b == c || c == a)
            continue;
        TangentVertex& v0 = verts[a];
        TangentVertex& v1 = verts[b];
        TangentVertex& v2 = verts[c];
        ADD_TANGENT_AXIS(x)
        ADD_TANGENT_AXIS(y)
        ADD_TANGENT_AXIS(z)
    }
    for (i = 0; i < numVerts; ++i)
    {
        TangentVertex& v = verts[i];
        D3DXVec3Normalize(&v.tangent, &v.tangent);
        D3DXVec3Normalize(&v.bitangent, &v.bitangent);
        D3DXVec3Cross(&v.cross, &v.tangent, &v.bitangent);
        D3DXVECTOR3 normal(v.normal.x, v.normal.y, v.normal.z);
        if (vdot(normal, v.cross) < 0.0f)
            v.cross = -v.cross;
    }
}

#undef ADD_TANGENT_AXIS

class ZExceptionRenderD3D : public ZExceptionRender
{
public:
    explicit ZExceptionRenderD3D(char* message) : ZExceptionRender("Direct3D", message) {}
};

// The original atlas loop continues into the data following the 128 glyphs.
extern unsigned char MiniFont[][8];
extern float g_fontCoordinates[256][2];

extern DWORD g_shaderProgram[];
extern unsigned int g_magFilter;
extern unsigned int g_minFilter;
extern unsigned int g_mipFilter;
extern unsigned int g_maxAnisotropy;
extern unsigned int g_zBufferEnabled;
extern unsigned int g_cursorPixels[16][16];

// SetProjection uses this diagnostic in the earlier image and the
// optional module handler in retail. Apply the same switch to ReportResult.
#ifdef _DEBUG
#define D3D_DEBUG_BREAK() do { \
    g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("INT3 in %s at line %d", __FILE__, __LINE__); \
    ZDebugBreak(); \
} while (0)
#else
#define D3D_DEBUG_BREAK() ModuleDebugBreak()
#endif

// ReportResult is provisional. The earlier D3D renderer reports errors
// before Perspective.
// Retail has no surviving caller. Its import order places g_pSysCom
// after the direct inputs, excluding the two prototype log calls here.
void __fastcall ReportResult(HRESULT result)
{
    const char* text = DXGetErrorString8A(result);
#ifdef _DEBUG
    g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("D3D Error: (%08x) %s", result, text);
#endif
    D3D_DEBUG_BREAK();
}

void ZRenderD3DProjection::Perspective(float left, float right, float bottom, float top,
                                       float nearZ, float farZ)
{
    _11 = (2.0f * nearZ) / (right - left);
    _12 = 0;
    _13 = 0;
    _14 = 0;
    _21 = 0;
    _22 = (2.0f * nearZ) / (top - bottom);
    _23 = 0;
    _24 = 0;
    _31 = (left + right) / (right - left);
    _32 = (bottom + top) / (top - bottom);
    _33 = farZ / (farZ - nearZ);
    _34 = 1;
    _41 = 0;
    _42 = 0;
    _43 = -1.0f * (nearZ * farZ) / (farZ - nearZ);
    _44 = 0;
}

void ZRenderD3DProjection::Orthographic(float left, float right, float bottom, float top,
                                        float nearZ, float farZ)
{
    _11 = 2.0f / (right - left);
    _21 = 0;
    _31 = 0;
    _41 = -((left + right) / (right - left));
    _12 = 0;
    _22 = 2.0f / (top - bottom);
    _32 = 0;
    _42 = -((bottom + top) / (top - bottom));
    _13 = 0;
    _23 = 0;
    _33 = -2.0f / (farZ - nearZ);
    _43 = -((nearZ + farZ) / (farZ - nearZ));
    _14 = 0;
    _24 = 0;
    _34 = 0;
    _44 = 1;
}

ZRenderD3DResource::ZRenderD3DResource(HINSTANCE context, HWND parent, void* previous)
    : ZRenderD3DResourceParent(context, parent), m_bumpEnvLuminance(1)
{
    m_device = 0;
    m_textureManager = 0;
    m_legacySkinnedVertices = 0;
    m_inScene = 0;
    m_useLegacySkinning = 0;
    m_useVertexShader = 0;
    m_clearStencil = 0;
    m_deviceReset = 0;
    m_dynamicVertices = 0;
    m_meshVertexPages = 0;
    m_shaderVertices = 0;
    m_dynamicIndices = 0;
    memset(m_shadowTextures, 0, sizeof(m_shadowTextures));
}

ZRenderD3DResource::~ZRenderD3DResource()
{
    if (m_initialized)
        ShutdownDevice();
}

static inline HRESULT CheckDepthFormat(D3DFORMAT adapter, D3DFORMAT depth)
{
    return g_direct3D->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, adapter,
        D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, depth);
}

// Cache allocation and the actual GPU buffers need identical capacities.
enum { MeshVertexCount = 0x20000, SkinnedVertexCount = 0x8000, MeshIndexCount = 0x38000 };

void ZRenderD3DResource::InitializeDevice()
{
    if (!g_direct3D)
    {
        g_direct3D = Direct3DCreate8(D3D_SDK_VERSION);
        if (!g_direct3D)
            throw ZExceptionRenderD3D("Unable to create Direct3D8");
    }
    else
        g_direct3D->AddRef();

    g_direct3D->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &m_caps);
    DWORD behavior = D3DCREATE_HARDWARE_VERTEXPROCESSING;
    if (!(m_caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) ||
        g_pSysInterface->m_renderer->m_disableHardwareTnL)
        behavior = D3DCREATE_SOFTWARE_VERTEXPROCESSING;
    if (D3DSHADER_VERSION_MAJOR(m_caps.VertexShaderVersion) >= 1 &&
        D3DSHADER_VERSION_MINOR(m_caps.VertexShaderVersion) >= 1)
        m_useVertexShader = 1;
    if (m_useVertexShader && D3DSHADER_VERSION_MAJOR(m_caps.PixelShaderVersion) < 1)
        m_useVertexShader = 0;
    char* value;
    if (g_pSysInterface->GetOption("DisableVertexShader", &value))
        m_useVertexShader = 0;

    D3DDISPLAYMODE mode;
    if (FAILED(g_direct3D->GetAdapterDisplayMode(0, &mode)))
        throw ZExceptionRenderD3D("Unable to get adapter display mode");
    D3DFORMAT format = mode.Format;
    if (g_pSysInterface->m_fullscreen)
        format = g_pSysInterface->m_colorBits == 32 ? D3DFMT_X8R8G8B8 : D3DFMT_R5G6B5;

    memset(&m_presentParameters, 0, sizeof(m_presentParameters));
    m_presentParameters.Windowed = !g_pSysInterface->m_fullscreen;
    m_presentParameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
    if (g_pSysInterface->m_renderer->m_tripleBuffering)
        m_presentParameters.BackBufferCount = 2;
    else
        m_presentParameters.BackBufferCount = 1;
    m_presentParameters.BackBufferFormat = format;
    m_presentParameters.BackBufferWidth = g_pSysInterface->m_displayWidth;
    m_presentParameters.BackBufferHeight = g_pSysInterface->m_displayHeight;
    m_presentParameters.EnableAutoDepthStencil = TRUE;
    m_presentParameters.AutoDepthStencilFormat = D3DFMT_D32;
    if (g_pSysInterface->m_fullscreen)
    {
        if (g_pSysInterface->m_renderer->m_disableVSync)
            m_presentParameters.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
        else
            m_presentParameters.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    }
    if (g_pSysInterface->m_renderer->m_refreshRate && g_pSysInterface->m_fullscreen)
        m_presentParameters.FullScreen_RefreshRateInHz = g_pSysInterface->m_renderer->m_refreshRate;
    if (g_pSysInterface->m_fullscreen)
    {
        if (g_pSysInterface->m_renderer->m_multisample == 1)
            g_pSysInterface->m_renderer->m_multisample = 0;
        if (g_pSysInterface->m_renderer->m_multisample > 16)
            g_pSysInterface->m_renderer->m_multisample = 16;
        D3DMULTISAMPLE_TYPE samples = static_cast<D3DMULTISAMPLE_TYPE>(g_pSysInterface->m_renderer->m_multisample);
        if (samples)
        {
            if (SUCCEEDED(g_direct3D->CheckDeviceMultiSampleType(0, D3DDEVTYPE_HAL, mode.Format, FALSE, samples)))
                m_presentParameters.MultiSampleType = samples;
            else
                g_pSysInterface->m_renderer->m_multisample = 0;
        }
    }
    else
        g_pSysInterface->m_renderer->m_multisample = 0;

    if (g_pSysInterface->m_colorBits == 16)
        throw ZExceptionRenderD3D("This program must run in 32bit color mode");
    if (FAILED(g_direct3D->CheckDeviceFormat(0, D3DDEVTYPE_HAL, format, D3DUSAGE_DEPTHSTENCIL,
        D3DRTYPE_SURFACE, m_presentParameters.AutoDepthStencilFormat)))
    {
        m_presentParameters.AutoDepthStencilFormat = D3DFMT_D24X8;
        if (FAILED(CheckDepthFormat(format, D3DFMT_D24X8)))
        {
            m_presentParameters.AutoDepthStencilFormat = D3DFMT_D24S8;
            m_clearStencil = 1;
            if (FAILED(CheckDepthFormat(format, D3DFMT_D24S8)))
            {
                m_clearStencil = 0;
                m_presentParameters.AutoDepthStencilFormat = D3DFMT_D16;
                if (FAILED(CheckDepthFormat(format, D3DFMT_D16)))
                    throw ZExceptionRenderD3D("Unable to create device. Try changing resolution or color depth");
            }
        }
    }

    HRESULT result = g_direct3D->CreateDevice(0, D3DDEVTYPE_HAL, m_window,
        behavior, &m_presentParameters, &m_device);
    if (FAILED(result))
    {
        if (result == D3DERR_OUTOFVIDEOMEMORY)
            throw ZExceptionRenderD3D("Not enough video memory. Try changing resolution of color depth");
        throw ZExceptionRenderD3D("Unable to create device. Try changing resolution of color depth");
    }

    m_textureManager = new ZRenderD3DTextureManager(m_device);
    m_textureManager->SelectFormats(format);
    if (!m_textureManager->HasBumpFormat())
        g_pSysInterface->m_renderer->m_disableEMBM = 1;
    else if (!m_textureManager->HasLuminanceBumpFormat())
        m_bumpEnvLuminance = 0;
    if (!m_textureManager->HasDXT1Format())
        g_pSysInterface->m_renderer->m_disableDXT = 1;

    g_pRenderDevice = m_device;
    D3DADAPTER_IDENTIFIER8 identifier;
    g_direct3D->GetAdapterIdentifier(0, D3DENUM_NO_WHQL_LEVEL, &identifier);
    unsigned int driverVersion = identifier.DriverVersion.LowPart;
    if (identifier.VendorId == 0x10de && identifier.DeviceId == 0x101)
        g_pSysInterface->m_shadowDetail = 0;
    m_verticesPerPage = MeshVertexCount;
    if (identifier.VendorId == 0x10de && LOWORD(driverVersion) < 4000)
        m_verticesPerPage = 0x10000;
    if (!_strnicmp("3DFX", identifier.Description, 4))
        g_pSysInterface->m_renderer->m_disableDXT = 1;
    m_pageCount = (m_verticesPerPage + MeshVertexCount - 1) / m_verticesPerPage;

    g_textureStageCount = m_caps.MaxSimultaneousTextures;
    unsigned int stage;
    for (stage = 0; stage < g_textureStageCount; ++stage)
    {
        SetStageState(stage, D3DTSS_COLOROP, D3DTOP_MODULATE, g_renderState.stageColorOp);
        SetStageState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE, g_renderState.stageColorArg1);
        SetStageState(stage, D3DTSS_COLORARG2, D3DTA_CURRENT, g_renderState.stageColorArg2);
        DWORD passes = 0;
        if (FAILED(m_device->ValidateDevice(&passes)) || passes > 1)
            break;
    }
    for (stage = g_textureStageCount - 1; stage != ~0U; --stage)
    {
        SetStageState(stage, D3DTSS_COLOROP, D3DTOP_DISABLE, g_renderState.stageColorOp);
        SetStageState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE, g_renderState.stageColorArg1);
        SetStageState(stage, D3DTSS_COLORARG2, D3DTA_CURRENT, g_renderState.stageColorArg2);
    }
    if (g_pSysInterface->m_renderer->m_disableMultitexture)
        g_textureStageCount = 1;
    if (g_pSysInterface->m_renderer->m_gammaValue != 1.0f)
        SetGamma(g_pSysInterface->m_renderer->m_gammaValue);

    g_defaultTextures.font.SetUserData(0);
    g_defaultTextures.shadow.SetUserData(0);
    g_defaultTextures.white.SetUserData(0);
    CreateDrawingState();
    {
        ZRenderD3DRgbaBitmap bitmap(&g_cursorPixels[0][0], 16, 16, 0xff0000, 0xff00, 0xff, 0xff000000, 0);
        bitmap.AssignName("Mouse16x16");
        m_textureManager->UploadBitmap(&bitmap, &g_defaultTextures.cursor);
    }
    ClearViewport(3, 0);
    PresentFrame();
    ClearViewport(3, 0);
    PresentFrame();
    m_initialized = true;
    SetTextureStageCount(g_textureStageCount);
    m_cache = new ZDrawBaseGeomsD3D(m_pageCount, m_verticesPerPage,
        SkinnedVertexCount, MeshIndexCount);
    g_pRenderDevice = 0;
}

void ZRenderD3DResource::ShutdownDevice()
{
    delete m_cache;
    ReleaseDrawingState();
    if (m_useVertexShader)
        m_device->DeleteVertexShader(g_vertexShader);
    delete m_textureManager;
    if (g_defaultTextures.cursor.GetUserData())
        static_cast<IUnknown*>(g_defaultTextures.cursor.GetUserData())->Release();
    m_device->Release();
    g_direct3D->Release();
    m_initialized = false;
}

void ZRenderD3DResource::OnSize(int width, int height)
{
    if (g_pSysInterface->m_fullscreen)
    {
        width = g_pSysInterface->m_displayWidth;
        height = g_pSysInterface->m_displayHeight;
    }
    if (m_initialized)
    {
        m_presentParameters.BackBufferWidth = width;
        m_presentParameters.BackBufferHeight = height;
        PresentFrame();
    }
    SetSize(width, height);
}

void ZRenderD3DResource::ReleaseDrawingState()
{
    if (m_dynamicVertices)
    {
        delete m_dynamicVertices;
        m_dynamicVertices = 0;
    }
    if (m_legacySkinnedVertices)
    {
        delete m_legacySkinnedVertices;
        m_legacySkinnedVertices = 0;
    }
    if (m_meshIndices)
    {
        delete m_meshIndices;
        m_meshIndices = 0;
    }
    if (m_dynamicIndices)
    {
        delete m_dynamicIndices;
        m_dynamicIndices = 0;
    }
    if (m_meshVertexPages)
    {
        for (unsigned int i = 0; i < m_pageCount; ++i)
            delete m_meshVertexPages[i];
        delete[] m_meshVertexPages;
        m_meshVertexPages = 0;
    }
    if (m_shaderVertices)
    {
        delete m_shaderVertices;
        m_shaderVertices = 0;
    }
    for (unsigned int i = 0; i < ShadowTextureCount; ++i)
    {
        if (m_shadowTextures[i])
        {
            delete m_shadowTextures[i];
            m_shadowTextures[i] = 0;
        }
    }
    if (g_defaultTextures.font.GetUserData())
    {
        static_cast<IUnknown*>(g_defaultTextures.font.GetUserData())->Release();
        g_defaultTextures.font.SetUserData(0);
    }
    if (g_defaultTextures.shadow.GetUserData())
    {
        static_cast<IUnknown*>(g_defaultTextures.shadow.GetUserData())->Release();
        g_defaultTextures.shadow.SetUserData(0);
    }
    if (g_defaultTextures.white.GetUserData())
    {
        static_cast<IUnknown*>(g_defaultTextures.white.GetUserData())->Release();
        g_defaultTextures.white.SetUserData(0);
    }
}

void ZRenderD3DResource::CreateDrawingState()
{
    IDirect3DSurface8* surface;
    m_device->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &surface);
    surface->GetDesc(&m_surface);
    surface->Release();

    if (m_useVertexShader)
        m_shaderVertices = new ZRenderD3DVertexBufferObject(
            SkinnedVertexCount, sizeof(ZRenderD3DSkinnedVertex), 0, m_device);
    else if (m_useLegacySkinning)
        m_legacySkinnedVertices = new ZRenderD3DLegacyVertexBuffer(
            m_device, sizeof(ZRenderD3DSkinnedVertex),
            D3DFVF_XYZB4 | D3DFVF_LASTBETA_UBYTE4 | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    m_dynamicVertices = new ZRenderD3DLegacyVertexBuffer(m_device, sizeof(ZRenderD3DMeshVertex), ZRenderD3DMeshVertex::FVF);
    m_dynamicIndices = new ZRenderD3DLegacyIndexBuffer(m_device);
    m_meshVertexPages = new ZRenderD3DVertexBufferObject*[m_pageCount];
    for (unsigned int i = 0; i < m_pageCount; ++i)
        m_meshVertexPages[i] = new ZRenderD3DVertexBufferObject(m_verticesPerPage, sizeof(ZRenderD3DMeshVertex), ZRenderD3DMeshVertex::FVF, m_device);
    m_meshIndices = new ZRenderD3DIndexBufferObject(MeshIndexCount, sizeof(unsigned short), 0, m_device);
    for (int t = 0; t < ShadowTextureCount; ++t)
        m_shadowTextures[t] = new ZRenderD3DTextureObject(m_device, m_surface.Format, 128, 128);

    unsigned int* pixels = new unsigned int[128 * 128];
    for (int p = 0; p < 128 * 128; ++p)
        pixels[p] = 0xffffff;
    for (int glyph = 0; glyph < 256; ++glyph)
    {
        int x = (glyph % 16) * 8;
        int y = (glyph / 16) * 8;
        g_fontCoordinates[glyph][0] = (x + 0.5f) / 128.0f;
        g_fontCoordinates[glyph][1] = (y + 0.5f) / 128.0f;
        int row = y * 128 + x;
        for (int r = 0; r < 6; ++r)
        {
            unsigned char bits = MiniFont[glyph][r];

            for (int c = 0; c < 5; ++c)
            {
                pixels[row + c] = (bits & 0x80) ? 0xffffffff : 0;
                bits <<= 1;
            }
            row += 128;
        }
    }
    {
        ZRenderD3DRgbaBitmap bitmap(pixels, 128, 128, 0xff0000, 0xff00, 0xff, 0xff000000, 0);
        bitmap.AssignName("Font8x8");
        bitmap.m_flags = 0;
        m_textureManager->UploadBitmap(&bitmap, &g_defaultTextures.font);
        delete[] pixels;
    }
    {
        unsigned int colors[2] = {0, 0xffffffff};
        ZRenderD3DRgbaBitmap bitmap(colors, 2, 1, 0xff0000, 0xff00, 0xff, 0xff000000, 0);
        bitmap.AssignName("ShadowClip1x2");
        bitmap.m_flags = 0;
        m_textureManager->UploadBitmap(&bitmap, &g_defaultTextures.shadow);
    }
    {
        unsigned int color = 0xffffffff;
        ZRenderD3DRgbaBitmap bitmap(&color, 1, 1, 0xff0000, 0xff00, 0xff, 0xff000000, 0);
        bitmap.AssignName("White1x1");
        bitmap.m_flags = 0;
        m_textureManager->UploadBitmap(&bitmap, &g_defaultTextures.white);
    }

    m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    m_device->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
    m_device->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_COLOR1);
    g_zBufferEnabled = 1;
    m_device->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    m_device->SetTextureStageState(0, D3DTSS_MINFILTER, g_minFilter);
    m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, g_magFilter);
    m_device->SetTextureStageState(0, D3DTSS_MIPFILTER, g_mipFilter);
    m_device->SetTextureStageState(0, D3DTSS_MAXANISOTROPY, g_maxAnisotropy);
    m_device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
    m_device->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_PASSTHRU);
    if (g_pSysInterface->m_renderer->m_anisotropic)
        SetRenderOption(RenderOption::Anisotropy, g_pSysInterface->m_renderer->m_anisotropic);
    if (g_pSysInterface->m_renderer->m_trilinearFiltering)
        SetRenderOption(RenderOption::Trilinear, 1);
    else
        SetRenderOption(RenderOption::Trilinear, 0);
    if (g_pSysInterface->m_renderer->m_multisample)
        m_device->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, TRUE);
    if (g_pSysInterface->m_colorBits == 16 && (m_caps.RasterCaps & D3DPRASTERCAPS_DITHER))
        m_device->SetRenderState(D3DRS_DITHERENABLE, TRUE);
    if (m_useVertexShader)
    {
        // ZRenderD3DSkinnedVertex in vsmps.vsh register order. v2 uses
        // D3DCOLOR channel ordering even though it holds bone indices.
        DWORD declaration[] = {
            D3DVSD_STREAM(0),
            D3DVSD_REG(0, D3DVSDT_FLOAT3),
            D3DVSD_REG(1, D3DVSDT_FLOAT3),
            D3DVSD_REG(2, D3DVSDT_D3DCOLOR),
            D3DVSD_REG(3, D3DVSDT_FLOAT3),
            D3DVSD_REG(4, D3DVSDT_D3DCOLOR),
            D3DVSD_REG(5, D3DVSDT_FLOAT2),
            D3DVSD_END()
        };
        m_device->CreateVertexShader(declaration, g_shaderProgram, &g_vertexShader, 0);
    }
}

void ZRenderD3DResource::PushState() {}
void ZRenderD3DResource::PopState() {}

void ZRenderD3DResource::RecreateDrawingState()
{
    ReleaseDrawingState();
    CreateDrawingState();
}

void ZRenderD3DResource::Reserved348() {}

static inline unsigned int QueryMultisampleSupport(const D3DFORMAT& format, unsigned int& flags)
{
    unsigned int samples = 0;
    for (unsigned int i = 0; i < 16; ++i)
    {
        if (i == 0 || i == 1)
            continue;
        if (SUCCEEDED(g_direct3D->CheckDeviceMultiSampleType(0, D3DDEVTYPE_HAL,
            format, FALSE, static_cast<D3DMULTISAMPLE_TYPE>(i))))
        {
            flags |= SRenderCapabilities::Multisample;
            samples |= 1 << (i - 1);
        }
    }
    return samples;
}

void ZRenderD3DResource::QueryCapabilities(SRenderCapabilities* result)
{
    unsigned int flags = 0;
    unsigned int samples = QueryMultisampleSupport(m_presentParameters.BackBufferFormat, flags);
    if (m_caps.RasterCaps & D3DPRASTERCAPS_ANISOTROPY)
        flags |= SRenderCapabilities::Anisotropy;
    if (m_textureManager->HasDXT1Format())
        flags |= SRenderCapabilities::DXT;
    if (m_textureManager->HasBumpFormat())
        flags |= SRenderCapabilities::EMBM;
    // The converted temporary keeps VC6 from sharing the two 0x20000 masks in ESI.
    const unsigned int& filterCaps = m_caps.TextureFilterCaps;
    if (filterCaps & D3DPTFILTERCAPS_MIPFLINEAR)
        flags |= SRenderCapabilities::Trilinear;
    result->sampleMask = samples;
    result->flags = flags;
}

void ZRenderD3DResource::SetRenderOption(unsigned int option, unsigned int value)
{
    switch (option)
    {
    case RenderOption::Anisotropy:
    {
        const DWORD maxAnisotropy = m_caps.MaxAnisotropy;
        if (maxAnisotropy > 1)
        {
            if (value)
            {
                g_maxAnisotropy = maxAnisotropy;
                g_magFilter = g_minFilter = D3DTEXF_ANISOTROPIC;
            }
            else
            {
                g_maxAnisotropy = 1;
                g_magFilter = g_minFilter = D3DTEXF_LINEAR;
            }
            m_device->SetTextureStageState(0, D3DTSS_MINFILTER, g_minFilter);
            m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, g_magFilter);
            m_device->SetTextureStageState(0, D3DTSS_MAXANISOTROPY, g_maxAnisotropy);
            g_pSysInterface->m_renderer->m_anisotropic = value;
        }
#ifdef _DEBUG
        else
            REH2_UPRINTF("WARNING: Anisotropic filtering not supported");
#endif
        break;
    }
    case RenderOption::Multisample:
        if (SUCCEEDED(g_direct3D->CheckDeviceMultiSampleType(0, D3DDEVTYPE_HAL,
                m_presentParameters.BackBufferFormat, FALSE, static_cast<D3DMULTISAMPLE_TYPE>(value))))
        {
            g_pSysInterface->m_renderer->m_multisample = value;
            g_pSysInterface->m_displaySettingsChanged = true;
        }
        break;
    case RenderOption::EMBM:
        if (m_textureManager->HasBumpFormat())
            g_pSysInterface->m_renderer->m_disableEMBM = !value;
        break;
    case RenderOption::Trilinear:
        if (m_caps.TextureFilterCaps & D3DPTFILTERCAPS_MIPFLINEAR)
        {
            if (value)
            {
                for (unsigned int stage = 0; stage < g_textureStageCount; ++stage)
                    m_device->SetTextureStageState(stage, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
                g_mipFilter = D3DTEXF_LINEAR;
            }
            else
            {
                for (unsigned int stage = 0; stage < g_textureStageCount; ++stage)
                    m_device->SetTextureStageState(stage, D3DTSS_MIPFILTER, D3DTEXF_POINT);
                g_mipFilter = D3DTEXF_POINT;
            }
            g_pSysInterface->m_renderer->m_trilinearFiltering = value != 0;
        }
#ifdef _DEBUG
        else
            REH2_UPRINTF("WARNING: Trilinear filtering not supported");
#endif
        break;
    case RenderOption::DXT:
        if (m_textureManager->HasDXT1Format())
        {
            if (value)
                g_pSysInterface->m_renderer->m_disableDXT = false;
            else
                g_pSysInterface->m_renderer->m_disableDXT = true;
        }
        break;
    default:
        ZRenderD3DWindowState::SetRenderOption(option, value);
    }
}

bool ZRenderD3DResource::BeginScene()
{
    if (g_renderSceneDisabled)
        return false;
    ZRenderD3DWindowState::BeginScene();
    if (FAILED(m_device->BeginScene()))
        return false;
    m_inScene = 1;
    g_pRenderDevice = m_device;
    return true;
}

bool ZRenderD3DResource::EndScene()
{
    DrawFrameRate();
    DrawShadowTextures();
    m_device->EndScene();
    g_pRenderDevice = 0;
    m_inScene = 0;
    return true;
}

void ZRenderD3DResource::SetState()
{
    m_device->SetRenderState(D3DRS_SRCBLEND, g_renderState.sourceBlend);
    m_device->SetRenderState(D3DRS_DESTBLEND, g_renderState.destinationBlend);
    m_device->SetRenderState(D3DRS_ALPHABLENDENABLE, g_renderState.alphaBlendEnabled);
    m_device->SetRenderState(D3DRS_ZWRITEENABLE, g_renderState.depthWriteEnabled);
    m_device->SetRenderState(D3DRS_ZFUNC, g_renderState.depthFunction);
    m_device->SetRenderState(D3DRS_ALPHAFUNC, g_renderState.alphaFunction);
    m_device->SetRenderState(D3DRS_ALPHATESTENABLE, g_renderState.alphaTestEnabled);
    m_device->SetRenderState(D3DRS_FOGENABLE, g_renderState.fogEnabled);
    m_device->SetRenderState(D3DRS_FOGCOLOR, g_renderState.fogColor);
    m_device->SetRenderState(D3DRS_FOGSTART, *reinterpret_cast<DWORD*>(&g_renderState.fogStart));
    m_device->SetRenderState(D3DRS_FOGEND, *reinterpret_cast<DWORD*>(&g_renderState.fogEnd));
    m_device->SetRenderState(D3DRS_LIGHTING, g_renderState.lightingEnabled);
    if (g_renderState.cullEnabled)
        m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    else
        m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);

    for (unsigned int stage = 0; stage < g_textureStageCount; ++stage)
    {
        m_device->SetTexture(stage, g_renderState.boundTextures[stage]);
        m_device->SetTextureStageState(stage, D3DTSS_COLOROP, g_renderState.stageColorOp[stage]);
        m_device->SetTextureStageState(stage, D3DTSS_COLORARG1, g_renderState.stageColorArg1[stage]);
        m_device->SetTextureStageState(stage, D3DTSS_COLORARG2, g_renderState.stageColorArg2[stage]);
        m_device->SetTextureStageState(stage, D3DTSS_ALPHAOP, g_renderState.stageAlphaOp[stage]);
        m_device->SetTextureStageState(stage, D3DTSS_ALPHAARG1, g_renderState.stageAlphaArg1[stage]);
        m_device->SetTextureStageState(stage, D3DTSS_ALPHAARG2, g_renderState.stageAlphaArg2[stage]);
    }
    m_device->SetStreamSource(0, g_renderState.streamBuffers[0], g_renderState.streamStrides[0]);
    m_device->SetIndices(g_renderState.boundIndices, g_renderState.baseVertexIndex);
    m_device->SetVertexShader(g_renderState.currentVertexShader);
    m_device->SetPixelShader(g_renderState.currentPixelShader);
}

void ZRenderD3DResource::ResetState()
{
    g_renderState.sourceBlend = D3DBLEND_ONE;
    g_renderState.destinationBlend = D3DBLEND_ZERO;
    g_renderState.alphaBlendEnabled = 0;
    g_renderState.depthWriteEnabled = 1;
    g_renderState.depthFunction = D3DCMP_LESSEQUAL;
    g_renderState.depthWriteDisabled = 0;
    g_renderState.alphaTestEnabled = 0;
    g_renderState.alphaFunction = D3DCMP_ALWAYS;
    g_renderState.lightingEnabled = 0;
    g_renderState.cullEnabled = 1;
    g_renderState.fogEnabled = 1;
    g_renderState.fogColor = 0;
    g_renderState.sceneFogColor = 0;
    g_renderState.blackFogColor = 0xff000000;
    g_renderState.whiteFogColor = 0xffffffff;
    g_renderState.fogStart = 0.7f;
    g_renderState.fogEnd = 1.0f;
    g_renderState.fogBlocked = 0;

    for (unsigned int stage = 0; stage < g_textureStageCount; ++stage)
    {
        g_renderState.boundTextures[stage] = 0;
        g_renderState.stageColorOp[stage] = D3DTOP_DISABLE;
        g_renderState.stageColorArg1[stage] = D3DTA_TEXTURE;
        g_renderState.stageColorArg2[stage] = D3DTA_CURRENT;
        g_renderState.stageAlphaOp[stage] = D3DTOP_DISABLE;
        g_renderState.stageAlphaArg1[stage] = D3DTA_TEXTURE;
        g_renderState.stageAlphaArg2[stage] = D3DTA_CURRENT;
    }
    for (unsigned int i = 0; i < 2; ++i)
    {
        g_renderState.streamBuffers[i] = 0;
        g_renderState.streamStrides[i] = 0;
    }
    g_renderState.boundIndices = 0;
    g_renderState.currentVertexShader = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;
    g_renderState.currentPixelShader = 0;
    SetState();
}

#include "engine/drawing/renderwin_state.inl"

void ZRenderD3DResource::SetViewport(float x, float y, float width, float height)
{
    int viewportHeight = static_cast<int>(height);
    int top = GetSizeY() - static_cast<int>(y) - viewportHeight;
    D3DVIEWPORT8 viewport;
    viewport.X = static_cast<int>(x);
    viewport.Y = top;
    viewport.Width = static_cast<int>(width);
    viewport.Height = viewportHeight;
    viewport.MinZ = 0.0f;
    viewport.MaxZ = 1.0f;
    m_device->SetViewport(&viewport);
}

void ZRenderD3DResource::ClearViewport(unsigned int buffers, unsigned int color)
{
    DWORD flags = 0;
    if (buffers & 1)
        flags = D3DCLEAR_TARGET;
    if (buffers & 2)
    {
        flags |= D3DCLEAR_ZBUFFER;
        if (m_clearStencil)
            flags |= D3DCLEAR_STENCIL;
    }
    m_device->Clear(0, 0, flags, color, 1.0f, 0);
}

void ZRenderD3DResource::SetProjection(float left, float right, float bottom, float top,
                                       float nearZ, float farZ, bool orthographic)
{
    ZRenderD3DProjection matrix;
    if (!orthographic)
        matrix.Perspective(left, right, bottom, top, nearZ, farZ);
    else
        D3D_DEBUG_BREAK();
    m_device->SetTransform(D3DTS_PROJECTION, &matrix);
}

void ZRenderD3DResource::SetModelView(const float* axes,
    const float* position, float offset, float scale)
{
    D3DMATRIX world;
    if (axes && position)
    {
        if (offset != 0)
        {
            float length = vnorm(world.m[3], position);
            vscalar(world.m[3], length - offset);
        }
        else
            vcpy(world.m[3], position);
        if (scale != 0 && scale != 1)
        {
            vscalar(world.m[0], axes + 6, scale);
            vscalar(world.m[1], axes + 3, scale);
            vscalar(world.m[2], axes, scale);
            vscalar(world.m[3], scale);
        }
        else
        {
            vcpy(world.m[0], axes + 6);
            vcpy(world.m[1], axes + 3);
            vcpy(world.m[2], axes);
        }
    }
    else
    {
        vset(world.m[0], 1, 0, 0);
        vset(world.m[1], 0, 1, 0);
        vset(world.m[2], 0, 0, 1);
        vset(world.m[3], 0, 0, 0);
    }
    world._44 = 1;
    world._34 = 0;
    world._24 = 0;
    world._14 = 0;
    m_device->SetTransform(D3DTS_WORLD, &world);
}

void ZRenderD3DResource::SetFog(float start, float end, unsigned int color)
{
    g_renderState.sceneFogColor = color | 0xff000000;
    g_renderState.fogStart = start;
    g_renderState.fogEnd = end;
    m_device->SetRenderState(D3DRS_FOGCOLOR, g_renderState.sceneFogColor);
    m_device->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    m_device->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    m_device->SetRenderState(D3DRS_FOGSTART, *reinterpret_cast<DWORD*>(&g_renderState.fogStart));
    m_device->SetRenderState(D3DRS_FOGEND, *reinterpret_cast<DWORD*>(&g_renderState.fogEnd));
}

static inline void SetDepthWriteState(int value)
{
    SetCachedState(D3DRS_ZWRITEENABLE, value, g_renderState.depthWriteEnabled);
}

static inline void SetDepthFunction(int value)
{
    SetCachedState(D3DRS_ZFUNC, value, g_renderState.depthFunction);
}

void ZRenderD3DResource::SetDepthWrite(bool enabled)
{
    SetDepthWriteState(enabled);
    g_renderState.depthWriteDisabled = !enabled;
}

void ZRenderD3DResource::SetDepthTest(bool enabled)
{
    if (enabled)
        SetDepthFunction(D3DCMP_LESSEQUAL);
    else
        SetDepthFunction(D3DCMP_ALWAYS);
}

bool ZRenderD3DResource::SetFogEnabled(bool enabled)
{
    bool previous = !g_renderState.fogBlocked;
    if (!enabled)
    {
        SetFogState(0);
        g_renderState.fogBlocked = 1;
    }
    else
    {
        g_renderState.fogBlocked = 0;
        SetFogState(1);
    }
    return previous;
}

// The earlier renderer retains the DX8 sample's ordered selection.
// The retail initialization path uses CheckDepthFormat independently.
static __forceinline bool TryDepthStencil(UINT adapter, D3DDEVTYPE type,
    D3DFORMAT target, D3DFORMAT depth, D3DFORMAT* result)
{
    if (FAILED(g_direct3D->CheckDeviceFormat(adapter, type, target,
            D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, depth)))
        return false;
    if (FAILED(g_direct3D->CheckDepthStencilMatch(adapter, type, target, target, depth)))
        return false;
    *result = depth;
    return true;
}

BOOL ZRenderD3DResource::FindDepthStencilFormat(UINT adapter, D3DDEVTYPE type,
    D3DFORMAT target, D3DFORMAT* result)
{
    if (m_dwMinDepthBits <= 16 && m_dwMinStencilBits == 0
        && TryDepthStencil(adapter, type, target, D3DFMT_D16, result))
        return TRUE;
    if (m_dwMinDepthBits <= 15 && m_dwMinStencilBits <= 1
        && TryDepthStencil(adapter, type, target, D3DFMT_D15S1, result))
        return TRUE;
    if (m_dwMinDepthBits <= 24 && m_dwMinStencilBits == 0
        && TryDepthStencil(adapter, type, target, D3DFMT_D24X8, result))
        return TRUE;
    if (m_dwMinDepthBits <= 24 && m_dwMinStencilBits <= 8
        && TryDepthStencil(adapter, type, target, D3DFMT_D24S8, result))
        return TRUE;
    if (m_dwMinDepthBits <= 24 && m_dwMinStencilBits <= 4
        && TryDepthStencil(adapter, type, target, D3DFMT_D24X4S4, result))
        return TRUE;
    if (m_dwMinDepthBits <= 32 && m_dwMinStencilBits == 0
        && TryDepthStencil(adapter, type, target, D3DFMT_D32, result))
        return TRUE;
    return FALSE;
}

void ZRenderD3DResource::SetupDeviceWindow(HWND window)
{
    m_window = window;
    if (g_pSysInterface->m_windowTitle.Length() > 0)
    {
        ConfigureWindow(g_pSysInterface->m_windowTitle);
    }
    else
    {
        ConfigureWindow("Direct3D");
    }
    InitializeDevice();

    DEVMODE mode;
    mode.dmSize = sizeof(mode);
    mode.dmDriverExtra = 0;
    EnumDisplaySettingsA(0, ENUM_CURRENT_SETTINGS, &mode);
    m_refreshRate = mode.dmDisplayFrequency;
}

void ZRenderD3DResource::PresentFrame()
{
    m_deviceReset = 0;
    if (m_device->Present(0, 0, 0, 0) == D3DERR_DEVICELOST)
    {
        g_renderSceneDisabled = true;
        if (m_device->TestCooperativeLevel() == D3DERR_DEVICENOTRESET)
        {
            ReleaseDrawingState();
            m_device->Reset(&m_presentParameters);
            CreateDrawingState();
            m_deviceReset = 1;
            g_renderSceneDisabled = false;
        }
    }
    m_dynamicVertices->m_dirty = true;
    m_dynamicIndices->m_dirty = true;
}

void ZRenderD3DResource::SetGamma(float gamma)
{
    ZRenderD3DWindowState::SetGamma(gamma);
    D3DGAMMARAMP ramp;
    for (int i = 0; i < 256; ++i)
    {
        float level = i
            ? SignedPower(i * (1.0f / 256.0f), gamma) * 65535.0f
            : 0.0f;
        if (level < 0.0f)
            level = 0.0f;
        else if (level > 65535.0f)
            level = 65535.0f;
        ramp.red[i] = ramp.green[i] = ramp.blue[i] = static_cast<WORD>(level);
    }
    m_device->SetGammaRamp(D3DSGR_NO_CALIBRATION, &ramp);
}

#include "engine/zstdlib/zmath_power.inl"

void __fastcall WriteTga(const char* filename, unsigned char* pixels, int width, int height, int mode);
void __fastcall WriteJpeg(const char* filename, unsigned char* pixels, int width, int height);

void ZRenderD3DResource::Dump(const char* filename)
{
    D3DDISPLAYMODE mode;
    g_direct3D->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &mode);

    IDirect3DSurface8* surface = 0;
    if (m_device->CreateImageSurface(mode.Width, mode.Height, D3DFMT_A8R8G8B8, &surface) >= 0)
    {
        m_device->GetFrontBuffer(surface);

        D3DLOCKED_RECT locked;
        surface->LockRect(&locked, 0, D3DLOCK_READONLY);
        int left = g_pSysInterface->m_windowLeft;
        int top = g_pSysInterface->m_windowTop;
        GetSizeX();
        GetSizeY();
        int width = GetSizeX();
        int height = GetSizeY();
        unsigned char* pixels = new unsigned char[height * width * 4];
        unsigned char* destination = pixels;
        unsigned char* source = static_cast<unsigned char*>(locked.pBits) + locked.Pitch * top;
        for (unsigned int row = height; row > 0; --row)
        {
            memcpy(destination, source + left * 4, width * 4);
            source += locked.Pitch;
            destination += width * 4;
        }
        surface->UnlockRect();
        surface->Release();

        int length = strlen(filename);
        if (length > 4 && memicmp(filename + length - 4, ".tga", 4) == 0)
            WriteTga(filename, pixels, width, height, 3);
        else
            WriteJpeg(filename, pixels, width, height);
        delete[] pixels;
    }
}

template<class X>
static inline void SetCursorCorner(ZRenderD3DMeshVertex& vertex, X x, float y, float u, float v)
{
    vertex.uv[0] = u;
    vertex.uv[1] = v;
    vertex.position[0] = x;
    vertex.position[1] = y;
    vertex.position[2] = 0.0f;
}

static inline void SetCursorVertices(ZRenderD3DMeshVertex* vertices, float dx, float dy,
    float cursorX, float cursorY)
{
    float x = 2.0f * cursorX - dx * 0.5f;
    float halfY = dy * 0.5f;
    float y = -(2.0f * cursorY + halfY);
    float u = dx * 0.5f;
    float v = -halfY;
    SetCursorCorner(vertices[0], x, y, u, v);
    SetCursorCorner(vertices[1], x + dx, y, u + 1.0f, v);
    // Passing the lower pair by X reference keeps VC6 from loading the
    // index array address until the last vertex coordinates have been stored.
    SetCursorCorner<const float&>(vertices[2], x, y + dy, u, v + 1.0f);
    SetCursorCorner<const float&>(vertices[3], x + dx, y + dy, u + 1.0f, v + 1.0f);
}

static inline void SetOverlayIdentity(D3DMATRIX& identity)
{
    identity._11 = identity._22 = identity._33 = identity._44 = 1.0f;
    identity._12 = identity._13 = identity._14 = identity._41 = 0.0f;
    identity._21 = identity._23 = identity._24 = identity._42 = 0.0f;
    identity._31 = identity._32 = identity._34 = identity._43 = 0.0f;
}

void ZRenderD3DResource::DrawCursor(int)
{
    D3DMATRIX identity;
    SetOverlayIdentity(identity);
    m_device->SetTransform(D3DTS_PROJECTION, &identity);

    SetStageColor(0, D3DTOP_SELECTARG1, D3DTA_TEXTURE, D3DTA_CURRENT);
    if (g_textureStageCount > 1)
        SetStageColor(1, D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_CURRENT);
    SetStageAlpha(0, D3DTOP_SELECTARG1, D3DTA_TEXTURE, D3DTA_CURRENT);
    if (g_textureStageCount > 1)
        SetStageAlpha(1, D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_CURRENT);
    SetBlendFactors(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
    SetCachedState(D3DRS_ALPHABLENDENABLE, TRUE, g_renderState.alphaBlendEnabled);
    SetCachedState(D3DRS_ZWRITEENABLE, FALSE, g_renderState.depthWriteEnabled);
    g_pRenderDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    BindStageTexture(0, static_cast<IDirect3DBaseTexture8*>(g_defaultTextures.cursor.GetUserData()));

    unsigned short indices[4] = { 0, 1, 2, 3 };
    ZRenderD3DMeshVertex vertices[4];
    float width = GetSizeX();
    float height = GetSizeY();
    float dx = 32.0f / width;
    float dy = 32.0f / height;
    SetCursorVertices(vertices, dx, dy, m_cursorX, m_cursorY);
    DrawIndexedMesh(MeshPrimitive::TriangleStrip, vertices, 4, indices, 4);
    g_pRenderDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
}

static __forceinline void SetTextStage(bool panel)
{
    SetStageColor(0, panel ? D3DTOP_SELECTARG2 : D3DTOP_MODULATE, D3DTA_TEXTURE, D3DTA_DIFFUSE);
    SetStageAlpha(0, panel ? D3DTOP_SELECTARG2 : D3DTOP_SELECTARG1,
        D3DTA_TEXTURE, panel ? D3DTA_DIFFUSE : D3DTA_CURRENT);
}

static __forceinline void DisableSecondStage()
{
    if (g_textureStageCount > 1)
    {
        SetStageColor(1, D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_CURRENT);
        SetStageAlpha(1, D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_CURRENT);
    }
}

static __forceinline void SetOverlayDepthAndBlend(bool blend)
{
    if (blend)
        SetBlendFactors(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
    SetCachedState(D3DRS_ALPHABLENDENABLE, blend, g_renderState.alphaBlendEnabled);
    SetCachedState(D3DRS_ZWRITEENABLE, FALSE, g_renderState.depthWriteEnabled);
    SetCachedState(D3DRS_ZFUNC, D3DCMP_ALWAYS, g_renderState.depthFunction);
}

static __forceinline void SetOverlayStages(bool panel)
{
    SetTextStage(panel);
    DisableSecondStage();
    SetOverlayDepthAndBlend(true);
    SetFogState(FALSE);
    SetLightingState(FALSE);
}

static inline void SetOverlayState(IDirect3DDevice8* const& device, bool panel)
{
    D3DMATRIX identity;
    SetOverlayIdentity(identity);
    device->SetTransform(D3DTS_PROJECTION, &identity);
    device->SetTransform(D3DTS_WORLD, &identity);
    device->SetTransform(D3DTS_TEXTURE0, &identity);
    device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);

    SetOverlayStages(panel);
}

void ZRenderD3DResource::DrawTextLayer(char* text, int columns, int rows)
{
    ResetState();
    if (!text)
        return;

    float width, height;
    SetTextViewport(width, height);

    SetOverlayState(m_device, false);
    BindStageTexture(0, static_cast<IDirect3DBaseTexture8*>(g_defaultTextures.font.GetUserData()));

    DrawTextRows(text, columns, rows, width, height, true);
    m_device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
}

void ZRenderD3DResource::ConsoleDraw()
{
    static float cursorBlinkTime = 0.0f;
    static bool cursorBlinkVisible = false;
    ResetState();
    CConsole* console = g_pSysInterface->GetConsole();
    if (console->GetPosition() == 0.0f)
        return;

    cursorBlinkTime += g_pSysInterface->m_frameDelta;
    if (cursorBlinkTime > 0.5f)
    {
        cursorBlinkTime = 0.0f;
        cursorBlinkVisible = !cursorBlinkVisible;
    }

    float width = static_cast<float>(GetSizeX());
    float height = static_cast<float>(GetSizeY());
    SetViewport(0, 0, width, height);

    SetOverlayState(m_device, true);
    BindStageTexture(0, 0);

    unsigned short indices[4] = { 0, 1, 2, 3 };
    {
        ZRenderD3DMeshVertex panel[4];
        float position = console->GetPosition();
        int alpha = static_cast<int>(position * 204.0f);
        if (alpha > 255)
            alpha = 255;
        SetOverlayPosition(panel[0], 1.0f, 1.0f);
        SetOverlayPosition(panel[1], -1.0f, 1.0f);
        SetOverlayPosition(panel[2], 1.0f, 1.0f - position);
        SetOverlayPosition(panel[3], -1.0f, 1.0f - position);
        panel[3].color = panel[2].color = panel[1].color = panel[0].color =
            (static_cast<unsigned int>(alpha) << 24) + 0x202024;
        DrawIndexedMesh(MeshPrimitive::TriangleStrip, panel, 4, indices, 4);
    }

    SetTextStage(false);
    SetCachedState(D3DRS_ALPHABLENDENABLE, TRUE, g_renderState.alphaBlendEnabled);
    BindStageTexture(0, static_cast<IDirect3DBaseTexture8*>(g_defaultTextures.font.GetUserData()));

    ZRenderD3DMeshVertex vertices[4];
    vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = 0xffffffff;
    float dx = GetLetterSizeX() * (2.0f / width);
    float dy = GetLetterSizeY() * (2.0f / height);
    int columns = GetTextSizeX();
    int rows = GetTextSizeY();
    float y = 1.0f - console->GetPosition();
    for (int row = 0; row < rows; ++row, y += dy)
    {
        char* line = console->GetLine(-row);
        if (!line || y > 1.0f)
            continue;
        float x = -1.0f;
        for (int col = 0; col < columns; ++col, ++line, x += dx)
        {
            char ch = *line;
            if (!ch || ch == '\n')
                break;
            if (ch != ' ')
            {
                SetGlyph(vertices, ch, x, y, dx, dy);
                DrawIndexedMesh(MeshPrimitive::TriangleStrip, vertices, 4, indices, 4);
            }
        }
        if (row == 0 && cursorBlinkVisible)
        {
            SetGlyph(vertices, '_', x, y, dx, dy);
            DrawIndexedMesh(MeshPrimitive::TriangleStrip, vertices, 4, indices, 4);
        }
    }
    m_device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
}

// The prototype reports this flag from renderwinteld3ddraw.cpp.
// Retail retains the initial value after removing the diagnostic.
bool g_blendDstSrcAlpha = true;

static int progressColorShift[] = {16, 8, 0, 24};

void ZRenderD3DResource::ProgressBar(float percent, unsigned int firstColor, unsigned int secondColor)
{
    static float lastProgress = 0.0f;
    float progress = percent < 0.0f ? 0.0f : percent > 1.0f ? 1.0f : percent;
    if (fast_fabs(lastProgress - progress) < 0.05f)
        return;

    lastProgress = progress;
    if (BeginScene())
    {
        ResetState();
        float width = (float)GetSizeX();
        float height = (float)GetSizeY();
        SetViewport(0, 0, width, height);
        SetModelView(0, 0, 0, 0);
        SetProjection(-0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 10.0f, false);
        SetOverlayStages(true);

        unsigned short indices[] = {0, 1, 2, 3};
        ZRenderD3DMeshVertex vertices[4];
        float color[4], first[4], second[4];
        for (int i = 0; i < 4; ++i)
        {
            first[i] = ((firstColor >> progressColorShift[i]) & 255) * (1.0f / 255.0f);
            second[i] = ((secondColor >> progressColorShift[i]) & 255) * (1.0f / 255.0f);
            color[i] = first[i] + (second[i] - first[i]) * progress;
        }
        unsigned int endColor = ((unsigned int)(int)(color[3] * 255.0f) << 24) |
            (((int)(color[0] * 255.0f) & 255) << 16) |
            (((int)(color[1] * 255.0f) & 255) << 8) | ((int)(color[2] * 255.0f) & 255);

        float left = g_pSysInterface->m_progressBar[0] * 2 - 1;
        float right = (g_pSysInterface->m_progressBar[0] +
            progress * g_pSysInterface->m_progressBar[2]) * 2 - 1;
        float top = g_pSysInterface->m_progressBar[1] * 2 - 1;
        float bottom = (g_pSysInterface->m_progressBar[1] +
            g_pSysInterface->m_progressBar[3]) * 2 - 1;
        vertices[0].position[0] = left;
        vertices[0].position[1] = bottom;
        vertices[1].position[0] = left;
        vertices[1].position[1] = top;
        vertices[2].position[0] = right;
        vertices[2].position[1] = bottom;
        vertices[3].position[0] = right;
        vertices[3].position[1] = top;
        vertices[0].position[2] = vertices[1].position[2] =
            vertices[2].position[2] = vertices[3].position[2] = 1.0f;
        vertices[0].color = firstColor;
        vertices[1].color = firstColor;
        vertices[2].color = endColor;
        vertices[3].color = endColor;
        DrawIndexedMesh(MeshPrimitive::TriangleStrip, vertices, 4, indices, 4);
        EndScene();
    }
    PresentFrame();
}

inline void ZRenderD3DResource::SetDiagnosticViewport(bool textured)
{
    float width = (float)GetSizeX();
    float height = (float)GetSizeY();
    SetViewport(0, 0, width, height);
    SetProjection(-1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 10.0f, false);
    SetModelView(0, 0, 0, 0);

    SetStageColor(0, textured ? D3DTOP_SELECTARG1 : D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_DIFFUSE);
    SetStageAlpha(0, D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_DIFFUSE);
    DisableSecondStage();
    SetOverlayDepthAndBlend(!textured);
}

void ZRenderD3DResource::DrawShadowTextures()
{
    if (!g_pSysInterface->m_renderer->m_showFrameRate)
        return;

    SetDiagnosticViewport(true);
    unsigned short indices[] = {0, 1, 3, 2};
    ZRenderD3DMeshVertex vertices[4];
    float x = -1.0f;
    for (int i = 0; i < 4; ++i)
    {
        BindStageTexture(0, m_shadowTextures[i]->GetTexture());
        SetOverlayPosition(vertices[0], x, 1.0f);
        SetOverlayPosition(vertices[1], x, 0.5f);
        SetOverlayPosition(vertices[2], x + 0.5f, 0.5f);
        SetOverlayPosition(vertices[3], x + 0.5f, 1.0f);
        vertices[0].uv[0] = 0.0f;
        vertices[0].uv[1] = 0.0f;
        vertices[1].uv[0] = 0.0f;
        vertices[1].uv[1] = 1.0f;
        vertices[2].uv[0] = 1.0f;
        vertices[2].uv[1] = 1.0f;
        vertices[3].uv[0] = 1.0f;
        vertices[3].uv[1] = 0.0f;
        vertices[0].color = 0xffffffff;
        vertices[1].color = 0xffffffff;
        vertices[2].color = 0xffffffff;
        vertices[3].color = 0xffffffff;
        DrawIndexedMesh(MeshPrimitive::TriangleStrip, vertices, 4, indices, 4);
        x += 0.5f;
    }
}

static inline void RecordFrameRate(unsigned char (&samples)[128],
    unsigned int& head, float delta)
{
    if (delta <= 0.0f)
        delta = 1.0f;
    samples[head] = (unsigned char)(1.0f / delta + 0.5f);
    if (++head == 128)
        head = 0;
}

void ZRenderD3DResource::DrawFrameRate()
{
    if (!g_pSysInterface->m_renderer->m_showFrameRate)
        return;

    RecordFrameRate(m_frameRates, m_nextFrameRate, g_pSysInterface->m_displayDelta);

    SetDiagnosticViewport(false);
    unsigned short indices[128];
    ZRenderD3DMeshVertex vertices[128];
    for (unsigned int i = 0; i < 128; ++i)
        indices[i] = (unsigned short)i;

    vertices[0].position[0] = 0.75f;
    vertices[1].position[0] = 1.0f;
    vertices[0].position[2] = 1.0f;
    vertices[1].position[2] = 1.0f;
    vertices[0].color = 0xff3f3f4f;
    vertices[1].color = 0xff3f3f4f;
    // The four grid lines are 25 fps apart. The brighter line marks 60 fps.
    for (i = 0; i < 4; ++i)
    {
        vertices[1].position[1] = vertices[0].position[1] = (i / 4.0f) * 0.25f - 1.0f;
        DrawIndexedMesh(MeshPrimitive::LineStrip, vertices, 2, indices, 2);
    }
    vertices[0].color = 0xff7f7f9f;
    vertices[1].color = 0xff7f7f9f;
    vertices[1].position[1] = vertices[0].position[1] = -0.85f;
    DrawIndexedMesh(MeshPrimitive::LineStrip, vertices, 2, indices, 2);

    float x = 0.75f;
    unsigned int sample = m_nextFrameRate;
    for (i = 0; i < 128; ++i)
    {
        float y = m_frameRates[sample] * (0.25f / 100.0f) - 1.0f;
        if (++sample == 128)
            sample = 0;
        vertices[i].position[0] = x;
        vertices[i].position[1] = y;
        vertices[i].position[2] = 1.0f;
        vertices[i].color = 0xff7f3f3f;
        x += 0.25f / 128;
    }
    DrawIndexedMesh(MeshPrimitive::LineStrip, vertices, 128, indices, 128);
}

void ZRenderD3DResource::DrawIndexedMesh(int primitive, ZRenderD3DMeshVertex* vertices,
    unsigned int vertexCount, unsigned short* indices, unsigned int indexCount)
{
    D3DPRIMITIVETYPE type;
    unsigned int count;
    switch (primitive)
    {
    case MeshPrimitive::TriangleStrip:
        type = D3DPT_TRIANGLESTRIP;
        count = indexCount - 2;
        break;
    case MeshPrimitive::TriangleFan:
        type = D3DPT_TRIANGLEFAN;
        count = indexCount - 2;
        break;
    case MeshPrimitive::LineStrip:
        type = D3DPT_LINESTRIP;
        count = indexCount - 1;
        break;
    default:
        return;
    }

    BindStream(0, m_dynamicVertices->m_buffer, sizeof(ZRenderD3DMeshVertex));
    BindIndices(m_dynamicIndices->m_buffer, 0);
    SetCachedVertexShader(ZRenderD3DMeshVertex::FVF);

    unsigned int base;
    ZRenderD3DMeshVertex* output = static_cast<ZRenderD3DMeshVertex*>(
        LockDynamicBuffer(m_dynamicVertices, vertexCount, base, sizeof(ZRenderD3DMeshVertex)));
    // VC6 emits a block copy for assignment of the entire vertex.
    for (unsigned int i = 0; i < vertexCount; ++i)
    {
        vcpy(output[i].position, vertices[i].position);
        output[i].normal[0] = vertices[i].normal[0];
        output[i].normal[1] = vertices[i].normal[1];
        output[i].normal[2] = vertices[i].normal[2];
        output[i].color = vertices[i].color;
        output[i].uv[0] = vertices[i].uv[0];
        output[i].uv[1] = vertices[i].uv[1];
    }
    m_dynamicVertices->Unlock();

    unsigned int start;
    unsigned short* dest = LockDynamicBuffer(m_dynamicIndices, indexCount, start, sizeof(unsigned short));
    for (unsigned int j = 0; j < indexCount; ++j)
        dest[j] = static_cast<unsigned short>(indices[j] + base);
    m_dynamicIndices->Unlock();

    m_device->DrawIndexedPrimitive(type, base, vertexCount, start, count);
}

void __fastcall SetMeshAlphaBlend(int enabled);
void __fastcall SetMeshAlphaTest(int enabled);
void __fastcall SetMeshDepthWrite(int enabled);
void __fastcall SetMeshDepthFunction(int function);
void __fastcall SetMeshFog(int enabled);
void __stdcall UseBlackFogColor();
void __stdcall UseWhiteFogColor();
void __stdcall UseSceneFogColor();

void __fastcall SetMeshCulling(int enabled);
void __fastcall SetAlphaFunction(int function, unsigned int reference);
void __fastcall SetTextureAddress(unsigned int stage, bool clampU, bool clampV);

static inline void SetCullState(int enabled)
{
    if (g_renderState.cullEnabled != enabled)
    {
        g_renderState.cullEnabled = enabled;
        if (enabled)
            g_pRenderDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
        else
            g_pRenderDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    }
}

void ZRenderD3DResource::ApplyMeshRenderState(unsigned int flags, unsigned int, unsigned int alphaRef)
{
    if (!m_enabledFeatures)
    {
        if (flags & DrawMode::TwoSided)
            SetCullState(0);
        else
            SetCullState(1);
        return;
    }
    if (flags & DrawMode::BlendMask)
    {
        SetCachedState(D3DRS_ALPHABLENDENABLE, 1, g_renderState.alphaBlendEnabled);
        if (flags & DrawMode::Shadow)
        {
            SetBlendFactors(D3DBLEND_ZERO, D3DBLEND_SRCCOLOR);
            SetStageColor(0, D3DTOP_ADD, D3DTA_TEXTURE, D3DTA_DIFFUSE);
            SetStageAlpha(0, D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_DIFFUSE);
            m_cachedDrawState = -1;
        }
        else if (flags & DrawMode::HardOpacity)
            SetBlendFactors(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
        else if (flags & DrawMode::Additive)
            SetBlendFactors(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
        else
            SetBlendFactors(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
        if (alphaRef)
        {
            SetMeshAlphaTest(1);
            SetAlphaFunction(D3DCMP_GREATER, alphaRef);
        }
        else
            SetMeshAlphaTest(0);
        if (flags & DrawMode::Additive)
            UseBlackFogColor();
        else if (flags & DrawMode::Shadow)
            UseWhiteFogColor();
        else
            UseSceneFogColor();
    }
    else
    {
        SetMeshAlphaBlend(0);
        SetMeshAlphaTest(0);
        UseSceneFogColor();
    }
    if (flags & DrawMode::NoDepthWrite)
        SetMeshDepthWrite(0);
    else
        SetMeshDepthWrite(1);
    if (flags & DrawMode::DepthAlways)
        SetMeshDepthFunction(D3DCMP_ALWAYS);
    else
        SetMeshDepthFunction(D3DCMP_LESSEQUAL);
    if (flags & DrawMode::TwoSided)
        SetMeshCulling(0);
    else
        SetMeshCulling(1);
    if (flags & DrawMode::NoFog)
        SetMeshFog(0);
    else
        SetMeshFog(1);
    SetTextureAddress(0, (flags & DrawMode::ClampU) != 0,
        (flags & DrawMode::ClampV) != 0);
}

void __fastcall SetTextureAddress(unsigned int stage, bool clampU, bool clampV)
{
    g_pRenderDevice->SetTextureStageState(stage, D3DTSS_ADDRESSU, clampU ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP);
    g_pRenderDevice->SetTextureStageState(stage, D3DTSS_ADDRESSV, clampV ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP);
}

void __fastcall SetMeshAlphaBlend(int value)
{
    SetCachedState(D3DRS_ALPHABLENDENABLE, value, g_renderState.alphaBlendEnabled);
}

void __fastcall SetMeshAlphaTest(int value)
{
    SetCachedState(D3DRS_ALPHATESTENABLE, value, g_renderState.alphaTestEnabled);
}

void __fastcall SetAlphaFunction(int function, unsigned int reference)
{
    SetCachedState(D3DRS_ALPHAFUNC, function, g_renderState.alphaFunction);
    g_pRenderDevice->SetRenderState(D3DRS_ALPHAREF, reference);
}

void __fastcall SetMeshDepthWrite(int value)
{
    SetDepthWriteState(value);
}

void __fastcall SetMeshDepthFunction(int value)
{
    SetDepthFunction(value);
}

void __fastcall SetMeshFog(int value)
{
    SetFogState(value);
}

void __stdcall UseBlackFogColor()
{
    SetCachedState(D3DRS_FOGCOLOR, g_renderState.blackFogColor, g_renderState.fogColor);
}

void __stdcall UseWhiteFogColor()
{
    SetCachedState(D3DRS_FOGCOLOR, g_renderState.whiteFogColor, g_renderState.fogColor);
}

void __stdcall UseSceneFogColor()
{
    SetCachedState(D3DRS_FOGCOLOR, g_renderState.sceneFogColor, g_renderState.fogColor);
}

void __fastcall SetMeshCulling(int enabled)
{
    SetCullState(enabled);
}

void __fastcall SetTextureColorOperation(unsigned int stage, DWORD operation, DWORD first, DWORD second);

static inline TIMETYPE operator+(float offset, const TIMETYPE& value)
{
    return TIMETYPE(offset) + value;
}

static inline float TextureOffset(const float& base, const float& speed)
{
    if (speed == 0.0f)
        return base;
    TIMETYPE sum = base + speed * g_pSysInterface->m_frameTime;
    return WrapTextureCoordinate(sum);
}

void ZRenderD3DResource::BindBucketTexture(unsigned int texture, unsigned int frame, bool doubleModulate)
{
    ZRenderD3DTextureManager* manager = m_textureManager;
    if (!(m_enabledFeatures & RenderFeature::Textures))
        return;
    ZTextureWintel* record = texture && texture != TextureId::Count
        ? manager->GetRecord(texture, frame) : &g_defaultTextures.white;
    DWORD op = (m_enabledFeatures & RenderFeature::Lighting)
        ? (doubleModulate ? D3DTOP_MODULATE2X : D3DTOP_MODULATE) : D3DTOP_SELECTARG1;
    IDirect3DBaseTexture8* resource = static_cast<IDirect3DBaseTexture8*>(record->GetUserData());
    BindStageTexture(0, resource);
    SetStageColor(0, op, D3DTA_TEXTURE, D3DTA_DIFFUSE);
    SetStageAlpha(0, op, D3DTA_TEXTURE, D3DTA_DIFFUSE);

    D3DXMATRIX matrix;
    D3DXMatrixIdentity(&matrix);
    matrix._31 = TextureOffset(record->RawOffset(0), record->MoveSpeed(0));
    matrix._32 = TextureOffset(record->RawOffset(1), record->MoveSpeed(1));
    m_device->SetTransform(D3DTS_TEXTURE0, &matrix);
    ++m_textureBinds;
}

// These three helpers follow BindBucketTexture in the DLL. Their
// definitions are visible for the environment path's argument loads.
#include "engine/timetype_float.inl"
#include "engine/timetype.inl"
#include "engine/timetype_product.inl"

void ZRenderD3DResource::SetShadowTexture(bool enabled, ZRenderD3DTextureObject* shadow)
{
    if (!(m_enabledFeatures & RenderFeature::Textures))
        return;

    if (enabled)
    {
        m_device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT3 | D3DTTFF_PROJECTED);
        m_device->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION);
        BindStageTexture(0, shadow->GetTexture());
        if (m_caps.TextureAddressCaps & D3DPTADDRESSCAPS_BORDER)
        {
            g_pRenderDevice->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_BORDER);
            g_pRenderDevice->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_BORDER);
            g_pRenderDevice->SetTextureStageState(0, D3DTSS_BORDERCOLOR, 0);
        }
        SetStageColor(0, D3DTOP_SELECTARG1, D3DTA_TEXTURE, D3DTA_DIFFUSE);
        SetStageAlpha(0, D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_DIFFUSE);
        SetStageColor(1, D3DTOP_DISABLE, D3DTA_CURRENT, D3DTA_CURRENT);
        SetStageAlpha(1, D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_CURRENT);

        D3DXMATRIX* bias = &shadow->m_bias;
        D3DXMATRIX* sideView = &shadow->m_sideView;
        D3DXMATRIX matrix, camera;
        float axes[9], position[3];
        mreset(axes);
        position[0] = position[1] = position[2] = 0.0f;
        m_sceneCamera->GetLocalMatPos(axes, position);

        camera._41 = -(axes[6] * position[0] + axes[7] * position[1] + axes[8] * position[2]);
        camera._42 = -(axes[3] * position[0] + axes[4] * position[1] + axes[5] * position[2]);
        camera._43 = -(axes[0] * position[0] + axes[1] * position[1] + axes[2] * position[2]);
        camera._11 = axes[6];
        camera._21 = axes[7];
        camera._31 = axes[8];
        camera._12 = axes[3];
        camera._22 = axes[4];
        camera._32 = axes[5];
        camera._13 = axes[0];
        camera._23 = axes[1];
        camera._33 = axes[2];
        camera._14 = camera._24 = camera._34 = 0.0f;
        camera._44 = 1.0f;

        D3DXMatrixIdentity(&matrix);
        D3DXMatrixMultiply(&matrix, bias, &matrix);
        D3DXMatrixMultiply(&matrix, &shadow->m_projection, &matrix);
        D3DXMatrixMultiply(&matrix, &shadow->m_view, &matrix);
        D3DXMatrixMultiply(&matrix, &camera, &matrix);
        m_device->SetTransform(D3DTS_TEXTURE0, &matrix);

        m_device->SetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT3 | D3DTTFF_PROJECTED);
        m_device->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION | 1);
        BindStageTexture(1, static_cast<IDirect3DBaseTexture8*>(g_defaultTextures.shadow.GetUserData()));
        SetStageColor(1, D3DTOP_MODULATE, D3DTA_TEXTURE, D3DTA_CURRENT);
        g_pRenderDevice->SetTextureStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
        g_pRenderDevice->SetTextureStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);

        D3DXMatrixIdentity(&matrix);
        D3DXMatrixMultiply(&matrix, bias, &matrix);
        D3DXMatrixMultiply(&matrix, sideView, &matrix);
        D3DXMatrixMultiply(&matrix, &camera, &matrix);
        m_device->SetTransform(D3DTS_TEXTURE1, &matrix);
        SetStageColor(0, D3DTOP_MODULATE, D3DTA_TEXTURE, D3DTA_DIFFUSE);
        m_device->SetRenderState(D3DRS_COLORVERTEX, FALSE);
        m_device->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_MATERIAL);

        D3DMATERIAL8 material;
        memset(&material, 0, sizeof(material));
        material.Diffuse.a = material.Diffuse.b = material.Diffuse.g = material.Diffuse.r = 1.0f;
        m_device->SetMaterial(&material);
        SetLightingState(TRUE);

        D3DLIGHT8 light;
        memset(&light, 0, sizeof(light));
        light.Type = D3DLIGHT_POINT;
        light.Diffuse.a = light.Diffuse.b = light.Diffuse.g = light.Diffuse.r = 1.0f;
        light.Range = shadow->m_range;
        light.Attenuation0 = 1.0f;
        light.Position.x = shadow->m_position.x;
        light.Position.y = shadow->m_position.y;
        light.Position.z = shadow->m_position.z;
        m_sceneCamera->GetLocalPoint(&light.Position.x);
        m_device->SetLight(0, &light);
        m_device->LightEnable(0, TRUE);
        m_device->LightEnable(1, FALSE);
        m_device->LightEnable(2, FALSE);
        m_device->LightEnable(3, FALSE);
    }
    else
    {
        m_device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
        m_device->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
        D3DXMATRIX matrix;
        // Keep the shared matrix call outside this texture path.
#pragma inline_depth(0)
        D3DXMatrixIdentity(&matrix);
#pragma inline_depth()
        m_device->SetTransform(D3DTS_TEXTURE0, &matrix);
        m_device->SetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        m_device->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
        m_device->SetTransform(D3DTS_TEXTURE1, &matrix);
        SetTextureColorOperation(1, D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_CURRENT);
        SetLightingState(FALSE);
        m_device->SetRenderState(D3DRS_COLORVERTEX, TRUE);
        m_device->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
    }
}

void __fastcall SetTextureColorOperation(unsigned int stage, DWORD operation, DWORD first, DWORD second)
{
    SetStageColor(stage, operation, first, second);
}

// Only U converts its speed inline. The product overwrites the original
// rate before the base offset is added, leaving the constructor its own slot.
static inline TIMETYPE& TextureDelta(TIMETYPE& rate, ZSysInterface*& sys)
{
    rate.secs = (rate * sys->m_frameTime).secs;
    return rate;
}

static inline float TextureOffsetU(const float& base, const float& speed, ZSysInterface*& sys)
{
    if (speed == 0.0f)
        return base;

    TIMETYPE rate = TIMETYPE::FromSeconds(speed);
    TIMETYPE sum = base + TextureDelta(rate, sys);
    return WrapTextureCoordinate(sum);
}

static inline TIMETYPE TextureScale(float scale, ZSysInterface*& sys)
{
    return TIMETYPE(TIMETYPE(scale) * sys->m_frameTime);
}

static inline float TextureOffsetV(const float& base, const float& speed, ZSysInterface*& sys)
{
    if (speed == 0.0f)
        return base;
    // A promoted temporary keeps the V argument on the x87 stack until the call.
    const double& scroll = speed;
    TIMETYPE sum = base + TextureScale(static_cast<float>(scroll), sys);
    return WrapTextureCoordinate(sum);
}

// Map camera-space normals into the texture with the vertical axis reversed.
void ZRenderD3DResource::SetEnvironmentTexture(bool enabled, unsigned int texture,
    float opacity, unsigned int frame)
{
    ZTextureManagerWintel* manager = g_pSysInterface->m_renderer->GetTextureManager();
    unsigned int index = texture;
    if (index >= TextureId::Count)
        index -= TextureId::Count;
    if (!(m_enabledFeatures & RenderFeature::Textures))
        return;

    if (enabled && index)
    {
        BindBucketTexture(texture, frame, true);
        g_pRenderDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
        g_pRenderDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACENORMAL);
        g_pRenderDevice->SetRenderState(D3DRS_TEXTUREFACTOR,
            ((unsigned int)(int)(opacity * 255.0f) << 24) | 0xffffff);
        SetStageAlpha(0, D3DTOP_MODULATE2X, D3DTA_DIFFUSE, D3DTA_TFACTOR);

        ZTextureWintel* record = manager->GetRecord(texture, 0);
        float u = 0.0f, v = 0.0f;
        if (record)
        {
            ZSysInterface*& system = g_pSysInterface;
            u = TextureOffsetU(record->RawOffset(0), record->MoveSpeed(0), system);
            v = TextureOffsetV(record->RawOffset(1), record->MoveSpeed(1), system);
        }
        D3DXMATRIX matrix;
        D3DXMatrixIdentity(&matrix);
        matrix._11 = 0.5f;
        matrix._22 = -0.5f;
        matrix._33 = 0.5f;
        matrix._41 = 0.5f + u;
        matrix._42 = 0.5f - v;
        m_device->SetTransform(D3DTS_TEXTURE0, &matrix);
    }
    else
    {
        m_device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
        m_device->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
    }
}

void ZRenderD3DResource::SetBumpEnvironmentTexture(bool enabled, unsigned int texture,
    unsigned int bumpTexture, float opacity, float matrixScale, float scale, float offset,
    unsigned int frame, unsigned int bumpFrame)
{
    ZTextureManagerWintel* manager = g_pSysInterface->m_renderer->GetTextureManager();
    if (!(m_enabledFeatures & RenderFeature::Textures))
        return;
    if (enabled)
    {
        ZTextureWintel* environment = manager->GetRecord(texture, frame);
        ZTextureWintel* bump = manager->GetRecord(bumpTexture, bumpFrame);
        g_pRenderDevice->SetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
        g_pRenderDevice->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACENORMAL | 1);
        m_device->SetTextureStageState(1, D3DTSS_MINFILTER, g_minFilter);
        m_device->SetTextureStageState(1, D3DTSS_MAGFILTER, g_magFilter);
        m_device->SetTextureStageState(1, D3DTSS_MAXANISOTROPY, g_maxAnisotropy);

        int alpha;
        if (g_pSysInterface->m_renderer->m_disableEMBM)
        {
            alpha = (int)(opacity * scale * 255.0f);
            SetStageColor(0, D3DTOP_SELECTARG2, D3DTA_TEXTURE, D3DTA_DIFFUSE);
            SetStageColor(1, D3DTOP_MODULATE2X, D3DTA_TEXTURE, D3DTA_CURRENT);
            SetStageAlpha(0, D3DTOP_MODULATE2X, D3DTA_TEXTURE, D3DTA_DIFFUSE);
            SetStageAlpha(1, D3DTOP_MODULATE, D3DTA_TFACTOR, D3DTA_CURRENT);
        }
        else
        {
            alpha = (int)(opacity * 255.0f);
            if (m_bumpEnvLuminance)
                SetStageColor(0, D3DTOP_BUMPENVMAPLUMINANCE, D3DTA_TEXTURE, D3DTA_DIFFUSE);
            else
                SetStageColor(0, D3DTOP_BUMPENVMAP, D3DTA_TEXTURE, D3DTA_DIFFUSE);
            SetStageColor(1, (m_enabledFeatures & RenderFeature::Lighting) ? D3DTOP_MODULATE2X : D3DTOP_SELECTARG1,
                D3DTA_TEXTURE, D3DTA_CURRENT);
            SetStageAlpha(1, D3DTOP_MODULATE2X, D3DTA_TFACTOR, D3DTA_CURRENT);

            m_device->SetTextureStageState(0, D3DTSS_BUMPENVMAT00, FloatBits(matrixScale));
            m_device->SetTextureStageState(0, D3DTSS_BUMPENVMAT01, FloatBits(0.0f));
            m_device->SetTextureStageState(0, D3DTSS_BUMPENVMAT10, FloatBits(0.0f));
            m_device->SetTextureStageState(0, D3DTSS_BUMPENVMAT11, FloatBits(matrixScale));
            m_device->SetTextureStageState(0, D3DTSS_BUMPENVLSCALE, FloatBits(scale));
            m_device->SetTextureStageState(0, D3DTSS_BUMPENVLOFFSET, FloatBits(offset));
        }
        g_pRenderDevice->SetRenderState(D3DRS_TEXTUREFACTOR, ((unsigned int)alpha << 24) | 0xffffff);
        BindStageTexture(0, static_cast<IDirect3DBaseTexture8*>(bump->GetUserData()));
        BindStageTexture(1, static_cast<IDirect3DBaseTexture8*>(environment->GetUserData()));
        g_pRenderDevice->SetTextureStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
        g_pRenderDevice->SetTextureStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);

        ZTextureWintel* record = manager->GetRecord(texture, 0);
        float u = 0.0f, v = 0.0f;
        if (record)
        {
            u = record->GetOffsetX();
            // Windows expands X here, but calls the header body for Y.
#pragma inline_depth(0)
            v = record->GetOffsetY();
#pragma inline_depth()
        }
        D3DXMATRIX matrix;
        // VC6 spills the Y coordinate before the out-of-line call.
#pragma inline_depth(0)
        D3DXMatrixIdentity(&matrix);
#pragma inline_depth()
        matrix._11 = 0.5f;
        matrix._22 = -0.5f;
        matrix._33 = 0.5f;
        matrix._41 = 0.5f + u;
        matrix._42 = 0.5f - v;
        m_device->SetTransform(D3DTS_TEXTURE1, &matrix);
    }
    else
    {
        g_pRenderDevice->SetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        g_pRenderDevice->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
        SetTextureColorOperation(1, D3DTOP_DISABLE, D3DTA_TEXTURE, D3DTA_CURRENT);
        m_device->SetTextureStageState(1, D3DTSS_MINFILTER, D3DTEXF_POINT);
        m_device->SetTextureStageState(1, D3DTSS_MAGFILTER, D3DTEXF_POINT);
        m_device->SetTextureStageState(1, D3DTSS_MAXANISOTROPY, 1);
    }
}

static inline void SetDeviceLightRange(D3DLIGHT8& light, const SPrimLightOmni* omni)
{
    unsigned int color = omni->lDiffuseColor | 0xff000000;
    UnpackRGB(&light.Diffuse.r, color);
    light.Diffuse.a = (color >> 24) * (1.0f / 255.0f);
    light.Range = omni->fFarRange;
    light.Attenuation0 = 0.0f;
    light.Attenuation1 = 1.0f / (omni->fMultiplier * omni->fFarRange * 0.1f);
    light.Attenuation2 = 0.0f;
}

void ZRenderD3DResource::ApplySubmissionLights(ZRenderD3DSubmissionLights* lights)
{
    D3DLIGHT8 light;
    const ZRenderD3DSubmissionLights& source = *lights;
    if (!m_cutSequenceCount)
    {
        memset(&light, 0, sizeof(light));
        light.Type = D3DLIGHT_DIRECTIONAL;
        for (unsigned int i = 0; i < ZRenderD3DSubmissionLights::SlotCount; ++i)
        {
            const float* direction = source.slots[i].direction;
            const float* color = source.slots[i].color;
            if (color[0] == 0.0f && color[1] == 0.0f && color[2] == 0.0f
                    && i != ZRenderD3DSubmissionLights::EnvironmentSlot)
                m_device->LightEnable(i, FALSE);
            else
            {
                light.Diffuse = *reinterpret_cast<const D3DCOLORVALUE*>(color);
                if (i == ZRenderD3DSubmissionLights::EnvironmentSlot)
                {
                    light.Ambient.r = source.back[0];
                    light.Ambient.g = source.back[1];
                    light.Ambient.b = source.back[2];
                    light.Ambient.a = source.back[3];
                }
                vcpy(&light.Direction.x, direction);
                vneg(&light.Direction.x);
                m_device->SetLight(i, &light);
                m_device->LightEnable(i, TRUE);
            }
        }
        return;
    }

    // Using the arrays directly changes the VC6 stack frame.
    SPrimLight* const (&records)[ZRenderD3DSubmissionLights::MaxRecords] = source.records;
    ZBaseGeom* const (&nodes)[ZRenderD3DSubmissionLights::MaxRecords] = source.nodes;
    const unsigned int& lightCount = source.count;
    unsigned int i;
    for (i = 0; i < lightCount; ++i)
    {
        const SPrimLight* const& record = static_cast<const SPrimLight*>(records[i]);
        const ZBaseGeom& node = *nodes[i];
        memset(&light, 0, sizeof(light));
        m_device->LightEnable(i, TRUE);
        switch (record->lLightType)
        {
        case SPrimLight::Omni:
        {
            light.Type = D3DLIGHT_POINT;
            float position[3] = { 0, 0, 0 };
            node.GetRootPoint(position);
            m_sceneCamera->GetLocalPoint(position);
            vcpy(&light.Position.x, position);
            SetDeviceLightRange(light, static_cast<const SPrimLightOmni*>(record));
            break;
        }
        case SPrimLight::Spot:
        case SPrimLight::SpotSquare:
        {
            light.Type = D3DLIGHT_SPOT;
            float position[4] = { 0, 0, 0 };
            float direction[4] = { 0, 0, 1 };
            node.GetRootPoint(position);
            node.GetRootVect(direction);
            m_sceneCamera->GetLocalPoint(position);
            m_sceneCamera->GetLocalVect(direction);
            vcpy(&light.Position.x, position);
            vcpy(&light.Direction.x, direction);
            const SPrimLightSpot* spot = static_cast<const SPrimLightSpot*>(record);
            SetDeviceLightRange(light, spot);
            light.Falloff = 1.0f;
            light.Theta = spot->fHotSpot * 2.0f;
            light.Phi = spot->fFallOff * 2.0f;
            break;
        }
        case SPrimLight::Directional:
        {
            light.Type = D3DLIGHT_DIRECTIONAL;
            const SPrimLightDirectional* directional = static_cast<const SPrimLightDirectional*>(record);
            const unsigned int frontColor = directional->lDiffuseColor;
            const unsigned int backColor = directional->lDiffuseColorBack;
            float front[4], back[4];
            UnpackRGB(front, frontColor);
            UnpackRGB(back, backColor);
            vsub(front, back);
            if (front[0] < 0.0f)
                front[0] = 0.0f;
            if (front[1] < 0.0f)
                front[1] = 0.0f;
            if (front[2] < 0.0f)
                front[2] = 0.0f;
            front[3] = 1.0f;
            back[3] = 1.0f;
            float direction[4] = { 0, 0, 1, 0 };
            node.GetRootVect(direction);
            m_sceneCamera->GetLocalVect(direction);
            vcpy(&light.Direction.x, direction);
            light.Ambient = *reinterpret_cast<D3DCOLORVALUE*>(back);
            light.Diffuse = *reinterpret_cast<D3DCOLORVALUE*>(front);
            break;
        }
        default:
            m_device->LightEnable(i, FALSE);
            continue;
        }
        m_device->SetLight(i, &light);
    }
    for (i = lightCount; i < ZRenderD3DSubmissionLights::MaxRecords; ++i)
        m_device->LightEnable(i, FALSE);
}

void ZRenderD3DResource::SetSubmissionLighting(bool enabled, SDrawOrderEntryData* submission,
    bool selectLights)
{
    if (!(m_enabledFeatures & RenderFeature::Lighting))
        return;
    if (enabled)
    {
        if (g_renderState.lightingEnabled != 1)
        {
            g_renderState.lightingEnabled = 1;
            g_pRenderDevice->SetRenderState(D3DRS_LIGHTING, TRUE);
        }
        ZRenderD3DSubmissionLights local;
        ZRenderD3DSubmissionLights* lights;
        if (selectLights)
        {
            if (submission->uListID & ZBaseGeom::ListOwnerDraw)
                lights = reinterpret_cast<ZRenderD3DSubmissionLights*>(
                    submission->uListID & ~ZBaseGeom::ListOwnerDraw);
            else
            {
                lights = &local;
                if (m_cutSequenceCount)
                    CollectLightRecords(submission, local.records, local.nodes, &local.count);
                else
                    BuildSubmissionLights(submission, &local);
            }
        }
        else
            lights = submission->lights;
        ApplySubmissionLights(lights);
    }
    else if (g_renderState.lightingEnabled != 0)
    {
        g_renderState.lightingEnabled = 0;
        g_pRenderDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
    }
}

void ZRenderD3DResource::FlushPrims()
{
    unsigned int flags = m_cameraDisabledFeatures | m_disabledFeatures;
    m_enabledFeatures = RenderFeature::Textures | RenderFeature::Lighting;
    if (flags & RenderFeature::Textures)
        m_enabledFeatures &= ~RenderFeature::Textures;
    if (flags & RenderFeature::Lighting)
        m_enabledFeatures &= ~RenderFeature::Lighting;
    SetLightingState(FALSE);
    if (!m_enabledFeatures)
        m_device->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
    ZRenderD3DResourceParent::FlushPrims();
    if (!g_pSysInterface->m_renderer->m_disablePolyLimit &&
        m_triangles - m_triangleAdjustment > m_polyLimit)
        DrawPolyLimitWarning();
    if (!m_enabledFeatures)
        m_device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);

    ApplyMeshRenderState(0, 0, 0);
    SetSubmissionLighting(false, 0, true);
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    m_device->SetTransform(D3DTS_TEXTURE0, &identity);
    for (unsigned int i = 0; i < 8; ++i)
        m_device->LightEnable(i, FALSE);
}

#include "engine/drawing/_d3d/RenderD3DMeshRanges.h"
#include "engine/drawing/_d3d/RenderD3DFrameRecord.inl"

inline void ZRenderD3DResource::SetStripModelView(const ZRenderD3DMeshRecord* record,
    const SDrawOrderEntryData* submission)
{
    // Loading the two fields into locals preserves the x87 argument order.
    float modelScale = record->m_modelScale;
    float radialOffset = record->m_radialOffset;
    SetModelView(submission->m, submission->p, radialOffset, modelScale);
}

inline void ZRenderD3DResource::ApplyStripState(const ZRenderD3DMeshRecord* record)
{
    ApplyMeshRenderState(record->lDrawMode, record->m_color, record->m_alphaRef);
}

void ZRenderD3DResource::DrawStreamedStrips(const unsigned short* strips, unsigned int vertexBase,
    unsigned int vertexCount, unsigned int triangleAdjustment, unsigned int* triangles,
    unsigned int* adjustmentTotal, unsigned int* calls)
{
    unsigned int stripCount = *strips++;
    for (unsigned int strip = 0; strip < stripCount; ++strip)
    {
        unsigned int count = *strips++;
        unsigned int start;
        StreamStripIndices(m_dynamicIndices, strips, count, vertexBase, start);
        m_device->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, vertexBase, vertexCount, start, count - 2);
        *triangles += count - 2;
    }
    *calls += stripCount;
    *adjustmentTotal += triangleAdjustment;
}

// Only populated buckets are cleared. Returning the head by reference
// keeps the caller's entry variable in the six Windows flush loops.
static __forceinline void TakeBucket(SDrawOrderList* group, unsigned int bucket, SDrawOrderEntry*& entry)
{
    entry = group->pDrawOrderEntry[bucket];
    if (entry)
        group->pDrawOrderEntry[bucket] = 0;
}

void ZRenderD3DResource::FlushPrimsLineStrip(SDrawOrderList* group)
{
    if (group->lLowDrawOrders == group->lNumData)
        return;

    unsigned char* buffer = g_pSysInterface->m_renderer->m_primBuffer;
    BindStream(0, m_dynamicVertices->m_buffer, sizeof(ZRenderD3DMeshVertex));
    SetCachedVertexShader(ZRenderD3DMeshVertex::FVF);
    BindIndices(m_dynamicIndices->m_buffer, 0);
    BindBucketTexture(0, 0, true);
    for (unsigned int i = group->lLowDrawOrders; i != group->lNumDrawOrders; ++i)
    {
        SDrawOrderEntry* entry;
        TakeBucket(group, i, entry);
        if (entry)
        {
            do
            {
                ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(entry->m_pPrims);
                SDrawOrderEntryData* submission = entry->pData;
                SetStripModelView(record, submission);
                ApplyStripState(record);
                const ZRenderD3DMeshVertex* vertices = record->Vertices(buffer);
                bool lit = submission->uListID && (record->lDrawMode & DrawMode::ReceiveLight);
                SetSubmissionLighting(lit, submission, true);

                unsigned int vertexCount = record->lNrEntries;
                unsigned int base;
                void* dest = LockDynamicBuffer(m_dynamicVertices, vertexCount, base, sizeof(ZRenderD3DMeshVertex));
                memcpy(dest, vertices, vertexCount * sizeof(ZRenderD3DMeshVertex));
                m_dynamicVertices->Unlock();

                const unsigned short* strips = record->Indices(buffer);
                unsigned int stripCount = *strips++;
                for (unsigned int strip = 0; strip < stripCount; ++strip)
                {
                    unsigned int count = *strips++;
                    unsigned int start;
                    StreamStripIndices(m_dynamicIndices, strips, count, base, start);
                    m_device->DrawIndexedPrimitive(D3DPT_LINESTRIP, base, vertexCount, start, count - 1);
                }
                entry = entry->pNext;
            } while (entry);
        }
    }
}

void ZRenderD3DResource::FlushPrimsSplines(SDrawOrderList* group)
{
    FlushPrimsLineStrip(group);
}

void __fastcall DrawIndexedStrips(ZRenderD3DMeshRanges* mesh, unsigned int vertexCount,
    unsigned int triangleAdjustment, unsigned int* triangles, unsigned int* calls, unsigned int* adjustmentTotal)
{
    for (unsigned int i = 0; i < mesh->stripCount; ++i)
    {
        ZRenderD3DIndexRange* strip = &mesh->indices[i];
        unsigned int count = strip->count;
        g_pRenderDevice->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, vertexCount, strip->start, count - 2);
        *triangles += count - 2;
    }
    *calls += mesh->stripCount;
    *adjustmentTotal += triangleAdjustment;
}

static __forceinline void SetShadowPassState()
{
    SetLightingState(FALSE);
    SetCachedState(D3DRS_ALPHABLENDENABLE, TRUE, g_renderState.alphaBlendEnabled);
    SetCachedState(D3DRS_ZWRITEENABLE, FALSE, g_renderState.depthWriteEnabled);
    SetBlendFactors(D3DBLEND_ZERO, D3DBLEND_INVSRCCOLOR);
    g_pRenderDevice->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    g_pRenderDevice->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    SetCachedState(D3DRS_FOGCOLOR, g_renderState.blackFogColor, g_renderState.fogColor);
}

__forceinline void ZRenderD3DResource::DrawBucketStrips(bool streamed, ZRenderD3DMeshRecord* record,
    unsigned int vertexCount, ZRenderD3DMeshRanges* mesh, const unsigned short* strips, unsigned int base)
{
    if (streamed)
        DrawStreamedStrips(strips, base, vertexCount, record->m_triangleAdjustment,
            &m_triangles, &m_triangleAdjustment, &m_stripCount);
    else
        DrawIndexedStrips(mesh, vertexCount, record->m_triangleAdjustment,
            &m_triangles, &m_stripCount, &m_triangleAdjustment);
}

inline void ZRenderD3DResource::ApplyEnvironmentState(const ZRenderD3DMeshRecord* record)
{
    ApplyMeshRenderState((record->lDrawMode & DrawMode::TwoSided) |
        DrawMode::NoDepthWrite | DrawMode::Additive, 0, 0);
}

__forceinline void ZRenderD3DResource::RestoreBucketTexture(const ZRenderD3DMeshRecord* record)
{
    BindBucketTexture(record->lTextureId, 0, true);
    m_cachedDrawState = -1;
}

__forceinline void ZRenderD3DResource::DrawBucketPasses(bool streamed, SDrawOrderEntry* entry,
    ZRenderD3DMeshRecord* record, ZDrawEntry* draw, unsigned int vertexCount,
    ZRenderD3DMeshRanges* mesh, const unsigned short* strips, unsigned int base)
{
    DrawBucketStrips(streamed, record, vertexCount, mesh, strips, base);
    if (!m_enabledFeatures)
        return;
    const unsigned int bumpEnvironment = DrawMode::EnvironmentMap | DrawMode::BumpMap;
    if ((record->lDrawMode & bumpEnvironment) == bumpEnvironment)
    {
        ApplyEnvironmentState(record);
        unsigned int frame = static_cast<int>(draw->textureFrameNr);
        SetBumpEnvironmentTexture(true, record->m_environmentTexture, record->m_bumpTexture,
            record->m_environmentOpacity, record->m_bumpMatrixScale,
            record->m_bumpLuminanceScale, record->m_bumpLuminanceOffset, frame, frame);
        DrawBucketStrips(streamed, record, vertexCount, mesh, strips, base);
        SetBumpEnvironmentTexture(false, 0, 0, 0, 0, 0, 0, 0, 0);
        RestoreBucketTexture(record);
    }
    else if (record->lDrawMode & DrawMode::EnvironmentMap)
    {
        ApplyEnvironmentState(record);
        SetEnvironmentTexture(true, record->m_environmentTexture, record->m_environmentOpacity,
            static_cast<int>(draw->textureFrameNr));
        DrawBucketStrips(streamed, record, vertexCount, mesh, strips, base);
        SetEnvironmentTexture(false, 0, 0, 0);
        RestoreBucketTexture(record);
    }
    const unsigned int noShadow = DrawMode::FlatDirectional | DrawMode::Shadow;
    if (entry->shadowMask && !(record->lDrawMode & noShadow) && (record->lDrawMode & DrawMode::ReceiveLight))
    {
        unsigned int mask = entry->shadowMask;
        SetShadowPassState();
        for (unsigned int i = 0; mask; mask >>= 1, ++i)
        {
            if (mask & 1)
            {
                SetShadowTexture(true, m_shadowTextures[i]);
                DrawBucketStrips(streamed, record, vertexCount, mesh, strips, base);
            }
        }
        SetShadowTexture(false, 0);
        RestoreBucketTexture(record);
    }
}

// Earlier inline definitions change VC6 emission of the inherited state queries.

void ZRenderD3DResource::DrawBucketEntry(SDrawOrderEntry* entry)
{
    unsigned char* buffer = g_pSysInterface->m_renderer->m_primBuffer;
    if (!g_pSysInterface->m_renderer->m_disablePolyLimit &&
        m_triangles - m_triangleAdjustment > m_polyLimit)
        return;

    SDrawOrderEntryData* submission = entry->pData;
    if (!submission->lDrawId)
        return;

    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(entry->m_pPrims);
    if (record->lDrawMode & DrawMode::SkipStrip)
        return;
    SetStripModelView(record, submission);
    ZDrawEntry* draw;
    bool lit;
    if (submission->lDrawId)
    {
        draw = m_cache->GetDrawEntry(submission->lDrawId);
        if (draw->textureFrameNr != 0.0f)
            BindBucketTexture(record->lTextureId, static_cast<int>(draw->textureFrameNr), true);
        lit = submission->uListID && !draw->meshes && (record->lDrawMode & DrawMode::ReceiveLight);
    }
    else
    {
        draw = 0;
        lit = false;
    }
    if (record->lDrawMode != m_cachedDrawState)
    {
        m_cachedDrawState = record->lDrawMode;
        ApplyStripState(record);
    }
    SetSubmissionLighting(lit, submission, true);
    ZRenderD3DMeshVertex* source = record->Vertices(buffer);
    unsigned int vertexCount = record->lNrEntries;

    // Both paths use the same vertex base. Separate locals change VC6 stack allocation.
    unsigned int base;
    if (draw && draw->meshes)
    {
        ZRenderD3DMeshRanges* mesh = &draw->meshes[record->lSubPrimNr];
        SetCachedVertexShader(ZRenderD3DMeshVertex::FVF);
        base = mesh->vertexStart;
        unsigned int page = ZDrawBaseGeomsD3D::DecodePage(base, m_verticesPerPage);
        BindStream(0, m_meshVertexPages[page]->m_buffer, sizeof(ZRenderD3DMeshVertex));
        BindIndices(m_meshIndices->m_buffer, base);
        DrawBucketPasses(false, entry, record, draw, vertexCount, mesh, 0, 0);
    }
    else
    {
        BindStream(0, m_dynamicVertices->m_buffer, sizeof(ZRenderD3DMeshVertex));
        SetCachedVertexShader(ZRenderD3DMeshVertex::FVF);
        BindIndices(m_dynamicIndices->m_buffer, 0);
        base = 0;
        ZRenderD3DMeshVertex* dest = static_cast<ZRenderD3DMeshVertex*>(
            LockDynamicBuffer(m_dynamicVertices, vertexCount, base, sizeof(ZRenderD3DMeshVertex)));
        if (record->m_frameCount == 1)
        {
            for (unsigned int j = 0; j < vertexCount; ++j)
                REH2_COPY_MESH_VERTEX(dest[j], source[j], MeshAnimation::HalfColor(source[j].color));
        }
        else
        {
            int frame;
            unsigned int next;
            float fraction = MeshAnimation::SelectFrames(*record, draw->m_fFrameNr, frame, next);
            ZRenderD3DMeshVertex* first = source + frame * vertexCount;
            ZRenderD3DMeshVertex* second = source + next * vertexCount;
            for (unsigned int j = 0; j < vertexCount; ++j)
                MeshAnimation::Interpolate(dest[j], first + j, second + j, fraction, true);
        }
        m_dynamicVertices->Unlock();
        const unsigned short* strips = record->Indices(buffer);
        DrawBucketPasses(true, entry, record, draw, vertexCount, 0, strips, base);
    }
}

void ZRenderD3DResource::FlushPrimsStrip(SDrawOrderList* group)
{
    if (!group->lNumData)
        return;
    m_cachedDrawState = -1;
    float depthScale = m_depthScale * 256.0f;
    ZEntryIndexSort<SDrawOrderEntry> queue;
    for (unsigned int i = 0; i != group->lNumDrawOrders; ++i)
    {
        SDrawOrderEntry* entry;
        TakeBucket(group, i, entry);
        if (entry)
        {
            BindBucketTexture(entry->m_pPrims->lTextureId, 0, true);
            do
            {
                unsigned int flags = static_cast<SPrimStrips*>(entry->m_pPrims)->lDrawMode;
                if (!(flags & DrawMode::NoDepthSort) && (flags & DrawMode::DepthSortMask) &&
                    !(flags & DrawMode::HardOpacity))
                {
                    int depth = static_cast<int>(entry->pData->p[2] * depthScale);
                    if (depth < 0)
                        depth = 0;
                    else if (depth > 255)
                        depth = 255;
                    queue.Add(entry, static_cast<unsigned char>(depth));
                }
                else
                    DrawBucketEntry(entry);
                entry = entry->pNext;
            } while (entry);
        }
    }
    for (int depth = queue.highest; depth >= queue.lowest; --depth)
    {
        unsigned char index = queue.heads[depth];
        while (index)
        {
            ZEntryIndexSort<SDrawOrderEntry>::Entry* item = &queue.sorted[index];
            SDrawOrderEntry* entry = item->entry;
            BindBucketTexture(entry->m_pPrims->lTextureId, 0, true);
            DrawBucketEntry(entry);
            m_cachedDrawState = -1;
            index = static_cast<unsigned char>(item->next);
        }
    }
}

static unsigned short quadIndices[6] = { 0, 1, 3, 1, 2, 3 };

void ZRenderD3DResource::DrawQuadIndices(unsigned int count, unsigned int base)
{
    if (!count)
        return;

    unsigned int vertex = base;
    unsigned int start;
    unsigned int triangles = count * 2;
    unsigned int indexCount = count * 6;
    unsigned short* indices = LockDynamicBuffer(m_dynamicIndices, indexCount, start, sizeof(unsigned short));
    for (unsigned int i = 0; i < indexCount; i += 6, vertex += 4)
    {
        for (unsigned int j = 0; j < 6; ++j)
            *indices++ = static_cast<unsigned short>(quadIndices[j] + vertex);
    }
    m_dynamicIndices->Unlock();

    m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, base, count * 4, start, triangles);
    m_triangles += triangles;
}

// Two temporary formats share the staging buffer used by slot +0x338.
void ZRenderD3DResource::DrawSpriteQuads(const ZRenderD3DScaledSprite* input, unsigned int count,
    const float (*corners)[3], unsigned int color)
{
    float uv[4][2] = { {0, 0}, {1, 0}, {1, 1}, {0, 1} };
    unsigned int base;
    ZRenderD3DMeshVertex* output = static_cast<ZRenderD3DMeshVertex*>(
        LockDynamicBuffer(m_dynamicVertices, count * 4, base, sizeof(ZRenderD3DMeshVertex)));
    if (corners)
    {
        for (unsigned int i = 0; i != count; ++i, ++input)
        {
            uv[0][0] = input->fULeft;
            uv[3][0] = input->fULeft;
            uv[1][0] = input->fURight;
            uv[2][0] = input->fURight;
            for (unsigned int j = 0; j < 4; ++j)
            {
                output[j].position[0] = corners[j][0] * input->fScale + input->p[0];
                output[j].position[1] = corners[j][1] * input->fScale + input->p[1];
                output[j].position[2] = corners[j][2] * input->fScale + input->p[2];
                output[j].normal[0] = 0.0f;
                output[j].normal[1] = 0.0f;
                output[j].normal[2] = 1.0f;
                output[j].color = color;
                output[j].uv[0] = uv[j][0];
                output[j].uv[1] = uv[j][1];
            }
            output += 4;
        }
    }
    else
    {
        const ZRenderD3DSpriteQuad* sprite = reinterpret_cast<const ZRenderD3DSpriteQuad*>(input);
        for (unsigned int i = 0; i != count; ++i, ++sprite)
        {
            uv[0][0] = sprite->fULeft;
            uv[3][0] = sprite->fULeft;
            uv[1][0] = sprite->fURight;
            uv[2][0] = sprite->fURight;
            const float (*point)[3] = sprite->p;
            for (unsigned int j = 0; j < 4; ++point, ++j)
            {
                vcpy(output[j].position, *point);
                output[j].normal[0] = 0.0f;
                output[j].normal[1] = 0.0f;
                output[j].normal[2] = 1.0f;
                output[j].color = color;
                output[j].uv[0] = uv[j][0];
                output[j].uv[1] = uv[j][1];
            }
            output += 4;
        }
    }
    m_dynamicVertices->Unlock();
    DrawQuadIndices(count, base);
}

static const unsigned int spriteU[] = {0, 1, 1, 0};
static const unsigned int spriteV[] = {0, 0, 1, 1};

// Only adjacent boxes with the same sprite storage and origin are batched.
// The outer loop advances from the last entry included here.
static inline void CollectSpriteBoxes(unsigned int& count, SDrawOrderEntry*& entry,
    const SSpriteArray* sprites, const float* position, const SSpriteArrayBox** boxes)
{
    SDrawOrderEntry* next;
    do
    {
        boxes[count++] = reinterpret_cast<const SSpriteArrayBox*>(sprites);
        next = entry->pNext;
        if (!next || next->pData->lSpriteType != SPRITETYPE_ARRAY_BOX)
            break;
        const SSpriteArray* other = next->pData->pSpriteArray;
        if (other->pSprites != sprites->pSprites ||
            position[0] != next->pData->p[0] ||
            position[1] != next->pData->p[1] ||
            position[2] != next->pData->p[2])
            break;
        sprites = other;
        entry = next;
    } while (true);
}

void ZRenderD3DResource::FlushPrimsSprite(SDrawOrderList* group)
{
    if (!group->lNumData)
        return;

    BindStream(0, m_dynamicVertices->m_buffer, sizeof(ZRenderD3DMeshVertex));
    BindIndices(m_dynamicIndices->m_buffer, 0);
    SetCachedVertexShader(ZRenderD3DMeshVertex::FVF);
    SetLightingState(FALSE);
    for (unsigned int i = 0; i != group->lNumDrawOrders; ++i)
    {
        SDrawOrderEntry* entry;
        TakeBucket(group, i, entry);
        if (!entry)
            continue;
        BindBucketTexture(i, 0, false);
        float corners[4][3] = { {-0.5f,-0.5f,0}, {0.5f,-0.5f,0}, {0.5f,0.5f,0}, {-0.5f,0.5f,0} };
        for (; entry; entry = entry->pNext)
        {
            SDrawOrderEntryData* data = entry->pData;
            const float* matrix = entry->pData->m;
            const float* position = entry->pData->p;
            SetModelView(data->m, position, 0, 0);
            if (data->lSpriteType == SPRITETYPE_ARRAY_BOX)
            {
                unsigned int count = 0;
                SPrimSpritesArray* prim =
                    static_cast<SPrimSpritesArray*>(entry->m_pPrims);
                const SSpriteArrayBox* boxes[512];
                const SSpriteArray* sprites = data->pSpriteArray;
                CollectSpriteBoxes(count, entry, sprites, data->p, boxes);
                ApplyMeshRenderState(prim->lDrawMode | DrawMode::TwoSided, -1, 0);
                DrawSpriteBoxes(matrix, position, boxes, count);
            }
            else
            {
                const SSpriteArray* sprites = data->pSpriteArray;
                if (sprites->lNumSprites)
                {
                    ApplyMeshRenderState(static_cast<SPrimSpritesArray*>(entry->m_pPrims)->lDrawMode, -1, 0);
                    // All three vertex formats share the lock's base index.
                    unsigned int base;
                    if (data->lSpriteType == SPRITETYPE_ARRAY)
                    {
                        float uv[4][2] = { {0,0}, {1,0}, {1,1}, {0,1} };
                        SetModelView(0, 0, 0, 0);
                        unsigned int left = sprites->lNumSprites;
                        unsigned int index = 0;
                        while (left)
                        {
                            unsigned int count = left <= SpriteBatchSize ? left : SpriteBatchSize;
                            left -= count;
                            ZRenderD3DMeshVertex* output = static_cast<ZRenderD3DMeshVertex*>(
                                LockDynamicBuffer(m_dynamicVertices, count * 4, base, sizeof(ZRenderD3DMeshVertex)));
                            for (unsigned int j = 0; j < count; ++j)
                            {
                                const SSpriteArrayElement* sprite = &sprites->pSprites[index++];
                                float center[3];
                                vmmul(center, sprite->p, matrix);
                                vadd(center, position);
                                for (unsigned int k = 0; k < 4; ++k)
                                {
                                    float angle = sprite->fAngle;
                                    float cosine = fast_cos(angle);
                                    float sine = fast_sin(angle);
                                    float x = corners[k][0] * sprite->fScale;
                                    float y = corners[k][1] * sprite->fScale;
                                    output[k].position[0] = x * cosine + y * sine + center[0];
                                    output[k].position[1] = y * cosine - x * sine + center[1];
                                    output[k].position[2] = center[2];
                                    output[k].color = sprite->lColor;
                                    output[k].uv[0] = uv[k][0];
                                    output[k].uv[1] = uv[k][1];
                                }
                                output += 4;
                            }
                            m_dynamicVertices->Unlock();
                            DrawQuadIndices(count, base);
                        }
                        continue;
                    }
                    // The UV and raw paths name the vertex count and base
                    // reference before locking. This affects the cursor update.
                    if (data->lSpriteType == SPRITETYPE_ARRAY_UV)
                    {
                        float x = sqrt(data->m[6] * data->m[6] +
                            data->m[7] * data->m[7] + data->m[8] * data->m[8]);
                        float y = sqrt(data->m[3] * data->m[3] +
                            data->m[4] * data->m[4] + data->m[5] * data->m[5]);
                        SetModelView(0, 0, 0, 0);
                        unsigned int left = sprites->lNumSprites;
                        unsigned int index = 0;
                        while (left)
                        {
                            unsigned int count = left <= SpriteBatchSize ? left : SpriteBatchSize;
                            left -= count;
                            unsigned int vertices = count * 4;
                            unsigned int& start = base;
                            void* dest =
                                LockDynamicBuffer(m_dynamicVertices, vertices, start, sizeof(ZRenderD3DMeshVertex));
                            ZRenderD3DMeshVertex* output = static_cast<ZRenderD3DMeshVertex*>(dest);
                            for (unsigned int j = 0; j < count; ++j)
                            {
                                const SSpriteArrayElementUV* sprite = &sprites->pSpritesUV[index++];
                                float center[3];
                                vmmul(center, sprite->p, matrix);
                                vadd(center, position);
                                for (unsigned int k = 0; k < 4; ++k)
                                {
                                    output[k].position[0] = ((float)(x * corners[k][0])) * sprite->fScale[0] + center[0];
                                    output[k].position[1] = ((float)(y * corners[k][1])) * sprite->fScale[1] + center[1];
                                    output[k].position[2] = center[2];
                                    output[k].color = sprite->lColor;
                                    output[k].uv[0] = sprite->u[spriteU[k]];
                                    output[k].uv[1] = sprite->v[spriteV[k]];
                                }
                                output += 4;
                            }
                            m_dynamicVertices->Unlock();
                            DrawQuadIndices(count, base);
                        }
                        continue;
                    }
                    if (data->lSpriteType == SPRITETYPE_ARRAY_RAW)
                    {
                        SetModelView(0, 0, 0, 0);
                        unsigned int left = sprites->lNumSprites;
                        unsigned int index = 0;
                        while (left)
                        {
                            unsigned int count = left <= SpriteBatchSize ? left : SpriteBatchSize;
                            left -= count;
                            unsigned int vertices = count * 4;
                            unsigned int& start = base;
                            void* dest =
                                LockDynamicBuffer(m_dynamicVertices, vertices, start, sizeof(ZRenderD3DMeshVertex));
                            ZRenderD3DMeshVertex* output = static_cast<ZRenderD3DMeshVertex*>(dest);
                            for (unsigned int j = 0; j < count; ++j)
                            {
                                const SSpriteArrayElementRaw* sprite = &sprites->pSpritesRaw[index++];
                                float center[3];
                                vmmul(center, sprite->p, matrix);
                                vadd(center, position);
                                for (unsigned int k = 0; k < 4; ++k)
                                {
                                    output[k].position[0] = corners[k][0] * sprite->fScale[0] + center[0];
                                    output[k].position[1] = corners[k][1] * sprite->fScale[1] + center[1];
                                    output[k].position[2] = center[2];
                                    output[k].color = sprite->lColor[k];
                                    output[k].uv[0] = sprite->uv[k * 2];
                                    output[k].uv[1] = sprite->uv[k * 2 + 1];
                                }
                                output += 4;
                            }
                            m_dynamicVertices->Unlock();
                            DrawQuadIndices(count, base);
                        }
                        continue;
                    }

                    ModuleDebugBreak();
                    ModuleDebugBreak();
                }
            }
        }
    }
}

#include "engine/zstdlib/trigonometry_sincos.inl"

#include "engine/drawing/_d3d/RenderD3DSkinning.inl"

inline void ZRenderD3DResource::DrawBoneStrips(const unsigned char* base,
    const ZRenderD3DMeshRecord* mesh, unsigned int vertexStart, unsigned int vertexCount)
{
    const unsigned short* indices = mesh->Indices(base);
    unsigned int strips = *indices++;
    for (unsigned int strip = 0; strip < strips; ++strip)
    {
        unsigned int count = *indices++;
        unsigned int indexStart;
        StreamStripIndices(m_dynamicIndices, indices, count, vertexStart, indexStart);
        m_device->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, vertexStart, vertexCount, indexStart, count - 2);
        m_boneTriangles += count - 2;
    }
    m_stripCount += strips;
    m_boneTriangleAdjustment += mesh->m_triangleAdjustment;
}

void ZRenderD3DResource::FlushPrimsBones(SDrawOrderList* group)
{
    if (!group->lNumData)
        return;

    m_boneSubmissions += group->lNumData;
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    BoneTransform* transform = g_skinTransforms;
    for (unsigned int k = 0; k != group->lNumData; ++k)
    {
        SDrawOrderEntryData* data = group->pDataBuffer[k];
        ZRenderD3DSkinnedMesh* mesh = reinterpret_cast<ZRenderD3DSkinnedMesh*>(base + data->lMainPrim);
        data->pBoneDest = *transform;
        const ZBone* bones = m_cache->GetDrawEntry(data->lDrawId)->m_pBones;
        const ZBone* bind = reinterpret_cast<const ZBone*>(base + mesh->m_globalBones);
        float offset[3];
        float matrix[9];
        for (unsigned int b = 0; b != mesh->m_boneCount; ++bones, ++bind, ++transform, ++b)
        {
            REH2_BUILD_BONE_TRANSFORM(*transform, bones, bind, offset, matrix);
        }
        m_boneCount += mesh->m_boneCount;
    }
    if (m_cutSequenceLights)
    {
        FlushLitBones(group);
        return;
    }
    if (m_useVertexShader && !m_cutSequenceCount)
    {
        FlushShaderBones(group);
        return;
    }

    BindStream(0, m_dynamicVertices->m_buffer, sizeof(ZRenderD3DMeshVertex));
    SetCachedVertexShader(ZRenderD3DMeshVertex::FVF);
    BindIndices(m_dynamicIndices->m_buffer, 0);
    for (unsigned int i = 0; i != group->lNumDrawOrders; ++i)
    {
        SDrawOrderEntry* entry;
        TakeBucket(group, i, entry);
        if (!entry)
            continue;
        BindBucketTexture(i, 0, true);
        do
        {
            ZRenderD3DSkinnedMesh* mesh = static_cast<ZRenderD3DSkinnedMesh*>(entry->m_pPrims);
            SDrawOrderEntryData* data = entry->pData;
            ApplyStripState(mesh);
            SetStripModelView(mesh, data);

            SetSubmissionLighting(true, data, false);
            float palette[Skinning::PaletteFloats];
            Skinning::PackPalette(palette, base, mesh, data->pBoneDest);

            unsigned int vertexCount = mesh->lNrEntries;
            const ZRenderD3DSkinnedVertex* vertices = mesh->SkinnedVertices(base);
            unsigned int vertexStart;
            ZRenderD3DMeshVertex* dest = static_cast<ZRenderD3DMeshVertex*>(
                LockDynamicBuffer(m_dynamicVertices, mesh->lNrEntries, vertexStart, sizeof(ZRenderD3DMeshVertex)));
            Skinning::SkinVertices(dest, vertices, palette, vertexCount, true);
            m_dynamicVertices->Unlock();
            DrawBoneStrips(base, mesh, vertexStart, vertexCount);
            entry = entry->pNext;
        } while (entry);
    }
}

static inline void ScaleShaderColor(float* out, const float* color)
{
    out[0] = color[0] * 0.5f;
    out[1] = color[1] * 0.5f;
    out[2] = color[2] * 0.5f;
    out[3] = color[3] * 0.5f;
}

static inline void TransformShaderLight(ZRenderD3DSubmissionLights& dest,
    const ZRenderD3DSubmissionLights& src, unsigned int i, const float* matrix)
{
    vmtmul(dest.slots[i].direction, src.slots[i].direction, matrix);
    ScaleShaderColor(dest.slots[i].color, src.slots[i].color);
}

// The February D3D renderer retains this direction and height packer
// before the bone preparation path. The local name is provisional.
DWORD __fastcall VectorToRGBA(const D3DXVECTOR3* direction, float height)
{
    DWORD r = DWORD(127.0f * direction->x + 128.0f);
    DWORD g = DWORD(127.0f * direction->y + 128.0f);
    DWORD b = DWORD(127.0f * direction->z + 128.0f);
    // Only the low byte of alpha survives the shift. The earlier DLL
    // uses a full DWORD here, which gives VC6 a different sign for the
    // scale. Retail takes its negative scale from zprimcontrolbase.
    DWORD a = DWORD(255.0f * height) & 0xff;
    return (a << 24) + (r << 16) + (g << 8) + b;
}

void ZRenderD3DResource::FlushShaderBones(SDrawOrderList* group)
{
    SetCachedVertexShader(g_vertexShader);
    m_device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    m_device->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_NONE);
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    for (unsigned int i = 0; i != group->lNumData; ++i)
    {
        SDrawOrderEntryData* data = group->pDataBuffer[i];
        ZDrawEntry* draw = m_cache->GetDrawEntry(data->lDrawId);
        ZRenderD3DSharedRanges* shared = draw->shared;
        if (!shared || (!shared->needsUpload && !m_deviceReset))
            continue;

        ZRenderD3DSkinnedVertex* vertices = static_cast<ZRenderD3DSkinnedVertex*>(m_shaderVertices->Lock(0, 0));
        ZRenderD3DSkinnedVertex* dest = vertices + shared->starts[0];
        unsigned int handle = draw->m_pBaseGeom->Prim();
        while (handle)
        {
            ZRenderD3DSkinnedMesh* mesh = reinterpret_cast<ZRenderD3DSkinnedMesh*>(base + handle);
            memcpy(dest, mesh->SkinnedVertices(base), mesh->lNrEntries * sizeof(ZRenderD3DSkinnedVertex));
            dest += mesh->lNrEntries;
            handle = mesh->lNextPrim;
        }
        m_shaderVertices->Unlock();
        shared->needsUpload = 0;
    }
    for (unsigned int j = 0; j != group->lNumDrawOrders; ++j)
    {
        SDrawOrderEntry* entry;
        TakeBucket(group, j, entry);
        if (!entry)
            continue;
        BindBucketTexture(entry->m_pPrims->lTextureId, 0, true);
        do
        {
            ZRenderD3DSkinnedMesh* mesh = static_cast<ZRenderD3DSkinnedMesh*>(entry->m_pPrims);
            SDrawOrderEntryData* data = entry->pData;
            ApplyStripState(mesh);
            const float* matrix = data->m;
            SetStripModelView(mesh, data);

            D3DXMATRIX world, projection, worldT, projectionT, transform;
            m_device->GetTransform(D3DTS_WORLD, &world);
            m_device->GetTransform(D3DTS_PROJECTION, &projection);
            D3DXMatrixTranspose(&worldT, &world);
            D3DXMatrixTranspose(&projectionT, &projection);
            D3DXMatrixMultiply(&transform, &projectionT, &worldT);

            const ZRenderD3DPackedWord* range = Skinning::PaletteRanges(base, mesh);
            unsigned int used = 0;
            unsigned int blocks = mesh->m_paletteRangeCount;
            for (unsigned int block = 0; block < blocks; ++block)
            {
                unsigned int length, start;
                Skinning::ReadPaletteRange(range, length, start);
                m_device->SetVertexShaderConstant(Skinning::PaletteBase + used / 4,
                    data->pBoneDest + start, length / 4);
                used += length;
            }

            ZRenderD3DSubmissionLights constants;
            if (m_enabledFeatures & RenderFeature::Lighting)
            {
                ZRenderD3DSubmissionLights* lights = data->lights;
                TransformShaderLight(constants, *lights, 0, matrix);
                TransformShaderLight(constants, *lights, 1, matrix);
                TransformShaderLight(constants, *lights, 2, matrix);
                TransformShaderLight(constants, *lights,
                    ZRenderD3DSubmissionLights::EnvironmentSlot, matrix);
                ScaleShaderColor(constants.back, lights->back);
            }
            else
                memset(&constants, 0, sizeof(constants));
            float fog[4], values[4];
            fog[0] = g_renderState.fogEnd;
            fog[1] = 1.0f / (g_renderState.fogEnd - g_renderState.fogStart);
            values[0] = 1;
            values[1] = -1;
            values[2] = 256;
            values[3] = 0;
            fog[2] = 0;
            fog[3] = 0;
            m_device->SetVertexShaderConstant(0, &transform, 4);
            m_device->SetVertexShaderConstant(4, &worldT, 3);
            m_device->SetVertexShaderConstant(7, values, 1);
            m_device->SetVertexShaderConstant(Skinning::LightBase, &constants,
                ZRenderD3DSubmissionLights::ConstantCount);
            m_device->SetVertexShaderConstant(Skinning::Fog, fog, 1);

            ZDrawEntry* draw = 0;
            if (data->lDrawId)
                draw = m_cache->GetDrawEntry(data->lDrawId);
            ZRenderD3DSharedRanges* shared = draw->shared;
            if (shared)
            {
                BindStream(0, m_shaderVertices->m_buffer, sizeof(ZRenderD3DSkinnedVertex));
                unsigned int vertexCount = mesh->lNrEntries;
                unsigned int vertexStart = shared->starts[mesh->lSubPrimNr];
                BindIndices(m_dynamicIndices->m_buffer, vertexStart);
                DrawBoneStrips(base, mesh, 0, vertexCount);
            }
            entry = entry->pNext;
        } while (entry);
    }
    m_device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
    m_device->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
}

void ZRenderD3DResource::FlushLitBones(SDrawOrderList* group)
{
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    BindStream(0, m_dynamicVertices->m_buffer, sizeof(ZRenderD3DMeshVertex));
    SetCachedVertexShader(ZRenderD3DMeshVertex::FVF);
    BindIndices(m_dynamicIndices->m_buffer, 0);
    SetSubmissionLighting(false, 0, true);
    for (unsigned int i = 0; i != group->lNumDrawOrders; ++i)
    {
        SDrawOrderEntry* entry;
        TakeBucket(group, i, entry);
        if (!entry)
            continue;
        BindBucketTexture(i, 0, true);
        do
        {
            ZRenderD3DSkinnedMesh* mesh = static_cast<ZRenderD3DSkinnedMesh*>(entry->m_pPrims);
            SDrawOrderEntryData* data = entry->pData;
            ApplyStripState(mesh);
            SetStripModelView(mesh, data);

            ZRenderD3DObjectLight lights[ZRenderD3DObjectLight::MaxLights];
            unsigned int lightCount = PrepareObjectLights(lights, data);
            float palette[Skinning::PaletteFloats];
            Skinning::PackPalette(palette, base, mesh, data->pBoneDest);

            unsigned int remaining = mesh->lNrEntries;
            const ZRenderD3DSkinnedVertex* vertices = mesh->SkinnedVertices(base);
            unsigned int vertexStart;
            ZRenderD3DMeshVertex* dest = static_cast<ZRenderD3DMeshVertex*>(
                LockDynamicBuffer(m_dynamicVertices, remaining, vertexStart, sizeof(ZRenderD3DMeshVertex)));
            while (remaining)
            {
                // Binding the count by reference preserves x87 scheduling in SkinVertices.
                const unsigned int& n = remaining > LightingBatchSize ? LightingBatchSize : remaining;
                remaining -= n;
                Skinning::SkinVertices(g_skinnedVertices, vertices, palette, n, false);
                LightVertices(dest, g_skinnedVertices, n, lights, lightCount, mesh->lDrawMode);
                // VC6 keeps the batch size in EBX with the input advanced first.
                vertices += n;
                dest += n;
            }
            m_dynamicVertices->Unlock();
            remaining = mesh->lNrEntries;
            DrawBoneStrips(base, mesh, vertexStart, remaining);
            entry = entry->pNext;
        } while (entry);
    }
}
