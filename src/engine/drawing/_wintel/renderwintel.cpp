#define REH2_RENDER_WINTEL_CPP
#include "engine/system/module_delete.h"
#include "engine/timetype_math.inl"
#include "engine/drawing/_d3d/RenderD3DException.h"
#include "engine/drawing/_d3d/RenderD3DSceneProjection.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/consolecommand.h"
#include "renderwintel.h"
#include "renderwinteldll.h"
#include "engine/drawing/_wintel/zcollisionwintel.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/_d3d/RenderD3DSkinning.h"
#include "engine/drawing/_d3d/RenderD3DMeshVertex.h"
#include "engine/drawing/_d3d/RenderD3DDrawMode.h"
#include "engine/drawing/_d3d/RenderD3DText.inl"
#include "engine/drawing/_d3d/RenderD3DSpriteQuad.h"
#include "engine/drawing/spritearray.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/_wintel/scankey.h"
#include "engine/system/_wintel/sysinterfacewintel.h"
#include "engine/system/sysfile.h"
#include "engine/system/uprintf.h"
#include "engine/zstdlib/console.h"
#include "engine/zstdlib/reftab.h"
#include <windows.h>
#include <windowsx.h>
#include <stdio.h>
#include <string.h>
#include <new>

extern float g_renderFog;

// The two DrawSpriteQuads paths reuse this storage with different strides.
static union
{
    ZRenderD3DScaledSprite scaled[SpriteBatchSize];
    ZRenderD3DSpriteQuad quads[SpriteBatchSize];
} g_spriteBuffer;

// Provisional extent up to the first clipping workspace.
char g_windowClassName[512] = {0};

ZRenderD3DResourceParent::BoneTransformBuffer g_clipBoneTransforms = {0};

// The two clipping buffers have the same provisional byte capacity.
// Positions advance by three floats and strip entries by four.
float g_clipStrip[8192][4] = {0};
float g_clipPositions[sizeof(g_clipStrip) / sizeof(float)] = {0};

// Drawing setup writes the atlas coordinates and text drawing reads them.
float g_fontCoordinates[256][2] = {0};

#include "engine/drawing/_d3d/RenderD3DFogDefaults.h"

static ZRenderD3DResourceParent* g_pWindowDispatcher = 0;
static int g_windowClassSelected = 0;

// Both earlier Windows renderers put these PN triangle functions immediately
// before window class selection. Their names and vertex typedef are provisional.
typedef ZRenderD3DMeshVertex PNVertex;

void __fastcall BuildControlPoints(float* output, unsigned int stride, const PNVertex* a,
    const PNVertex* b, const PNVertex* c)
{
#include "RenderWintelPNControls.inl"

    // The stride counts floats. Write the triangular rows in decreasing order.
    vcpy(output, b300);
    vcpy(output += stride, b210);
    vcpy(output += stride, b201);
    vcpy(output += stride, b120);
    vcpy(output += stride, b111);
    vcpy(output += stride, b102);
    vcpy(output += stride, b030);
    vcpy(output += stride, b021);
    vcpy(output += stride, b012);
    vcpy(output += stride, b003);
}

void __fastcall TessellateTriangle(PNVertex* output, const PNVertex* a, const PNVertex* b,
    const PNVertex* c, unsigned int segments)
{
#include "RenderWintelPNControls.inl"

    V3 n200, n020, n002, n110, n011, n101;
    vcpy(n200, na);
    vcpy(n020, nb);
    vcpy(n002, nc);

    // Reflect the normal sum across the plane perpendicular to each edge.
    V3 p2p1, p3p2, p1p3, N1N2, N2N3, N3N1;
    vsub(p2p1, pb, pa);
    vsub(p3p2, pc, pb);
    vsub(p1p3, pa, pc);
    vadd(N1N2, na, nb);
    vadd(N2N3, nb, nc);
    vadd(N3N1, nc, na);
    const float fab = 2.0f * vdot(p2p1, N1N2) / vlen2(p2p1);
    const float fbc = 2.0f * vdot(p3p2, N2N3) / vlen2(p3p2);
    const float fca = 2.0f * vdot(p1p3, N3N1) / vlen2(p1p3);
    vaddscalar(n110, N1N2, p2p1, -fab);
    vnorm(n110);
    vaddscalar(n011, N2N3, p3p2, -fbc);
    vnorm(n011);
    vaddscalar(n101, N3N1, p1p3, -fca);
    vnorm(n101);

    // Each row has one fewer sample, including the final single corner.
    const float stepU = 1.0f / segments;
    const float stepV = 1.0f / segments;
    unsigned int count = 0;
    float u = 0.0f;
    for (unsigned int i = 0; i < segments + 1; ++i, u += stepU)
    {
        float v = 0.0f;
        for (unsigned int j = i; j < segments + 1; ++j, v += stepV)
        {
            const float w = 1.0f - u - v;
            V3 pos, n;
            vscalar(pos, b300, w * w * w);
            vaddscalar(pos, b030, u * u * u);
            vaddscalar(pos, b003, v * v * v);
            vaddscalar(pos, b210, w * w * u * 3);
            vaddscalar(pos, b120, w * u * u * 3);
            vaddscalar(pos, b201, w * w * v * 3);
            vaddscalar(pos, b021, v * u * u * 3);
            vaddscalar(pos, b102, w * v * v * 3);
            vaddscalar(pos, b012, v * v * u * 3);
            vaddscalar(pos, b111, w * v * u * 6);

            vcpy(output[count].position, pos);

            vscalar(n, n200, w * w);
            vaddscalar(n, n020, u * u);
            vaddscalar(n, n002, v * v);
            vaddscalar(n, n110, w * u);
            vaddscalar(n, n011, v * u);
            vaddscalar(n, n101, w * v);
            vnorm(output[count].normal, n);

            output[count].uv[0] = u * b->uv[0] + w * a->uv[0] + v * c->uv[0];
            output[count].uv[1] = u * b->uv[1] + w * a->uv[1] + v * c->uv[1];
            output[count].color = a->color;
            ++count;
        }
    }
}

void __fastcall SelectWindowClass(HINSTANCE instance)
{
    WNDCLASSEXA info;
    info.cbSize = sizeof(info);
    if (!g_windowClassSelected)
    {
        g_windowClassSelected = 1;
        int index = 0;
        do
        {
            g_windowClassName[index] = "ZRenderWintelDEFAULT000"[index];
        } while ("ZRenderWintelDEFAULT000"[index++]);
        for (int candidate = 0; candidate != 1000; ++candidate)
        {
            sprintf(g_windowClassName + 12, "%3d", candidate);
            if (!GetClassInfoExA(instance, g_windowClassName, &info))
                return;
        }
    }
}

void __fastcall WriteJpeg(const char* filename, unsigned char* pixels, int width, int height)
{
    typedef int (__fastcall *WriteJPEGToMemoryRGB)(int, int, unsigned char*, int, unsigned char*, int);
    HMODULE module = LoadLibraryA("JpegDll.dll");
    if (!module)
    {
        REH2_UPRINTF("Need jpegdll.dll to save jpeg screendumps");
        return;
    }
    WriteJPEGToMemoryRGB encode = reinterpret_cast<WriteJPEGToMemoryRGB>(
        GetProcAddress(module, "@WriteJPEGToMemoryRGB@24"));
    if (!encode)
    {
        REH2_UPRINTF("jpegdll.dll is not the correct version.");
        return;
    }

    int size = width * height * 3;
    unsigned char* rgb = new unsigned char[size];
    unsigned char* dest = rgb;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
        {
            *dest++ = pixels[2];
            *dest++ = pixels[1];
            *dest++ = pixels[0];
            pixels += 4;
        }

    unsigned char* jpeg = new unsigned char[size];
    int written = encode(width, height, rgb, 75, jpeg, size);
    void* file = g_pSysFile->Create(filename);
    int writeResult = g_pSysFile->WriteTo(file, jpeg, written);
    g_pSysFile->Close(file);
    REH2_UPRINTF("FileSize = %d", writeResult);
    delete[] jpeg;
    delete[] rgb;
}

// The release position of the folded screenshot hook is provisional.
void ZRenderD3DResourceParent::DumpCubeMap(const char*) {}

// The OpenGL fullscreen retry uses the same desktop query out of line.
static inline int DesktopColorDepth()
{
    HWND desktop = GetDesktopWindow();
    HDC dc = GetDC(desktop);
    int depth = GetDeviceCaps(dc, BITSPIXEL) * GetDeviceCaps(dc, PLANES);
    ReleaseDC(desktop, dc);
    return depth;
}

ZRenderD3DResourceParent::ZRenderD3DResourceParent(HINSTANCE context, HWND parent)
    : ZRenderD3DWindowState(context, parent)
{
    m_parent = 0;
    if (!g_pSysInterface->m_colorBits || !g_pSysInterface->m_fullscreen)
    {
        g_pSysInterface->m_colorBits = DesktopColorDepth();
        if (g_pSysInterface->m_colorBits < 16)
            throw ZExceptionRender("Fatal", "This program requires that the display settings are set to high color or true color.");
    }
    if (g_pSysInterface->m_fullscreen)
    {
        g_pSysInterface->m_windowLeft = 0;
        g_pSysInterface->m_windowTop = 0;
    }
    m_polyLimit = 40000;
    m_drawPlanes = 0;
    m_flag = true;
    m_keepInside = false;
    m_cursor = GetCursor();
    SelectWindowClass(m_context);
    memset(m_frameRates, 0, sizeof(m_frameRates));
    m_nextFrameRate = 0;
    m_fogOverrideCommand = new CConsoleCommandVar("r_fog_near_far_override", 0, &g_renderFogOverride);
    g_pSysInterface->RegisterCommand(m_fogOverrideCommand);
    m_fogNearCommand = new CConsoleCommandVar("r_fog_near", 0, &g_renderFogNear);
    g_pSysInterface->RegisterCommand(m_fogNearCommand);
    m_fogFarCommand = new CConsoleCommandVar("r_fog_far", 0, &g_renderFogFar);
    g_pSysInterface->RegisterCommand(m_fogFarCommand);
}

ZRenderD3DResourceParent::~ZRenderD3DResourceParent()
{
    SetKeepInside(false);
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_fogOverrideCommand);
    delete m_fogOverrideCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_fogNearCommand);
    delete m_fogNearCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_fogFarCommand);
    delete m_fogFarCommand;
}

void ZRenderD3DResourceParent::UpdateShortCuts()
{
    // The February renderers set these while running at 10x and 0.1x.
    // Retail retains only the release paths.
    static bool fastForward = false;
    static bool slowMotion = false;
    unsigned int previous = m_disabledFeatures;
    if (fastForward)
    {
        fastForward = false;
        g_pSysInterface->m_timeMultiplier = 1.0f;
    }
    if (slowMotion)
    {
        slowMotion = false;
        g_pSysInterface->m_timeMultiplier = 1.0f;
    }
    m_disabledFeatures = previous;
}

static inline V3* AddClipTriangle(REFTAB* output, unsigned int flags)
{
    return reinterpret_cast<V3*>(output->Add(flags));
}

void ZRenderD3DResourceParent::ClipTriangleStrip(REFTAB* output, const float* input, int planeCount,
    const float (*vertices)[4], int count, bool markEdges)
{
    V3* previous = 0;
    unsigned int history = 0;
    int before = 0, last = 0, mask = 0;
    const float (*planes)[4] = reinterpret_cast<const float (*)[4]>(input);
    for (int i = 0; i < count; ++i)
    {
        for (int j = 0; j < planeCount; ++j)
        {
            bool outside = vdot(planes[j], vertices[i]) + planes[j][3] > 0.0f;
            mask |= outside << j;
        }

        // One bit per vertex. A set bit means the vertex passed every plane.
        unsigned int prior = history;
        history = (mask == 0) | ((history & 3) << 1);
        if (history == 7)
        {
            if (prior < history)
            {
                // A new run starting on an odd index needs reversed winding.
                if ((i & 1) == 1)
                    history = 3;
                else
                {
                    previous = AddClipTriangle(output, 0);
                    vcpy(previous[0], vertices[i - 2]);
                    vcpy(previous[1], vertices[i - 1]);
                }
            }
            else
            {
                V3* next = AddClipTriangle(output, 0);
                vcpy(next[0], previous[1]);
                vcpy(next[1], previous[2]);
                previous = next;
            }
            if (history == 7)
                vcpy(previous[2], vertices[i]);
        }

        if (history != 7 && i >= 2 && !(mask & last & before))
        {
            float triangle[3][3];
            int b = i - 1, c = i;
            if ((i & 1) == 1)
            {
                c = i - 1;
                b = i;
            }
            vcpy(triangle[0], vertices[i - 2]);
            vcpy(triangle[1], vertices[b]);
            vcpy(triangle[2], vertices[c]);
            ClipTriangle(output, input, planeCount, triangle, triangle, markEdges);
        }
        before = last;
        last = mask;
        mask = 0;
    }
}

void ZRenderD3DResourceParent::ClipTriangle(REFTAB* output, const float* plane, int planeCount,
    const float (*triangle)[3], const float (*original)[3], bool markEdges)
{
    unsigned int mask = 0;
    int outside = 0;
    while (!outside)
    {
        if (planeCount <= 0)
            break;
        for (int i = 0; i < 3; ++i)
        {
            const float* p = triangle[i];
            float side = vdot(plane, p) + plane[3];
            if (side > 0.0f)
            {
                ++outside;
                mask |= 1 << i;
            }
        }
        plane += 4;
        --planeCount;
    }
    if (outside == 3)
        return;

    if (!outside && planeCount <= 0)
    {
        unsigned int flags = 0;
        if (markEdges)
        {
            // Mark edges whose endpoints are not both on the same original edge.
            float cross[3], direction[3];
            unsigned int edges = 0;
            for (int i = 0; i != 3; ++i)
            {
                int next = i + 1;
                if (next == 3)
                    next = 0;
                const float* start = triangle[i];
                const float* finish = triangle[next];
                for (int j = 0; j != 3; ++j)
                {
                    int end = j + 1;
                    if (end == 3)
                        end = 0;
                    float delta[3];
                    const float* source = original[j];
                    const float* target = original[end];
                    vsub(direction, target, source);
                    vnorm(direction);
                    vsub(delta, source, start);
                    vcross(cross, direction, delta);
                    float distanceSquared = vlen2(cross);
                    if (distanceSquared < 0.01f)
                    {
                        vsub(delta, source, finish);
                        vcross(cross, direction, delta);
                        distanceSquared = vlen2(cross);
                        if (distanceSquared < 0.01f)
                        {
                            edges |= 1 << i;
                            break;
                        }
                    }
                }
            }
            flags = (edges ^ 7) << 16;
        }
        V3* result = AddClipTriangle(output, flags | 1);
        vcpy(result[0], triangle[0]);
        vcpy(result[1], triangle[1]);
        vcpy(result[2], triangle[2]);
    }
    else
    {
        float ab[3], ac[3];
        plane -= 4;
        const float* a = triangle[0];
        const float* b = triangle[1];
        const float* c = triangle[2];
        // Rotate the winding so that A is alone on one side of the plane.
        bool second = !(mask & 2);
        bool third = !(mask & 4);
        bool invert = outside == 1;
        if (invert)
        {
            second = !second;
            third = !third;
        }
        if (second)
        {
            const float* temp = a;
            a = b;
            b = c;
            c = temp;
        }
        else if (third)
        {
            const float* temp = a;
            a = c;
            c = b;
            b = temp;
        }

        const float* normal = plane;
        float distance = vdot(normal, a) + plane[3];
        distance = -distance;
        vsub(ab, b, a);
        vsub(ac, c, a);
        float db = vdot(ab, normal);
        float dc = vdot(ac, normal);
        if (fast_fabs(db) < 1.0f / 8192.0f || fast_fabs(dc) < 1.0f / 8192.0f)
            return;
        float firstFraction = distance / db;
        float secondFraction = distance / dc;
        // The remaining planes clip either a triangle or a triangulated quad.
        plane += 4;
        float first[3][3];
        if (outside == 2)
        {
            vcpy(first[0], a);
            vaddscalar(first[1], a, ab, firstFraction);
            vaddscalar(first[2], a, ac, secondFraction);
            ClipTriangle(output, plane, planeCount, first, original, markEdges);
        }
        else
        {
            float secondTriangle[3][3];
            vaddscalar(first[0], a, ac, secondFraction);
            vaddscalar(first[1], a, ab, firstFraction);
            vcpy(first[2], c);
            vcpy(secondTriangle[0], first[1]);
            vcpy(secondTriangle[1], b);
            vcpy(secondTriangle[2], c);
            ClipTriangle(output, plane, planeCount, first, original, markEdges);
            ClipTriangle(output, plane, planeCount, secondTriangle, original, markEdges);
        }
    }
}

// Both February DLLs put this default after ClipTriangle.
void ZRenderD3DResourceParent::DrawTriangleEdges(const float (*)[3], unsigned int) {}

void ZRenderD3DResourceParent::InitSelectUpdate(REFTAB* output, unsigned int count,
    float* planes, ZCAMERA* camera)
{
    m_drawPlanes = new DrawPlanes;
    m_drawPlanes->count = count;
    m_drawPlanes->planes = new float[count * 4];
    m_drawPlanes->camera = camera;
    m_drawPlanes->output = output;
    for (unsigned int i = 0; i != count * 4; ++i)
        m_drawPlanes->planes[i] = -planes[i];
}

void ZRenderD3DResourceParent::CloseSelectUpdate()
{
    delete[] m_drawPlanes->planes;
    delete m_drawPlanes;
    m_drawPlanes = 0;
}

void ZRenderD3DResourceParent::FlushPrims()
{
    ZRender::FlushPrims();
}

#include "engine/drawing/_d3d/RenderD3DFrameRecord.inl"

#include "engine/drawing/_d3d/RenderD3DSkinning.inl"

inline void ZRenderD3DResourceParent::SelectPrim(unsigned int handle, const float* axes,
    const float* position, ZBoneModifyBase* factory)
{
    GetClippedPrimTriangles(m_drawPlanes->output, m_drawPlanes->count, m_drawPlanes->planes,
        handle, axes, position,
        m_drawPlanes->camera, factory);
}

void ZRenderD3DResourceParent::DrawPrim(unsigned int handle, const float* axes,
    const float* position)
{
    if (m_drawPlanes)
        SelectPrim(handle, axes, position, 0);
    else
        ZRender::DrawPrim(handle, axes, position);
}

void ZRenderD3DResourceParent::DrawPrim(unsigned int handle, const float* axes,
    const float* position, const float* center, float radius)
{
    if (m_drawPlanes)
        SelectPrim(handle, axes, position, 0);
    else
        ZRender::DrawPrim(handle, axes, position, center, radius);
}

void ZRenderD3DResourceParent::DrawBaseGeomBones(ZBaseGeom* descriptor, const float* axes,
    const float* position, ZBoneModifyBase* factory)
{
    if (m_drawPlanes)
        SelectPrim(descriptor->Prim(), axes, position, factory);
    else
        ZRender::DrawBaseGeomBones(descriptor, axes, position, factory);
}

void ZRenderD3DResourceParent::DrawBaseGeom(ZBaseGeom* descriptor, const float* axes,
    const float* position)
{
    if (m_drawPlanes)
        SelectPrim(descriptor->Prim(), axes, position, 0);
    else
        ZRender::DrawBaseGeom(descriptor, axes, position);
}

void ZRenderD3DResourceParent::BeginCamera(const ZCAMERA* camera, unsigned int mode)
{
    ZRenderD3DWindowState::BeginCamera(camera, mode);
    ResetState();
    unsigned int color = camera->m_backColor;
    if (color == 1)
        color = 0;
    float viewport[4];
    camera->GetViewport(viewport);
    SetViewport(viewport[0] * GetSizeX(), viewport[1] * GetSizeY(),
        viewport[2] * GetSizeX(), viewport[3] * GetSizeY());
    if (!(camera->m_flags & ZCAMERA::SkipClear))
    {
        if (m_backupPixels)
        {
            SetDepthWrite(false);
            SetDepthTest(false);
            RestoreBackupBuffer();
            SetDepthWrite(true);
            SetDepthTest(true);
        }
        else
        {
            switch (camera->m_clearMode)
            {
            case ZCAMERA::ClearScene:
                if (!(m_renderFlags & 1))
                    ClearViewport(3, color);
                break;
            case ZCAMERA::ClearLetterbox:
                {
                    unsigned int rect[4];
                    rect[0] = viewport[0] * GetSizeX();
                    rect[1] = viewport[1] * GetSizeY();
                    rect[2] = viewport[2] * GetSizeX();
                    rect[3] = viewport[3] * GetSizeY();
                    if (color)
                    {
                        // Round the viewport to pixels before clearing the top and bottom bars.
                        float top = rect[1];
                        float bottom = GetSizeY() - rect[3] - rect[1];
                        SetViewport(0, 0, GetSizeX(), top);
                        ClearViewport(3, 0);
                        SetViewport(0, GetSizeY() - bottom, GetSizeX(), bottom);
                        ClearViewport(3, 0);
                        SetViewport(rect[0], rect[1], rect[2], rect[3]);
                        ClearViewport(3, color);
                    }
                    else
                    {
                        SetViewport(0, 0, GetSizeX(), GetSizeY());
                        ClearViewport(3, 0);
                        SetViewport(rect[0], rect[1], rect[2], rect[3]);
                    }
                }
                break;
            case ZCAMERA::PreserveColor:
                ClearViewport(2, 0);
                break;
            default:
                ClearViewport(3, 0);
                break;
            }
        }
    }

    float farZ = camera->m_viewDistance;
    float cameraAspect = camera->GetViewAspect();
    float inverseAspect = 1.0f / ScreenAspectXY();
    float scale = PixelAspectXY();
    if (!(camera->m_flags & ZCAMERA::Orthographic))
    {
        SetPerspective(this, camera, farZ, cameraAspect, scale, inverseAspect);
    }
    else
    {
        float width = 1.0f / (camera->m_projection[0] * 2.0f);
        float height = inverseAspect / (inverseAspect * camera->m_projection[1] * 2.0f) * cameraAspect;
        SetProjection(-width, width, -height, height, camera->m_nearDistance, farZ * 2.0f, true);
    }
    if (g_renderFog == 0.0f || (camera->m_flags & ZCAMERA::DisableFog))
        SetFogEnabled(false);
    if (camera->m_flags & ZCAMERA::DisableLighting)
        m_cameraDisabledFeatures |= RenderFeature::Lighting;
    else
        m_cameraDisabledFeatures &= ~RenderFeature::Lighting;
    if (camera->m_flags & ZCAMERA::DisableTextures)
        m_cameraDisabledFeatures |= RenderFeature::Textures;
    else
        m_cameraDisabledFeatures &= ~RenderFeature::Textures;
    float start = camera->m_fog[0] * camera->m_viewDistance;
    float end = camera->m_fog[1] * camera->m_viewDistance;
    if (g_renderFogOverride != 0.0f)
    {
        start = g_renderFogNear * camera->m_viewDistance;
        end = g_renderFogFar * camera->m_viewDistance;
    }
    if (end == 0.0f)
        end = camera->m_viewDistance;
    SetFog(start, end, color);
}

#include "engine/zstdlib/trigonometry_tan.inl"

void ZRenderD3DResourceParent::EndCamera()
{
    ZRenderD3DWindowState::EndCamera();
}

static inline float* ClipPosition(unsigned int index)
{
    return g_clipPositions + index * 3;
}

static inline void AppendClipVertex(unsigned int& n, unsigned int index)
{
    vcpy(g_clipStrip[n], ClipPosition(index));
    ++n;
}

void ZRenderD3DResourceParent::GetClippedPrimTriangles(REFTAB* output, unsigned int count, float* planes,
    unsigned int handle, const float* axes, const float* position, ZCAMERA*, ZBoneModifyBase*)
{
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    if (!base)
        return;

    unsigned int first = handle;
    while (handle)
    {
        ZRenderD3DSkinnedMesh* mesh = reinterpret_cast<ZRenderD3DSkinnedMesh*>(base + handle);
        if (mesh->lType != SPrimHeader::Strip && mesh->lType != SPrimHeader::LineStrip && mesh->lType != SPrimHeader::Bones)
        {
            handle = mesh->lNextPrim;
            continue;
        }

        bool markEdges = false;
        if (m_markClipEdges)
            markEdges = true;

        if (mesh->lType == SPrimHeader::Bones)
        {
            float offset[3];
            float matrix[9];
            const ZBone* bones = g_pSysInterface->m_renderer->m_frame->GetGlobalPrimBones(first);
            const ZBone* bind = reinterpret_cast<const ZBone*>(base + mesh->m_globalBones);
            BoneTransform* transform = g_clipBoneTransforms;
            for (unsigned int i = 0; i != mesh->m_boneCount; ++bones, ++bind, ++transform, ++i)
            {
                REH2_BUILD_BONE_TRANSFORM(*transform, bones, bind, offset, matrix);
            }

            float palette[Skinning::PaletteFloats];
            Skinning::PackPalette(palette, base, mesh, &g_clipBoneTransforms[0][0]);

            unsigned int numVertices = mesh->lNrEntries;
            const ZRenderD3DSkinnedVertex* vertices = mesh->SkinnedVertices(base);
            const ZRenderD3DSkinnedVertex::Weights* weights = &vertices->weight;
            for (unsigned int v = 0; v < numVertices; ++v)
            {
                float point[4] = { 0, 0, 0, 0 };
                for (unsigned int j = 0; j < ZRenderD3DSkinnedVertex::MaxInfluences; ++j)
                {
                    float weight = ZRenderD3DSkinnedVertex::BlendWeight(vertices, weights, v, j);
                    if (weight == 0.0f)
                        break;
                    const float* m = ZRenderD3DSkinnedVertex::BlendTransform(vertices, v, j, palette);
                    float x = vertices[v].position[0], y = vertices[v].position[1], z = vertices[v].position[2];
                    point[0] += (z * m[2] + y * m[1] + x * m[0] + m[3]) * weight;
                    point[1] += (z * m[6] + y * m[5] + x * m[4] + m[7]) * weight;
                    point[2] += (z * m[10] + y * m[9] + x * m[8] + m[11]) * weight;
                }
                vmmul(point, axes);
                vadd(point, position);
                vcpy(ClipPosition(v), point);
            }
        }
        else
        {
            const ZRenderD3DMeshVertex* vertices = mesh->Vertices(base);
            float* dest = g_clipPositions;
            for (unsigned int v = 0; v != mesh->lNrEntries; dest += 3, ++vertices, ++v)
            {
                vmmul(dest, vertices->position, axes);
                vadd(dest, position);
            }
        }

        const unsigned short* indices = mesh->Indices(base);
        unsigned int lists = *indices++;
        if (mesh->lType == SPrimHeader::Strip)
        {
            for (unsigned int list = 0; list < lists; ++list)
            {
                unsigned int length = *indices++;
                vcpy(g_clipStrip[0], ClipPosition(*indices++));
                unsigned int n = 1;
                for (unsigned int i = 1; i < length; ++i, ++indices)
                {
                    if (indices[0] == indices[-1])
                    {
                        if (n > 2)
                            ClipTriangleStrip(output, planes, count, g_clipStrip, n, markEdges);
                        n = 0;
                    }
                    AppendClipVertex(n, *indices);
                }
                if (n > 2)
                    ClipTriangleStrip(output, planes, count, g_clipStrip, n, markEdges);
            }
        }
        else
        {
            for (unsigned int list = 0; list < lists; ++list)
            {
                unsigned int length = *indices++;
                vcpy(g_clipStrip[0], ClipPosition(*indices++));
                unsigned int n = 1;
                for (unsigned int i = 1; i < length; ++i, ++indices)
                {
                    AppendClipVertex(n, *indices);
                    AppendClipVertex(n, *indices);
                }
                ClipTriangleStrip(output, planes, count, g_clipStrip, n, markEdges);
            }
        }
        handle = mesh->lNextPrim;
    }
}

// Set bDoubleClick when the previous tap was less than a quarter second ago.
static __forceinline void RecordPress(int key, int scan, bool mouse)
{
    TIMETYPE previous = TIMETYPE::FromSeconds(g_pSysInterface->m_keys[key].dKeyLastTappedTime);
    if (g_pSysInterface->m_frameTime.secs - previous.secs < 256)
    {
        g_pSysInterface->m_keys[key].flags.bDoubleClick = true;
        if (mouse || !g_pSysInterface->m_useDirectInputKeyboard)
            g_pSysInterface->m_scanKeys[scan].flags.bDoubleClick = true;
    }
    else
    {
        g_pSysInterface->m_keys[key].flags.bDoubleClick = false;
        if (mouse || !g_pSysInterface->m_useDirectInputKeyboard)
            g_pSysInterface->m_scanKeys[scan].flags.bDoubleClick = false;
    }
    g_pSysInterface->m_keys[key].dKeyLastTappedTime = AsSeconds(g_pSysInterface->m_frameTime);
    if (mouse || !g_pSysInterface->m_useDirectInputKeyboard)
        g_pSysInterface->m_scanKeys[scan].dKeyLastTappedTime = AsSeconds(g_pSysInterface->m_frameTime);
}

void ZRenderD3DResourceParent::MiddleButtonDown(int buttons, int x, int y)
{
    MouseMove(buttons, x, y);
    SetMouseButtonDown(VK_MBUTTON, MiddleButtonScan);
}

void ZRenderD3DResourceParent::MiddleButtonUp(int buttons, int x, int y)
{
    MouseMove(buttons, x, y);
    SetMouseButtonUp(VK_MBUTTON, MiddleButtonScan);
    if (m_parent)
    {
        ReleaseCaptureState();
        m_renderFlags |= 0x2000000;
        Update();
        m_renderFlags &= ~0x2000000;
    }
    m_buttonQuery = false;
}

void ZRenderD3DResourceParent::LeftButtonDown(int buttons, int x, int y)
{
    MouseMove(buttons, x, y);
    SetMouseButtonDown(VK_LBUTTON, LeftButtonScan);
}

void ZRenderD3DResourceParent::LeftButtonUp(int buttons, int x, int y)
{
    MouseMove(buttons, x, y);
    SetMouseButtonUp(VK_LBUTTON, LeftButtonScan);
    if (m_parent)
    {
        ReleaseCaptureState();
        Update();
    }
    ClearMouseDoubleClick();
    m_buttonQuery = false;
}

void ZRenderD3DResourceParent::LeftButtonDoubleClick(int buttons, int x, int y)
{
    MouseMove(buttons, x, y);
    g_pSysInterface->m_keys[VK_LBUTTON].flags.bKeyDown = true;
    g_pSysInterface->m_keys[DoubleClickKey].flags.bKeyDown = true;
    g_pSysInterface->m_scanKeys[LeftButtonScan].flags.bKeyDown = true;
    g_pSysInterface->m_scanKeys[DoubleClickScan].flags.bKeyDown = true;
}

void ZRenderD3DResourceParent::RightButtonDown(int buttons, int x, int y)
{
    MouseMove(buttons, x, y);
    SetMouseButtonDown(VK_RBUTTON, RightButtonScan);
    RecordPress(VK_RBUTTON, RightButtonScan, true);
}

void ZRenderD3DResourceParent::RightButtonUp(int buttons, int x, int y)
{
    SetMouseButtonUp(VK_RBUTTON, RightButtonScan);
}

void ZRenderD3DResourceParent::KeyDown(int key, int flags)
{
    CConsole* console = g_pSysInterface->GetConsole();
    if (m_parent)
        return;
    if (console)
    {
        if ((flags & 0xff0000) == 0x290000 && !(flags & 0x40000000))
        {
            m_toggleConsole = true;
            return;
        }
        if (console->IsActive())
        {
            console->KeyDown(key, flags);
            return;
        }
    }
    if (key >= 256)
        return;
    key &= 255;
    if (key == VK_LBUTTON)
        return;
    int scan = (flags >> 16) & 511;
    g_pSysInterface->m_keys[key].flags.bKeyDown = true;
    if (!g_pSysInterface->m_useDirectInputKeyboard)
        g_pSysInterface->m_scanKeys[scan].flags.bKeyDown = true;
    if (flags & 0x40000000)
        return;
    g_pSysInterface->m_keys[key].flags.bKeyDownTap = true;
    if (!g_pSysInterface->m_useDirectInputKeyboard)
    {
        SetScanKeyTap(scan);
    }
    RecordPress(key, scan, false);
}

void ZRenderD3DResourceParent::KeyUp(int key, int flags)
{
    CConsole* console = g_pSysInterface->GetConsole();
    if (console && console->IsActive())
    {
        console->KeyUp(key, flags);
        return;
    }
    if (key < 256)
    {
        int scan = (flags >> 16) & 511;
        g_pSysInterface->m_keys[key & 255].flags.bKeyDown = false;
        if (!g_pSysInterface->m_useDirectInputKeyboard)
            g_pSysInterface->m_scanKeys[scan].flags.bKeyDown = false;
    }
}

void ZRenderD3DResourceParent::Character(int key, int flags)
{
    if (m_toggleConsole)
        return;
    CConsole* console = g_pSysInterface->GetConsole();
    if (console && console->IsActive())
        console->Character(key, flags);
}

void ZRenderD3DResourceParent::MouseMove(int buttons, int x, int y)
{
    m_previousMouseScreenX = m_mouseScreenX;
    m_previousMouseScreenY = m_mouseScreenY;
    float width = static_cast<float>(GetSizeX());
    float height = static_cast<float>(GetSizeY());
    POINT point = { x, y };
    ClientToScreen(m_window, &point);
    m_mouseScreenX = point.x;
    m_mouseScreenY = point.y;
    if (m_keepInside)
    {
        RECT rect;
        GetClientRect(m_window, &rect);
        ClientToScreen(m_window, reinterpret_cast<POINT*>(&rect));
        POINT center = { static_cast<int>(width * 0.5f), static_cast<int>(height * 0.5f) };
        POINT delta = { x - center.x, y - center.y };
        if (delta.x || delta.y)
        {
            if (!GetEditCursor())
            {
                g_pSysInterface->m_mousePosition[0] += delta.x;
                g_pSysInterface->m_mousePosition[1] += delta.y;
            }
            SetCursorPos(rect.left + center.x, rect.top + center.y);
            m_cursorX += delta.x / width;
            m_cursorY += delta.y / height;
            if (m_cursorX > 0.5f)
                m_cursorX = 0.5f;
            if (m_cursorY > 0.5f)
                m_cursorY = 0.5f;
            if (m_cursorX < -0.5f)
                m_cursorX = -0.5f;
            if (m_cursorY < -0.5f)
                m_cursorY = -0.5f;
        }
    }
}

void InitInputKeyMap()
{
    g_pSysInterface->InitKeyMap();
}

void ZRenderD3DResourceParent::RestoreFocus()
{
    InitInputKeyMap();
    SetFocus(m_window);
    SetKeepInside(true);
    SetCursor(0);
    if (m_initialized)
        SetGamma(g_pSysInterface->m_renderer->m_gammaValue);
}

void ZRenderD3DResourceParent::RestoreCursor()
{
    SetKeepInside(false);
    SetCursor(m_cursor);
}

void ZRenderD3DResourceParent::MouseWheel(int delta)
{
    g_pSysInterface->m_mousePosition[2] += static_cast<short>(delta);
    if (m_parent)
    {
        CaptureInput();
        ReleaseCaptureState();
        Update();
    }
}

int ZRenderD3DResourceParent::OnSetCursor()
{
    return 1;
}

LRESULT CALLBACK ZRenderD3DResourceParent::WindowProc(
    HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    ZRenderD3DResourceParent* owner = reinterpret_cast<ZRenderD3DResourceParent*>(
        GetWindowLongA(window, GWL_USERDATA));
    if (!owner)
        owner = g_pWindowDispatcher;
    if (!owner)
        return 0;
    owner->m_window = window;
    return owner->Dispatch(message, wparam, lparam);
}

inline bool ZRenderD3DResourceParent::AcceptMouseButton() const
{
    return !g_pSysInterface->m_useDirectInputMouse && !m_inputBlocked;
}

LRESULT ZRenderD3DResourceParent::Dispatch(UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message)
    {
    case WM_CREATE:
        OnCreate(lparam);
        break;
    case WM_CLOSE:
        OnClose();
        return 0;
    case WM_SETFOCUS:
        RestoreFocus();
        break;
    case WM_KILLFOCUS:
        RestoreCursor();
        break;
    case WM_SIZE:
        OnSize(LOWORD(lparam), HIWORD(lparam));
        break;
    case WM_PAINT:
        OnPaint(m_windowDC);
        break;
    case WM_ACTIVATEAPP:
        if (wparam)
            RestoreFocus();
        else
            RestoreCursor();
        break;
    case WM_SETCURSOR:
        if (OnSetCursor())
            return TRUE;
        break;
    case WM_WINDOWPOSCHANGED:
    {
        // Only a read of the imported pointer survives. The original
        // condition, if any, is unknown.
        ZSysInterface* volatile& current = g_pSysInterface;
        (void)current;
        break;
    }
    case WM_CHAR:
        Character(wparam, lparam);
        break;
    case WM_SYSCOMMAND:
        switch (wparam)
        {
        case SC_SIZE:
        case SC_MOVE:
        case SC_MAXIMIZE:
        case SC_SCREENSAVE:
        case SC_MONITORPOWER:
            if (g_pSysInterface->m_fullscreen)
                return 0;
            break;
        }
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (!m_inputBlocked)
            KeyDown(wparam, lparam);
        break;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (!m_inputBlocked)
            KeyUp(wparam, lparam);
        break;
    case WM_LBUTTONDOWN:
        if (AcceptMouseButton())
            LeftButtonDown(wparam, GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        break;
    case WM_LBUTTONUP:
        if (AcceptMouseButton())
            LeftButtonUp(wparam, GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        break;
    case WM_MOUSEWHEEL:
        if (!m_inputBlocked)
            MouseWheel(HIWORD(wparam));
        break;
    case WM_MBUTTONDOWN:
        if (AcceptMouseButton())
            MiddleButtonDown(wparam, GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        break;
    case WM_MBUTTONUP:
        if (AcceptMouseButton())
            MiddleButtonUp(wparam, GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        break;
    case WM_LBUTTONDBLCLK:
        if (AcceptMouseButton())
            LeftButtonDoubleClick(wparam, GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        break;
    case WM_RBUTTONDOWN:
        if (AcceptMouseButton())
            RightButtonDown(wparam, GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        break;
    case WM_RBUTTONDBLCLK:
        if (AcceptMouseButton())
            RightButtonDown(wparam, GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        break;
    case WM_RBUTTONUP:
        if (AcceptMouseButton())
            RightButtonUp(wparam, GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        break;
    case WM_POWERBROADCAST:
        return BROADCAST_QUERY_DENY;
    // Earlier Windows renderers use 0x7ef for a six-face screenshot.
    case 0x7ef:
        DumpCubeMap(reinterpret_cast<const char*>(wparam));
        break;
    case 0x7ee:
        m_inputBlocked = wparam != 0;
        break;
    case 0x7e3:
        if (!g_pSysInterface || !g_pSysInterface->m_suppressWindowRefresh)
        {
            Update();
            OnPaint(m_windowDC);
        }
        return 0;
    // Explicit destinations in the three compressed VC6 switch tables.
    case WM_DESTROY:
    case WM_NCMOUSEMOVE:
    case WM_MOUSEMOVE:
        goto DefaultProc;
    }
DefaultProc:
    return DefWindowProcA(m_window, message, wparam, lparam);
}

void ZRenderD3DResourceParent::UpdateAndDump(const char* filename)
{
    Update();
    Dump(filename);
}

bool ZRenderD3DResourceParent::CreateRenderWindow(const char* className, const char* title, DWORD style,
    DWORD extended, const RECT* area, HWND parent, unsigned int unused)
{
    RECT rect;
    rect.left = area->left;
    rect.right = area->right;
    rect.top = area->top;
    rect.bottom = area->bottom;
    AdjustWindowRectEx(&rect, style, FALSE, extended);
    if (!className)
    {
        WNDCLASSEXA info;
        if (!GetClassInfoExA(m_context, g_windowClassName, &info))
        {
            info.cbSize = sizeof(info);
            info.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS | CS_OWNDC;
            info.lpfnWndProc = WindowProc;
            info.cbClsExtra = 0;
            info.cbWndExtra = 0;
            info.hInstance = m_context;
            info.hIcon = LoadIconA(0, IDI_APPLICATION);
            info.hCursor = LoadCursorA(0, IDC_ARROW);
            info.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
            info.lpszMenuName = 0;
            info.lpszClassName = g_windowClassName;
            info.hIconSm = 0;
            if (!RegisterClassExA(&info))
                return false;
        }
        className = g_windowClassName;
    }
    g_pWindowDispatcher = this;
    // WindowProc records the HWND during creation, before GWL_USERDATA is set.
    CreateWindowExA(extended, className, title, style, rect.left, rect.top,
        rect.right - rect.left, rect.bottom - rect.top, parent, 0,
        m_context, 0);
    SetWindowLongA(m_window, GWL_USERDATA, reinterpret_cast<LONG>(this));
    g_pWindowDispatcher = 0;
    return true;
}

void ZRenderD3DResourceParent::ShowRenderWindow(int command)
{
    ShowWindow(m_window, command);
}

int g_captureKeys[] = { VK_SHIFT, VK_CONTROL, VK_MENU, 0 };

void ZRenderD3DResourceParent::CaptureInput()
{
    if (m_parent != 0)
    {
        int i = 0;
        int key;
        while ((key = g_captureKeys[i]) != 0)
        {
            int state = GetAsyncKeyState(key);
            if ((state & 0x8000) != 0)
                g_pSysInterface->m_keys[key].flags.bKeyDown = true;
            else
                g_pSysInterface->m_keys[key].flags.bKeyDown = false;
            if ((state & 1) != 0)
                g_pSysInterface->m_keys[key].flags.bKeyDownTap = true;
            ++i;
        }
    }
    SetCapture(m_window);
    m_mouseCaptured = true;
}

void ZRenderD3DResourceParent::ReleaseCaptureState()
{
    ::ReleaseCapture();
    m_mouseCaptured = false;
}

void ZRenderD3DResourceParent::OnCreate(int)
{
    InitializeDevice();
    g_pSysInterface->ResetTime();
}

void ZRenderD3DResourceParent::OnClose()
{
    RestoreCursor();
    if (!g_pSysInterface->m_displaySettingsChanged)
    {
        g_pSysInterface->m_closeRequested = true;
    }
}

void ZRenderD3DResourceParent::GetRenderRect(RECT* result)
{
    RECT rect;
    if (m_parent)
        GetClientRect(m_window, &rect);
    else
        GetWindowRect(m_window, &rect);
    result->left = rect.left;
    result->top = rect.top;
    result->right = rect.right;
    result->bottom = rect.bottom;
}

void ZRenderD3DResourceParent::SetKeepInside(bool enabled)
{
    m_keepInside = enabled;
    if (enabled)
    {
        RECT rectangle;
        GetClientRect(m_window, &rectangle);
        ClientToScreen(m_window, reinterpret_cast<POINT*>(&rectangle.left));
        ClientToScreen(m_window, reinterpret_cast<POINT*>(&rectangle.right));
        ClipCursor(&rectangle);
    }
    else
        ClipCursor(0);
}

bool ZRenderD3DResourceParent::GetKeepInside() const
{
    return m_keepInside;
}

void ZRenderD3DResourceParent::NotifyEditor(float* orientation, float* position, float* view)
{
    struct CameraView
    {
        float orientation[9];
        float position[3];
        float view[3];
    } message;

    mcpy(message.orientation, orientation);
    message.position[0] = position[0];
    message.position[1] = position[1];
    message.position[2] = position[2];
    message.view[0] = view[0];
    message.view[1] = view[1];
    message.view[2] = view[2];
    SendMessageA(GetParent(GetParent(m_parent)),
                 0x7e4, reinterpret_cast<WPARAM>(&message), 0);
}

void ZRenderD3DResourceParent::CheckPixelFormat(HDC dc)
{
    PIXELFORMATDESCRIPTOR descriptor;
    int format = GetPixelFormat(dc);
    DescribePixelFormat(dc, format, sizeof(descriptor), &descriptor);
    if (descriptor.dwFlags & PFD_NEED_PALETTE)
        throw ZExceptionRender("RenderWintel", "Pixel format requires pallette. Not supported by render");
}

void ZRenderD3DResourceParent::ConfigureWindow(const char* title)
{
    int width = GetSystemMetrics(SM_CXFULLSCREEN);
    int height = GetSystemMetrics(SM_CYFULLSCREEN);
    int virtualWidth = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    int virtualHeight = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (virtualWidth > width)
        width = virtualWidth;
    if (virtualHeight > height)
        height = virtualHeight;

    if (g_pSysInterface->m_fullscreen)
    {
        int x = g_pSysInterface->m_displayWidth;
        int y;
        if (x < 512)
        {
            x = 512;
            y = 384;
        }
        else if (x > 512 && x <= 640)
        {
            x = 640;
            y = 480;
        }
        else if (x > 640 && x <= 800)
        {
            x = 800;
            y = 600;
        }
        else if (x > 800 && x <= 1024)
        {
            x = 1024;
            y = 768;
        }
        else if (x > 1024 && x <= 1280)
        {
            x = 1280;
            y = 1024;
        }
        else if (x > 1280 && x <= 1600)
        {
            x = 1600;
            y = 1200;
        }
        else if (x == 512)
        {
            x = 512;
            y = 384;
        }
        else if (x == 640)
        {
            x = 640;
            y = 480;
        }
        else if (x == 800)
        {
            x = 800;
            y = 600;
        }
        else if (x == 1024)
        {
            x = 1024;
            y = 768;
        }
        else if (x == 1280)
        {
            x = 1280;
            y = 1024;
        }
        else if (x == 1600)
        {
            x = 1600;
            y = 1200;
        }
        else
        {
            // Above 1600 the binary takes the height from the title argument
            // slot. VC6 also emits this for an uninitialized local height.
            y = reinterpret_cast<int>(title);
        }
        g_pSysInterface->m_displayWidth = x;
        g_pSysInterface->m_displayHeight = y;
    }
    g_pSysInterface->m_pendingWidth = g_pSysInterface->m_displayWidth;
    g_pSysInterface->m_pendingHeight = g_pSysInterface->m_displayHeight;
    if (g_pSysInterface->m_windowLeft == -1)
    {
        g_pSysInterface->m_windowLeft = width / 2 - g_pSysInterface->m_displayWidth / 2;
        g_pSysInterface->m_windowTop = height / 2 - g_pSysInterface->m_displayHeight / 2;
    }
    // VC6 retains the centered rectangle even though both paths replace it.
    RECT rect;
    rect.left = width / 2 - g_pSysInterface->m_displayWidth / 2;
    rect.top = height / 2 - g_pSysInterface->m_displayHeight / 2;
    rect.right = width / 2 + g_pSysInterface->m_displayWidth / 2;
    rect.bottom = height / 2 + g_pSysInterface->m_displayHeight / 2;

    DWORD style = WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
    DWORD extended = g_pSysInterface->m_fullscreen ? WS_EX_TOPMOST : WS_EX_CLIENTEDGE;
    if (g_pSysInterface->m_fullscreen)
    {
        rect.left = 0;
        rect.top = 0;
        rect.right = g_pSysInterface->m_displayWidth;
        rect.bottom = g_pSysInterface->m_displayHeight;
    }
    else
    {
        rect.left = g_pSysInterface->m_windowLeft;
        rect.right = g_pSysInterface->m_windowLeft + g_pSysInterface->m_displayWidth;
        rect.top = g_pSysInterface->m_windowTop;
        rect.bottom = g_pSysInterface->m_windowTop + g_pSysInterface->m_displayHeight;
    }
    AdjustWindowRectEx(&rect, style, FALSE, extended);
    SetWindowLongA(m_window, GWL_STYLE, style);
    SetWindowLongA(m_window, GWL_EXSTYLE, extended);
    MoveWindow(m_window, rect.left, rect.top,
        rect.right - rect.left, rect.bottom - rect.top, TRUE);
    GetClientRect(m_window, &rect);
    if (g_pSysInterface->m_fullscreen)
        SetSize(g_pSysInterface->m_displayWidth, g_pSysInterface->m_displayHeight);
    else
        SetSize(rect.right - rect.left, rect.bottom - rect.top);
    GetWindowRect(m_window, &rect);
    SetCursorPos((rect.right + rect.left) >> 1, (rect.bottom + rect.top) >> 1);
    SetKeepInside(true);
    SetWindowTextA(m_window, title);
    ShowWindow(m_window, SW_SHOW);
    SetForegroundWindow(m_window);
}

static SDisplayMode g_displayModes[] =
{
    {640, 480, 32, 0},
    {800, 600, 32, 0},
    {1024, 768, 32, 0},
    {1280, 1024, 32, 0},
    {1600, 1200, 32, 0},
    {0, 0, 0, 0}
};

void ZRenderD3DResourceParent::SetRendererName(const char* name)
{
    if (stricmp(static_cast<ZSysInterfaceWin*>(g_pSysInterface)->m_rendererName, name))
    {
        static_cast<ZSysInterfaceWin*>(g_pSysInterface)->m_rendererName = name;
        g_pSysInterface->m_pendingWidth = g_pSysInterface->m_displayWidth;
        g_pSysInterface->m_pendingHeight = g_pSysInterface->m_displayHeight;
        g_pSysInterface->m_displaySettingsChanged = true;
    }
}

const SDisplayMode* ZRenderD3DResourceParent::GetDisplayModes()
{
    return g_displayModes;
}

template<class T>
static inline void StageDisplaySetting(T& pending, T requested, T current)
{
    if (current != requested)
    {
        pending = requested;
        g_pSysInterface->m_displaySettingsChanged = true;
    }
    else
        pending = current;
}

void ZRenderD3DResourceParent::SetDisplayMode(const SDisplayMode* mode)
{
    StageDisplaySetting(g_pSysInterface->m_pendingWidth,
                        mode->width, g_pSysInterface->m_displayWidth);
    StageDisplaySetting(g_pSysInterface->m_pendingHeight,
                        mode->height, g_pSysInterface->m_displayHeight);
    StageDisplaySetting(g_pSysInterface->m_pendingColorBits,
                        mode->colorBits, g_pSysInterface->m_colorBits);
    bool fullscreen = mode->fullscreen != 0;
    StageDisplaySetting(static_cast<ZSysInterfaceWin*>(g_pSysInterface)->m_pendingFullscreen,
                        fullscreen, g_pSysInterface->m_fullscreen);
}

void ZRenderD3DResourceParent::DrawPolyLimitWarning()
{
    float width = static_cast<float>(GetSizeX());
    float height = static_cast<float>(GetSizeY());
    SetViewport(0, 0, width, height);
    SetModelView(0, 0, 0, 0);
    SetProjection(-0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 10.0f, false);
    ApplyMeshRenderState(DrawMode::Blend | DrawMode::DepthAlways | DrawMode::NoDepthWrite |
        DrawMode::TwoSided | DrawMode::NoFog, -1, 0);
    SetLighting(false, 0);
    SetTexture(0);

    unsigned short indices[4];
    ZRenderD3DMeshVertex vertices[4];
    memset(vertices, 0, sizeof(vertices));
    indices[0] = 0;
    indices[1] = 1;
    indices[2] = 2;
    indices[3] = 3;
    unsigned int color = 0x7fff0000;
    g_pSysInterface->m_renderer->m_frame->ColorUTOIU(&vertices[0].color, &color);
    g_pSysInterface->m_renderer->m_frame->ColorUTOIU(&vertices[1].color, &color);
    g_pSysInterface->m_renderer->m_frame->ColorUTOIU(&vertices[2].color, &color);
    g_pSysInterface->m_renderer->m_frame->ColorUTOIU(&vertices[3].color, &color);

    SetOverlayPosition(vertices[0], 0.65f, 0.2f);
    SetOverlayPosition(vertices[1], 0.65f, 0.0f);
    SetOverlayPosition(vertices[2], 0.75f, 0.2f);
    SetOverlayPosition(vertices[3], 0.75f, 0.0f);
    DrawIndexedMesh(MeshPrimitive::TriangleStrip, vertices, 4, indices, 4);

    SetOverlayPosition(vertices[0], 0.6f, 0.8f);
    SetOverlayPosition(vertices[1], 0.65f, 0.4f);
    SetOverlayPosition(vertices[2], 0.8f, 0.8f);
    SetOverlayPosition(vertices[3], 0.75f, 0.4f);
    DrawIndexedMesh(MeshPrimitive::TriangleStrip, vertices, 4, indices, 4);
}

void ZRenderD3DResourceParent::DrawTextLayer(char* text, int columns, int rows)
{
    if (!text)
        return;

    float width, height;
    SetTextViewport(width, height);

    SetModelView(0, 0, 0, 0);
    SetProjection(-0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 1.5f, false);
    SetDepthTest(false);

    DrawTextRows(text, columns, rows, width, height, false);
    SetDepthTest(true);
}

// Interpolate in X along each edge, in Z across each face and finally in Y.
// Both direction endpoints reuse these three scratch vectors.
static __forceinline void InterpolateSprite(float* dest, const float* p, const SSpriteArrayBox* box,
    float* lo, float* hi, float* end)
{
    vscalar(lo, box->vDirectionBot0, p[0]);
    vscalar(end, box->vDirectionBot1, p[0]);
    vadd(lo, box->vCornerBot0);
    vadd(end, box->vCornerBot1);
    vsub(end, lo);
    vscalar(end, p[2]);
    vadd(lo, end);

    vscalar(hi, box->vDirectionTop0, p[0]);
    vscalar(end, box->vDirectionTop1, p[0]);
    vadd(hi, box->vCornerTop0);
    vadd(end, box->vCornerTop1);
    vsub(end, hi);
    vscalar(end, p[2]);
    vadd(hi, end);
    vsub(hi, lo);
    vscalar(hi, p[1]);
    vadd(dest, hi, lo);
}

static __forceinline bool SpriteClipped(const float* const& p, const float* planes, unsigned int count)
{
    for (unsigned int i = 0; i != count; ++i)
    {
        const float* plane = planes + 4 * i;
        if (vdot(p, plane) + plane[3] > 0.0f)
            break;
    }
    return i != count;
}

void ZRenderD3DResourceParent::DrawSpriteBoxes(const float* matrix, const float* position,
    const SSpriteArrayBox** boxes, unsigned int count)
{
    float corners[4][3] = { {-0.5f, -0.5f, 0}, {0.5f, -0.5f, 0}, {0.5f, 0.5f, 0}, {-0.5f, 0.5f, 0} };
    float axes[9];
    vnorm(axes + 6, matrix + 6);
    vnorm(axes + 3, matrix + 3);
    vnorm(axes, matrix);
    for (unsigned int c = 0; c < 4; ++c)
        vmtmul(corners[c], axes);

    float directionScale = 0.0f;
    ZRenderD3DScaledSprite* dest = g_spriteBuffer.scaled;
    unsigned int used = 0;
    const SSpriteClipPlanes* clip = boxes[count - 1]->pSpriteClipPlanes;
    const float* planes = 0;
    unsigned int numPlanes = 0;
    if (clip)
    {
        planes = clip->ClipPlanes;
        numPlanes = clip->lNrClipPlanes;
    }

    // The Windows implementation starts with this color sentinel and tests for a change after each box.
    unsigned int color = 0x12345678;
    for (unsigned int n = 0; n != count; ++n)
    {
        const SSpriteArrayBox* box = boxes[n];
        unsigned int mask = box->lMask1;
        unsigned int spriteCount = box->lNumSprites;
        if (box->fDirectionScale == 0.0f)
        {
            const SSpriteArrayElementBox* sprite = box->BoxSprites();
            for (unsigned int j = 0; j < spriteCount; ++j, ++sprite)
            {
                if ((sprite->lMask1 & mask) != sprite->lMask1)
                    continue;
                float point[3];
                float lo[3], hi[3], end[3];
                vcpy(point, sprite->p);
                InterpolateSprite(dest->p, point, box, lo, hi, end);
                if (SpriteClipped(dest->p, planes, numPlanes))
                    continue;

                dest->fScale = sprite->fScale;
                dest->fULeft = sprite->fULeft;
                dest->fURight = sprite->fURight;
                ++dest;
                if (++used >= SpriteBatchSize)
                {
                    DrawSpriteQuads(g_spriteBuffer.scaled, used, corners, color);
                    dest = g_spriteBuffer.scaled;
                    used = 0;
                }
            }
            if (color != box->lColor)
            {
                color = box->lColor;
                if (used)
                {
                    DrawSpriteQuads(g_spriteBuffer.scaled, used, corners, color);
                    dest = g_spriteBuffer.scaled;
                    used = 0;
                }
            }
        }
        else
        {
            if (directionScale == 0.0f)
                SetModelView(0, 0, 0, 0);
            directionScale = box->fDirectionScale;
            const SSpriteArrayElementBoxDirection* sprite = box->DirectionSprites();
            for (unsigned int j = 0; j < spriteCount; ++j, ++sprite)
            {
                if ((sprite->lMask1 & mask) != sprite->lMask1)
                    continue;
                ZRenderD3DSpriteQuad* quad = reinterpret_cast<ZRenderD3DSpriteQuad*>(dest);
                float point[3], direction[3];
                float lo[3], hi[3], end[3];
                vcpy(point, sprite->p);
                InterpolateSprite(point, point, box, lo, hi, end);

                // The second plane test uses a local point. These references preserve its x87 evaluation order.
                const float& x = point[0];
                const float& y = point[1];
                for (unsigned int t = 0; t != numPlanes; ++t)
                {
                    const float* plane = planes + t * 4;
                    if (x * plane[0] + y * plane[1] + point[2] * plane[2] + plane[3] > 0.0f)
                        break;
                }
                // Keeping the visible case nested gives VC6 the original scratch layout.
                if (t == numPlanes)
                {
                    vadd(direction, sprite->p, sprite->vDirection);
                    InterpolateSprite(direction, direction, box, lo, hi, end);
                    vsub(direction, point);
                    vmmul(point, matrix);
                    vadd(point, position);
                    vmmul(direction, matrix);

                    float size = sprite->fScale;
                    float offset[3], side[3];
                    vcpy(offset, direction);
                    vcross(side, point, direction);
                    vnorm(side);
                    vscalar(side, size);
                    quad->p[3][0] = point[0];
                    quad->p[3][1] = point[1];
                    quad->p[3][2] = point[2];
                    quad->p[0][0] = point[0] + offset[0];
                    quad->p[0][1] = point[1] + offset[1];
                    quad->p[0][2] = point[2] + offset[2];
                    quad->p[1][0] = side[0] + offset[0] + point[0];
                    quad->p[1][1] = side[1] + offset[1] + point[1];
                    quad->p[1][2] = side[2] + offset[2] + point[2];
                    quad->p[2][0] = side[0] + point[0];
                    quad->p[2][1] = side[1] + point[1];
                    quad->p[2][2] = side[2] + point[2];
                    quad->fULeft = sprite->fULeft;
                    quad->fURight = sprite->fURight;
                    dest = reinterpret_cast<ZRenderD3DScaledSprite*>(quad + 1);
                    if (++used >= SpriteBatchSize)
                    {
                        DrawSpriteQuads(g_spriteBuffer.scaled, used, 0, color);
                        dest = g_spriteBuffer.scaled;
                        used = 0;
                    }
                }
            }
            if (color != box->lColor)
            {
                color = box->lColor;
                if (used)
                {
                    DrawSpriteQuads(g_spriteBuffer.scaled, used, 0, color);
                    dest = g_spriteBuffer.scaled;
                    used = 0;
                }
            }
        }
    }
    if (used)
    {
        if (directionScale == 0.0f)
            DrawSpriteQuads(g_spriteBuffer.scaled, used, corners, color);
        else
            DrawSpriteQuads(g_spriteBuffer.scaled, used, 0, color);
    }
}

// Provisional Windows sibling retained in both February renderer DLLs.
// The backend caches call ZDrawBaseGeoms directly.
class ZDrawBaseGeomsWintel : public ZDrawBaseGeoms
{
public:
    ZDrawBaseGeomsWintel();
    virtual ~ZDrawBaseGeomsWintel();
};

inline ZDrawBaseGeomsWintel::ZDrawBaseGeomsWintel()
{
}

inline ZDrawBaseGeomsWintel::~ZDrawBaseGeomsWintel()
{
}

ZRenderD3DBase::ZRenderD3DBase()
{
    m_collision = 0;
}

void ZRenderD3DBase::InitCollision()
{
    if (!m_collision)
        m_collision = new ZCollisionWintel(false);
}

void ZRenderD3DBase::CrashFree()
{
    g_pSysInterface->CloseAllWindows();
}

#include "renderwintel_defaults.inl"
