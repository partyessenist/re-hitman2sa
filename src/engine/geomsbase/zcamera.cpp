#include "engine/zstdlib/trigonometry.h"
#include "engine/geomsbase/zcamera_render_inline.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/classinfo.h"
#include "engine/geomsbase/zenvironment.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zgate.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/zgroup_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/_wintel/sysinterfacewintel.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomcenter.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/camera/cameracontrol.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/geomsbase/zcamera_inline.h"
#include <string.h>

__declspec(dllexport) ZGEOMCLASSINFO ZCAMERA_ClassInfo("ZCAMERA", sizeof(ZCAMERA), "ZGEOM", ZCAMERA::TypeID, 0, 0,
    ZGEOMAllocator<ZCAMERA>::AllocOne);

CCLIPPLANES::CCLIPPLANES()
{
    m_lNrActiveClipPlanes = 0;
    memset(m_ActiveClipPlanes, 0, sizeof(m_ActiveClipPlanes));
}

CCLIPPLANES::~CCLIPPLANES()
{
}

void CCLIPPLANES::Init()
{
    m_lNrActiveClipPlanes = 0;
    memset(m_ActiveClipPlanes, 0, sizeof(m_ActiveClipPlanes));
}

void CCLIPPLANES::Add(float* plane, unsigned int index)
{
    if (index != m_lNrActiveClipPlanes)
        ModuleDebugBreak();
    plane[3] *= vnorm(plane);
    m_ActiveClipPlanes[m_lNrActiveClipPlanes + 1] = m_lNrActiveClipPlanes;
    ++m_ActiveClipPlanes[0];
    GetClipPlanePointer(m_lNrActiveClipPlanes)[0] = plane[0];
    GetClipPlanePointer(m_lNrActiveClipPlanes)[1] = plane[1];
    GetClipPlanePointer(m_lNrActiveClipPlanes)[2] = plane[2];
    GetClipPlanePointer(m_lNrActiveClipPlanes)[3] = plane[3];
    ++m_lNrActiveClipPlanes;
}

unsigned int CCLIPPLANES::GetClipPlanes(float* output)
{
    for (unsigned int i = 0; i != m_ActiveClipPlanes[0]; output += 4, ++i)
    {
        output[0] = GetClipPlanePointer(m_ActiveClipPlanes[i + 1])[0];
        output[1] = GetClipPlanePointer(m_ActiveClipPlanes[i + 1])[1];
        output[2] = GetClipPlanePointer(m_ActiveClipPlanes[i + 1])[2];
        output[3] = GetClipPlanePointer(m_ActiveClipPlanes[i + 1])[3];
    }
    return m_ActiveClipPlanes[0];
}

inline void CCLIPPLANES::TempEnable(unsigned int index)
{
    unsigned int pos = 0;
    for (unsigned int i = 0; i != m_ActiveClipPlanes[0]; ++i)
    {
        if (m_ActiveClipPlanes[i + 1] == index)
            return;
        if (m_ActiveClipPlanes[i + 1] < index)
            pos = i + 1;
    }
    unsigned int* entries = m_ActiveClipPlanes + pos;
    for (int j = m_ActiveClipPlanes[0] - pos; j > 0; --j)
        entries[j + 1] = entries[j];
    ++m_ActiveClipPlanes[0];
    m_ActiveClipPlanes[pos + 1] = index;
}

inline void CCLIPPLANES::TempDisable(unsigned int index)
{
    for (unsigned int i = 0; i != m_ActiveClipPlanes[0]; ++i)
    {
        if (m_ActiveClipPlanes[i + 1] == index)
        {
            unsigned int count = m_ActiveClipPlanes[0] - i - 1;
            unsigned int* entries = m_ActiveClipPlanes + i + 1;
            for (unsigned int j = 0; j < count; ++j)
                entries[j] = entries[j + 1];
            --m_ActiveClipPlanes[0];
            return;
        }
    }
}

ZCAMERA::ZCAMERA(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGEOM(info, name, base)
{
    m_alwaysDrawCount = 0;
    m_roomHint = 0;
    m_room = g_pSysInterface->m_engine->m_pRoot;
    m_root = 0;
    m_targetLen = 400.0f;
    m_fieldOfView = 70.0f * (3.14159265f / 180.0f);
    m_nearDistance = 5.0f;
    m_viewDistance = 20000.0f;
    m_scale = 1.0f;
    m_fog[1] = m_fog[0] = 0.0f;
    m_priority = 0;
    m_flags = 0;
    m_backColor = 0;
    vset(m_projection, 1.0f, 1.0f, 1.0f);
    m_lightMultiplier = m_previousLightMultiplier = 1.0f;
    m_viewSize[1] = m_viewSize[0] = 0.0f;
    m_clearMode = ZCAMERA::ClearScene;
    m_unknown_0030 = 0;
    m_unknown_0034 = 0.0f;
    m_forceLightUpdate = false;
    m_nightVision = 0;
    m_shadowsEnabled = false;
    float viewport[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
    SetViewport(viewport);
    m_flags |= ZCAMERA::Active;
}

void ZCAMERA::AddAlwaysDrawGeom(ZBaseGeom* geom)
{
    // Both builds test > 2 even though the count immediately follows two pointers.
    if (m_alwaysDrawCount > 2)
        ModuleDebugBreak();
    m_alwaysDraw[m_alwaysDrawCount++] = geom;
}

bool ZCAMERA::RemoveAlwaysDrawGeom(ZBaseGeom* geom)
{
    for (unsigned int i = 0; i != m_alwaysDrawCount; ++i)
    {
        if (m_alwaysDraw[i] == geom)
        {
            m_alwaysDraw[i] = m_alwaysDraw[--m_alwaysDrawCount];
            return true;
        }
    }
    return false;
}

void ZCAMERA::UpdateAlwaysDrawGeoms(ZRender* render)
{
    for (unsigned int i = 0; i != m_alwaysDrawCount; ++i)
    {
        float matrix[9], position[3];
        ZBaseGeom* geom = m_alwaysDraw[i];
        geom->GetRootTM(matrix, position);
        GetLocalMatPos(matrix, position);
        geom->Draw(render, this, matrix, position, false);
    }
}

ZCAMERA::~ZCAMERA()
{
}

void ZCAMERA::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    block->Get(&m_nearDistance, 1);
    if (m_nearDistance < 1.0f)
        m_nearDistance = 1.0f;
    block->Get(&m_viewDistance, 1);
    int backCol[3];
    block->Get(backCol, 3);
    m_backColor = ((((backCol[0] & 255) << 8) + (backCol[1] & 255)) << 8) + (backCol[2] & 255);
    block->Get(&m_targetLen, 1);
    float degrees;
    block->Get(&degrees, 1);
    m_fieldOfView = degrees * (3.14159265f / 180.0f);
    int targetWindow, targetSubWindow;
    block->Get(&targetWindow, 1);
    block->Get(&targetSubWindow, 1);
    block->Get(&m_priority, 1);
    if (targetSubWindow)
    {
        ZRender* render = g_pSysInterface->m_currentRender;
        for (int i = 1; i != targetSubWindow; ++i)
        {
            render = render->m_previous;
            if (!render)
                break;
        }
        if (render)
        {
            g_pSysInterface->m_engine->m_pRoot->SetFogColor(m_backColor);
            AddRenderCamera(render, this);
        }
    }

    if (block->GetType() == DataTag::Long)
    {
        enum { Normal, WideScreen, Panavision };
        int aspect;
        block->Get(&aspect, 1);
        if (aspect == WideScreen)
        {
            float border = 0.125f;
            if (g_pSysInterface->m_fullscreen)
            {
                if (g_pSysInterface->m_currentRender && g_pSysInterface->m_currentRender->IsWideScreen())
                    border = 0.01f;
                border *= (4.0f / 3.0f) / ((float)g_pSysInterface->m_displayWidth / g_pSysInterface->m_displayHeight);
            }
            float viewport[4] = { 0.0f, border, 1.0f, 1.0f - 2.0f * border };
            SetViewport(viewport);
            m_clearMode = ZCAMERA::ClearLetterbox;
        }
        else if (aspect == Panavision)
        {
            float viewport[4] = { 0.0f, 0.216f, 1.0f, 0.567f };
            SetViewport(viewport);
            m_clearMode = ZCAMERA::ClearLetterbox;
        }
    }
    if (block->GetType() == DataTag::Long)
    {
        int fogEnabled = 0;
        block->Get(&fogEnabled, 1);
        if (!fogEnabled)
            m_flags |= ZCAMERA::DisableFog;
    }
    if (block->GetType() == DataTag::Float)
        block->Get(&m_fog[0], 1);
    if (block->GetType() == DataTag::Float)
        block->Get(&m_fog[1], 1);
    if (block->GetType() == DataTag::String)
    {
        // Optional string, absent from the registration.
        char* name;
        block->Get(&name);
    }
    if (block->GetType() == DataTag::Long)
    {
        int disableGates = 0;
        block->Get(&disableGates, 1);
        if (disableGates)
            m_flags |= ZCAMERA::IgnoreGates;
    }
    if (block->GetType() == DataTag::Float)
    {
        float viewport[4];
        block->Get(viewport, 4);
        viewport[0] = viewport[2] * m_viewport[0] + viewport[0] * m_viewport[2];
        viewport[1] = viewport[3] * m_viewport[1] + viewport[1] * m_viewport[3];
        viewport[2] *= m_viewport[2];
        viewport[3] *= m_viewport[3];
        SetViewport(viewport);
    }
    if (block->GetType() == DataTag::Long)
    {
        int renderShadows = 0;
        block->Get(&renderShadows, 1);
        m_shadowsEnabled = renderShadows != 0;
    }
    block->NextBlock();
}

void ZCAMERA::CopyData(const ZGEOM* source)
{
    const ZCAMERA* camera = static_cast<const ZCAMERA*>(source);
    m_viewport[0] = camera->m_viewport[0];
    m_viewport[1] = camera->m_viewport[1];
    m_viewport[2] = camera->m_viewport[2];
    m_viewport[3] = camera->m_viewport[3];
    m_aspect = camera->m_aspect;
    m_fieldOfView = camera->m_fieldOfView;
    m_targetLen = camera->m_targetLen;
    m_backColor = camera->m_backColor;
    m_clearMode = camera->m_clearMode;
    m_unknown_0030 = camera->m_unknown_0030;
    m_unknown_0034 = camera->m_unknown_0034;
    m_root = camera->m_root;
    m_priority = camera->m_priority;
    m_flags = camera->m_flags;
    m_nearDistance = camera->m_nearDistance;
    m_viewDistance = camera->m_viewDistance;
    m_fog[0] = camera->m_fog[0];
    m_fog[1] = camera->m_fog[1];
    m_shadowsEnabled = camera->m_shadowsEnabled;
    ZGEOM::CopyData(source);
}

void ZCAMERA::SetNear(float value)
{
    if (value < 1.0f)
        value = 1.0f;
    if (m_nearDistance != value)
    {
        m_nearDistance = value;
        m_flags |= ZCAMERA::ClipPlanesDirty;
    }
}

void ZCAMERA::SetFar(float value)
{
    if (m_viewDistance != value)
    {
        m_viewDistance = value;
        m_flags |= ZCAMERA::ClipPlanesDirty;
    }
}

void ZCAMERA::SetBackColor(int color)
{
    m_backColor = color;
}

void ZCAMERA::SetTargetLen(float value)
{
    if (m_targetLen != value)
    {
        m_targetLen = value;
        m_flags |= ZCAMERA::ClipPlanesDirty;
    }
}

void ZCAMERA::SetFOV(float degrees)
{
    float radians = degrees * (3.14159265f / 180.0f);
    if (radians != m_fieldOfView)
    {
        m_fieldOfView = radians;
        m_flags |= ZCAMERA::ClipPlanesDirty;
    }
}

void ZCAMERA::CalcCenSize()
{
    if (!(m_control & Displayed))
    {
        SetEmptyBounds(this);
        return;
    }
    float high[3], low[3], center[3];
    float width = RenderTan(m_fieldOfView * 0.5f) * m_targetLen;
    high[2] = m_targetLen;
    high[0] = width;
    high[1] = width;
    low[0] = -width;
    low[1] = -width;
    if (high[0] < 30.0f)
        high[0] = 30.0f;
    if (high[1] < 20.0f)
        high[1] = 20.0f;
    if (low[0] > -30.0f)
        low[0] = -30.0f;
    if (low[1] > -20.0f)
        low[1] = -20.0f;
    low[2] = -80.0f;
    vadd(center, high, low);
    vscalar(center, 0.5f);
    m_pBaseGeom->SetCen(center);
    vsub(center, high, m_pBaseGeom->Cen());
    SetClampedBounds(this, center);
}

#include "engine/zstdlib/trigonometry_tan.inl"

void ZCAMERA::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (m_control & Displayed)
    {
        float size[3];
        size[0] = RenderTan(m_fieldOfView * 0.5f) * 200.0f;
        size[1] = size[0] / m_projection[1];
        size[2] = 200.0f;
        render->DrawCameraFovPrim(matrix, position, size);
        render->DrawCameraPrim(matrix, position, camera, (m_control & Selected) != 0);
    }
}

// SLUS descriptor 1761, type 1031.
struct RVert
{
    V3 _3D;
};

// SLUS 0x2BB9C0 and 0x2BBA40 use the same projections as the float
// overloads. Neither Windows table contains these nonvirtual forms.
inline void ZCAMERA::Proj2D(float* output, RVert* point) const
{
    ZCAMERA::Proj2D(output, point->_3D);
}

inline void ZCAMERA::Proj3D(RVert* point, const float* input) const
{
    ZCAMERA::Proj3D(point->_3D, input);
}

void ZCAMERA::Proj2D(float* output, const float* point) const
{
    if (m_flags & ZCAMERA::Orthographic)
    {
        output[0] = m_projection[0] * point[0];
        output[1] = -m_projection[1] * point[1];
    }
    else
    {
        float z = point[2];
        if (z < 0.001f)
            z = 0.001f;
        float factor = m_scale / z;
        output[0] = factor * point[0];
        output[1] = -(m_projection[1] * point[1] * factor);
    }
}

void ZCAMERA::Proj3D(float* point, const float* input) const
{
    if (m_flags & ZCAMERA::Orthographic)
    {
        point[0] = input[0] / m_projection[0];
        float height = m_projection[1];
        point[1] = -(input[1] / height);
    }
    else
    {
        float factor = 1.0f / (m_scale / point[2]);
        point[0] = factor * input[0];
        point[1] = -(factor / m_projection[1] * input[1]);
    }
}

void ZCAMERA::Proj2D3D(float* point, float* direction) const
{
    if (m_flags & ZCAMERA::Orthographic)
    {
        float height = m_projection[1];
        vset(point, point[0] / m_projection[0], point[1] / height, 0.0f);
        if (direction)
            vset(direction, 0.0f, 0.0f, 1.0f);
    }
    else
    {
        float factor = 1.0f / m_scale;
        vset(direction, factor * point[0], factor / m_projection[1] * point[1], 1.0f);
        vset(point, 0.0f, 0.0f, 0.0f);
    }
}

void ZCAMERA::SetCamTaget(float* target, float)
{
    float matrix[9];
    m_pBaseGeom->Parent()->GetMat(matrix);
    vsub(matrix, target, m_pBaseGeom->Pos());
    vnorm(matrix);
    float dot = matrix[3] * matrix[0] + matrix[1] * matrix[4] + matrix[2] * matrix[5];
    if (fast_fabs(dot) == 1.0f)
        matrix[3] += 1.0f;
    vcross(matrix + 6, matrix + 3, matrix);
    vnorm(matrix + 6);
    vcross(matrix + 3, matrix, matrix + 6);
    SetMat(matrix);
}

void ZCAMERA::SetViewport(const float* viewport)
{
    m_viewport[0] = viewport[0];
    m_viewport[1] = viewport[1];
    m_viewport[2] = viewport[2];
    m_viewport[3] = viewport[3];
    m_aspect = m_viewport[3] / m_viewport[2];
}

void ZCAMERA::GetViewport(float* viewport) const
{
    viewport[0] = m_viewport[0];
    viewport[1] = m_viewport[1];
    viewport[2] = m_viewport[2];
    viewport[3] = m_viewport[3];
}

void ZCAMERA::SetViewAspect(float aspect)
{
    m_aspect = aspect;
}

float ZCAMERA::GetViewAspect() const
{
    return m_aspect;
}

void ZCAMERA::SetCam6ClipPlanes(float fov, float nearDistance, float farDistance,
                               int width, int height, float pixelAspect)
{
    if (width == m_viewSize[0] && height == m_viewSize[1] &&
        !(m_flags & ZCAMERA::ClipPlanesDirty) && m_planes.GetNrActive())
        return;

    m_viewSize[0] = (float)width;
    m_viewSize[1] = (float)height;
    m_flags &= ~ZCAMERA::ClipPlanesDirty;
    float ratio = height * pixelAspect / width;
    float aspect = m_aspect;
    float front[4], back[4], right[4], left[4], top[4], bottom[4];
    if (m_flags & ZCAMERA::Orthographic)
    {
        m_fieldOfView = fov;
        if (m_projection[0] == 1.0f)
            m_projection[0] = 1.0f / (RenderTan(fov * 0.5f) * m_targetLen * 4.0f);
        m_projection[1] = m_projection[0] / ratio;
        m_scale = 1.0f / 8192.0f;
        vset(right, -1.0f, 0.0f, 0.0f);
        vset(left, 1.0f, 0.0f, 0.0f);
        vset(top, 0.0f, -1.0f, 0.0f);
        vset(bottom, 0.0f, 1.0f, 0.0f);
        float x = (1.0f / m_projection[0]) * 0.5f;
        float y = (1.0f / m_projection[1]) * 0.5f;
        right[3] = x;
        left[3] = x;
        top[3] = y;
        bottom[3] = y;
    }
    else
    {
        m_projection[0] = 1.0f;
        m_projection[1] = 1.0f / ratio;
        m_fieldOfView = fov;
        float tangent = RenderTan(fov * 0.5f);
        m_scale = farDistance / (tangent * farDistance) * 0.5f;
        right[3] = 0.0f;
        left[3] = 0.0f;
        top[3] = 0.0f;
        bottom[3] = 0.0f;
        float span = 1.0f / m_scale;
        float up[3], horizontal[3], corner[3];
        vset(up, 0.0f, 1.0f, 0.0f);
        vset(corner, span * -0.5f, 0.0f, 1.0f);
        if (g_pSysInterface->m_currentRender && g_pSysInterface->m_currentRender->IsWideScreen())
            corner[0] *= 4.0 / 3.0;
        vcross(left, up, corner);
        vset(corner, span * 0.5f, 0.0f, 1.0f);
        if (g_pSysInterface->m_currentRender && g_pSysInterface->m_currentRender->IsWideScreen())
            corner[0] *= 4.0 / 3.0;
        vcross(right, corner, up);
        vset(horizontal, 1.0f, 0.0f, 0.0f);
        vset(corner, 0.0f, span / m_projection[1] * aspect * 0.5f, 1.0f);
        vcross(top, horizontal, corner);
        vset(corner, 0.0f, span / m_projection[1] * aspect * -0.5f, 1.0f);
        vcross(bottom, corner, horizontal);
    }
    m_planes.Init();
    vset(front, 0.0f, 0.0f, 1.0f);
    front[3] = -nearDistance;
    vset(back, 0.0f, 0.0f, -1.0f);
    back[3] = farDistance;
    m_planes.Add(front, 0);
    m_planes.Add(back, 1);
    m_planes.Add(right, 2);
    m_planes.Add(left, 3);
    m_planes.Add(top, 4);
    m_planes.Add(bottom, 5);
    m_projection[2] = 1.0f;
}

void ZCAMERA::Init(ZRender* render)
{
    m_viewSize[0] = (float)render->GetSizeX();
    m_viewSize[1] = (float)render->GetSizeY();
}

// Windows DrawVisibleGeomsGates iterates SDrawRoom entries at a 0xf00
// stride. The PS2 DrawGroup local and clip plane block agree on this size.
struct SDrawCheckGate
{
    union
    {
        struct
        {
            float planes[16];
            float position[3];
        };
        float verticesAndCenter[19];
    };
    unsigned int special;
};

struct SDrawRoom
{
    ZGROUP* group;
    unsigned int closedGateCount;
    unsigned short gateCount;
    unsigned short planeCount;
    unsigned int rangeCount;
    float matrix[9];
    float position[3];
    // Plane equations, SDrawCheckGate records and geometry pointers share the tail.
    float planes[0xec0 / sizeof(float)];
};

static inline void AccumulateParent(ZBaseGeom* parent, float* localMatrix, float* localPosition)
{
    vmmul(localPosition, parent->Mat());
    vadd(localPosition, parent->Pos());
    mmmul(localMatrix, parent->Mat());
}

static inline void ParentTransform(const float* matrix, const float* position,
    const float* localMatrix, const float* localPosition, float* parentMatrix, float* parentPosition)
{
    vsub(parentPosition, position, localPosition);
    vmtmul(parentPosition, localMatrix);
    mmtmul(parentMatrix, matrix, localMatrix);
}

static inline void SubmitLight(ZRender* render, ZBaseGeom* light,
    const float* parentMatrix, const float* parentPosition, float* axes, float* origin)
{
    vsub(origin, light->Pos(), parentPosition);
    vmtmul(origin, parentMatrix);
    mmtmul(axes, light->Mat(), parentMatrix);
    render->AddLightPrim(light, axes, origin);
}

unsigned int ZCAMERA::AddAllDynamicLightsInRoom(ZRender* render, ZROOM* room,
    const float* matrix, const float* position)
{
    float localMatrix[9], parentMatrix[9], axes[9], roomMatrix[9];
    float localPosition[3], parentPosition[3], origin[3], roomPosition[3];
    ZBaseGeom* lights[512];
    unsigned int count = room->GetDynamicLightsInRoom(lights, lights + 512) - lights;
    unsigned int added = 0;
    ZBaseGeom** next = lights;
    ZBaseGeom* lastParent = 0;
    room->GetRootTM(roomMatrix, roomPosition);
    for (unsigned int i = 0; i != count; ++i)
    {
        ZBaseGeom* light = *next++;
        if (light->Control() & BaseGeomControl::InactiveOrHidden)
            continue;
        if (lastParent != light->Parent())
        {
            lastParent = light->Parent();
            mreset(localMatrix);
            vset(localPosition, 0.0f, 0.0f, 0.0f);
            if (!(light->Control() & BaseGeomControl::Dynamic))
            {
                ZBaseGeom* parent = light;
                do
                {
                    parent = parent->Parent();
                    AccumulateParent(parent, localMatrix, localPosition);
                } while (!(parent->Control() & BaseGeomControl::Dynamic));
            }
            vsub(localPosition, roomPosition);
            vmtmul(localPosition, roomMatrix);
            mmtmul(localMatrix, roomMatrix);
            ParentTransform(matrix, position, localMatrix, localPosition, parentMatrix, parentPosition);
        }
        SubmitLight(render, light, parentMatrix, parentPosition, axes, origin);
        ++added;
    }
    return added;
}

static inline void DynamicParentTransform(const SDrawRoom* room, const float* roomMatrix,
    const float* roomPosition, float* localMatrix, float* localPosition,
    float* parentMatrix, float* parentPosition)
{
    vsub(localPosition, roomPosition);
    vmtmul(localPosition, roomMatrix);
    mmtmul(localMatrix, roomMatrix);
    vsub(parentPosition, room->position, localPosition);
    vmtmul(parentPosition, localMatrix);
    mmtmul(parentMatrix, room->matrix, localMatrix);
}

static inline bool OutsideGatePlane(const float* origin, float radius,
    const float* axes, const float* size, const float* plane)
{
    float delta[3];
    float distance = origin[0] * plane[0] + (origin[1] * plane[1] + origin[2] * plane[2]) + plane[3];
    if (distance > radius)
        return true;
    vset(delta,
        plane[0] * axes[6] + plane[1] * axes[7] + plane[2] * axes[8],
        plane[0] * axes[3] + plane[1] * axes[4] + plane[2] * axes[5],
        plane[0] * axes[0] + plane[1] * axes[1] + plane[2] * axes[2]);
    float extent = fast_fabs(delta[0] * size[0]) +
        fast_fabs(delta[1] * size[1]) +
        fast_fabs(delta[2] * size[2]);
    return distance > extent;
}

unsigned int ZCAMERA::CheckAndDrawAllDynamicGeomsInRoom(ZRender* render, SDrawRoom* room)
{
    float localMatrix[9], parentMatrix[9], axes[9], roomMatrix[9];
    float localPosition[3], parentPosition[3], origin[3], roomPosition[3];
    unsigned int gateCount = room->gateCount;
    unsigned int planeCount = room->planeCount;
    float* source = room->planes;
    ZBaseGeom** next = reinterpret_cast<ZBaseGeom**>(room->planes +
        planeCount * 4 + gateCount * (sizeof(SDrawCheckGate) / sizeof(float)));
    SDrawCheckGate* gates = reinterpret_cast<SDrawCheckGate*>(room->planes + planeCount * 4);
    unsigned int added = 0;
    ZBaseGeom* lastParent = 0;
    room->group->GetRootTM(roomMatrix, roomPosition);
    ZBaseGeom* lastNotified = 0;

    for (unsigned int i = 0; i != room->rangeCount; ++i)
    {
        ZBaseGeom* geom = *next++;
        if (geom->Control() & BaseGeomControl::InactiveOrHidden)
            continue;
        ZBaseGeom* parent = 0;
        if (lastParent != geom->Parent())
        {
            lastParent = geom->Parent();
            mreset(localMatrix);
            vset(localPosition, 0.0f, 0.0f, 0.0f);
            if (!(geom->Control() & BaseGeomControl::Dynamic))
            {
                parent = geom;
                do
                {
                    parent = parent->Parent();
                    AccumulateParent(parent, localMatrix, localPosition);
                } while (!(parent->Control() & BaseGeomControl::Dynamic));
            }
            DynamicParentTransform(room, roomMatrix, roomPosition, localMatrix, localPosition,
                parentMatrix, parentPosition);
        }

        CenterInParent(origin, geom);
        vmmul(origin, localMatrix);
        vadd(origin, localPosition);
        float radius = geom->GetRadius();
        unsigned int j;
        float* p = source;
        for (j = 0; j != planeCount; p += 4, ++j)
        {
            if (p[3] + (p[0] * origin[0] + p[1] * origin[1] + p[2] * origin[2]) > radius)
                break;
        }
        if (j != planeCount)
        {
            geom->SetControlDirect(BaseGeomControl::TraversalMarker, 0);
            continue;
        }

        if (gateCount)
        {
            mmmul(axes, geom->Mat(), localMatrix);
            SDrawCheckGate* gate = gates;
            for (j = 0; j != gateCount; ++gate, ++j)
            {
                if (!gate->special)
                {
                    unsigned int k;
                    const float* plane = gate->planes;
                    for (k = 0; k != 4; plane += 4, ++k)
                    {
                        if (OutsideGatePlane(origin, radius, axes, geom->Size(), plane))
                            break;
                    }
                    if (k == 4)
                        break;
                }
            }
            if (j == gateCount)
                continue;
        }

        if (parent && lastNotified != parent && parent->WantCameraMsg())
        {
            lastNotified = parent;
            if (static_cast<ZGROUP*>(parent->m_pExtraGeom)->DynamicGroupOnScreen())
            {
                mreset(localMatrix);
                vset(localPosition, 0.0f, 0.0f, 0.0f);
                parent = geom;
                do
                {
                    parent = parent->Parent();
                    AccumulateParent(parent, localMatrix, localPosition);
                } while (!(parent->Control() & BaseGeomControl::Dynamic));
                DynamicParentTransform(room, roomMatrix, roomPosition, localMatrix, localPosition,
                    parentMatrix, parentPosition);
            }
        }
        vsub(origin, geom->Pos(), parentPosition);
        vmtmul(origin, parentMatrix);
        mmtmul(axes, geom->Mat(), parentMatrix);
        geom->SetControlDirect(BaseGeomControl::TraversalMarker, 0);
        geom->Draw(render, this, axes, origin, false);
        ++added;
    }
    return added;
}

unsigned int ZCAMERA::AddAllStaticLightsInGroup(ZRender* render, ZGROUP* group,
    const float* matrix, const float* position)
{
    float localMatrix[9], parentMatrix[9], axes[9];
    float localPosition[3], parentPosition[3], origin[3];
    ZBaseGeom* lights[512];
    unsigned int count = (group->GetStaticLights(lights, lights + 512) - lights) >> 1;
    unsigned int added = 0;
    ZBaseGeom** next = lights;
    ZBaseGeom* base = group->m_pBaseGeom;
    for (unsigned int i = 0; i != count; ++i)
    {
        ZBaseGeom* light = *next++;
        ZBaseGeom* end = *next++ + 1;
        mreset(localMatrix);
        vset(localPosition, 0.0f, 0.0f, 0.0f);
        for (ZBaseGeom* parent = light->Parent(); parent != base; parent = parent->Parent())
        {
            AccumulateParent(parent, localMatrix, localPosition);
        }
        ParentTransform(matrix, position, localMatrix, localPosition, parentMatrix, parentPosition);
        for (; light != end; ++light)
        {
            if (light->Control() & BaseGeomControl::InactiveOrHidden)
                continue;
            SubmitLight(render, light, parentMatrix, parentPosition, axes, origin);
            ++added;
        }
    }
    return added;
}

// Static ranges share this scratch vector with the distance test for a
// special gate. The dynamic path keeps its projected extents local.
static inline bool OutsideGatePlane(const float* origin, float radius,
    const float* axes, const float* size, const float* plane, float* delta)
{
    float distance = vdot(origin, plane) + plane[3];
    if (distance > radius)
        return true;
    delta[0] = axes[6] * plane[0] + axes[7] * plane[1] + axes[8] * plane[2];
    delta[1] = axes[3] * plane[0] + axes[4] * plane[1] + axes[5] * plane[2];
    delta[2] = axes[0] * plane[0] + axes[1] * plane[1] + axes[2] * plane[2];
    return distance > fast_fabs(delta[0] * size[0]) +
        fast_fabs(delta[1] * size[1]) +
        fast_fabs(delta[2] * size[2]);
}

struct StaticPrimitive
{
    inline void Draw(ZRender* render, ZBaseGeom* geom, float* axes, float* origin)
    {
        render->DrawBaseGeom(geom, axes, origin);
    }
};

struct StaticCustom
{
    ZCAMERA* camera;
    StaticCustom(ZCAMERA* c) : camera(c) {}
    inline void Draw(ZRender* render, ZBaseGeom* geom, float* axes, float* origin)
    {
        geom->Draw(render, camera, axes, origin, false);
    }
};

template<class Target>
static __forceinline unsigned int DrawStaticGeoms(ZCAMERA* camera, ZRender* render, SDrawRoom* room, Target target)
{
    float localMatrix[9], parentMatrix[9], axes[9];
    float localPosition[3], parentPosition[3], origin[3], delta[3];
    unsigned int planeCount = room->planeCount;
    float* source = room->planes;
    unsigned int gateCount = room->gateCount;
    ZBaseGeom** next = reinterpret_cast<ZBaseGeom**>(room->planes +
        planeCount * 4 + gateCount * (sizeof(SDrawCheckGate) / sizeof(float)));
    SDrawCheckGate* gates = reinterpret_cast<SDrawCheckGate*>(room->planes + planeCount * 4);
    unsigned int added = 0;
    ZBaseGeom* environment = static_cast<ZROOM*>(room->group)->GetEnvironment();
    if (environment)
        camera->SetActiveEnvironment(render, environment);
    ZBaseGeom* base = room->group->m_pBaseGeom;
    for (unsigned int i = 0; i != room->rangeCount; ++i)
    {
        ZBaseGeom* geom = *next++;
        ZBaseGeom* end = *next++ + 1;
        mreset(localMatrix);
        vset(localPosition, 0.0f, 0.0f, 0.0f);
        for (ZBaseGeom* parent = geom->Parent(); parent != base; parent = parent->Parent())
            AccumulateParent(parent, localMatrix, localPosition);
        ParentTransform(room->matrix, room->position, localMatrix, localPosition, parentMatrix, parentPosition);
        while (geom != end)
        {
            if (geom->Control() & BaseGeomControl::InactiveOrHidden)
            {
                ++geom;
                continue;
            }
            CenterInParent(origin, geom);
            vmmul(origin, localMatrix);
            vadd(origin, localPosition);
            float radius = geom->GetRadius();
            unsigned int j;
            float* p = source;
            for (j = 0; j != planeCount; p += 4, ++j)
            {
                if (p[3] + (p[0] * origin[0] + p[1] * origin[1] + p[2] * origin[2]) > radius)
                    break;
            }
            if (j != planeCount)
            {
                ++geom;
                continue;
            }

            if (gateCount)
            {
                mmmul(axes, geom->Mat(), localMatrix);
                SDrawCheckGate* gate = gates;
                for (j = 0; j != gateCount; ++gate, ++j)
                {
                    if (!gate->special)
                    {
                        unsigned int k;
                        const float* plane = gate->planes;
                        for (k = 0; k != 4; plane += 4, ++k)
                        {
                            if (OutsideGatePlane(origin, radius, axes, geom->Size(), plane, delta))
                                break;
                        }
                        if (k == 4)
                            break;
                    }
                    else if (geom->Control() & BaseGeomControl::NearGate)
                    {
                        vsub(delta, gate->position, origin);
                        if (vlen2(delta) < 250000.0f)
                            break;
                    }
                }
                if (j == gateCount)
                {
                    ++geom;
                    continue;
                }
            }

            vsub(origin, geom->Pos(), parentPosition);
            vmtmul(origin, parentMatrix);
            mmtmul(axes, geom->Mat(), parentMatrix);
            target.Draw(render, geom, axes, origin);
            ++geom;
            ++added;
        }
    }
    render->AddEnvironmentLightPrim(0, 0, 0);
    return added;
}

unsigned int ZCAMERA::CheckAndDrawAllStaticPrimDrawGeomsInRoom(ZRender* render, SDrawRoom* room)
{
    return DrawStaticGeoms(this, render, room, StaticPrimitive());
}

static inline void AddEnvironmentLight(ZCAMERA* camera, ZRender* render, ZENVIRONMENT* environment,
    ZENVIRONMENT* light, float* matrix, float* position)
{
    if (light != environment)
    {
        light->GetRootTM(matrix, position);
        camera->GetLocalMatPos(matrix, position);
        render->AddLightPrim(light->m_pBaseGeom, matrix, position);
    }
}

ZBaseGeom* ZCAMERA::SetActiveEnvironment(ZRender* render, ZBaseGeom* base)
{
    float matrix[9], position[3];
    ZENVIRONMENT* environment = static_cast<ZENVIRONMENT*>(base->m_pExtraGeom);
    AddEnvironmentLight(this, render, environment, environment->m_characterLight, matrix, position);
    AddEnvironmentLight(this, render, environment, environment->m_characterShadow, matrix, position);
    base->GetRootTM(matrix, position);
    GetLocalMatPos(matrix, position);
    return render->AddEnvironmentLightPrim(base, matrix, position);
}

unsigned int ZCAMERA::CheckAndDrawAllStaticCustomDrawGeomsInRoom(ZRender* render, SDrawRoom* room)
{
    return DrawStaticGeoms(this, render, room, StaticCustom(this));
}

SDrawRoom* ZCAMERA::AddLinkedGatesParentRoom(SDrawRoom* from, ZGATE* gate,
    SDrawRoom* last, SDrawRoom* end, const float* matrix, const float* position) const
{
    REFTAB* gates = gate->GetGates();
    if (gates)
    {
        RefRun run;
        REH2_FOR_EACH_REF(gates, run, ref)
        {
            ZGATE* linked = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            ZROOM* room = static_cast<ZROOM*>(linked->Parent());
            SDrawRoom* existing = reinterpret_cast<SDrawRoom*>(-1);
            SDrawCheckGate* clip;
            float eye[3];
            if (!room->m_drawRoom)
            {
                ++last;
                if (end < last + 1)
                    return last - 1;
                room->m_drawRoom = last;
                last->group = room;
                last->planeCount = from->planeCount;
                last->gateCount = 1;
                if (!linked->IsOpen())
                    last->closedGateCount = 1;
                else
                    last->closedGateCount = 0;
                vcpy(last->position, position);
                mcpy(last->matrix, matrix);
                room->GetLocalMatPos(last->matrix, last->position);
                vcpy(eye, last->position);
                clip = reinterpret_cast<SDrawCheckGate*>(last->planes + last->planeCount * 4);
            }
            else
            {
                existing = room->m_drawRoom;
                if (!existing->gateCount)
                    return last;
                vcpy(eye, existing->position);
                clip = reinterpret_cast<SDrawCheckGate*>(existing->planes + existing->planeCount * 4)
                    + existing->gateCount++;
                if (!linked->IsOpen())
                    ++existing->closedGateCount;
            }

            if (!clip)
                return last;
            ZBaseGeom* geom = linked->m_pBaseGeom;
            const float* vertex = linked->m_vertices;
            float* planes = clip->verticesAndCenter;
            vset(clip->position, 0.0f, 0.0f, 0.0f);
            for (int i = 0; i != 4; vertex += 3, ++i)
            {
                vmmul(planes + i * 4, vertex, geom->Mat());
                vadd(planes + i * 4, geom->Pos());
                vadd(clip->position, planes + i * 4);
            }
            vscalar(clip->position, 0.25f);

            float edge[3], toVertex[3], normal[3];
            vsub(edge, planes + 12, planes);
            for (i = 0; i != 4; ++i)
            {
                vsub(toVertex, planes + i * 4, eye);
                vcross(normal, toVertex, edge);
                // The final, unused edge runs from the fourth vertex to the center.
                vsub(edge, planes + i * 4, planes + i * 4 + 4);
                vnorm(normal);
                // Preserve the x87 operand order through the negation.
                planes[i * 4 + 3] = float(-double(vdot(normal, planes + i * 4)));
                vcpy(planes + i * 4, normal);
            }
            if (!linked->IsOpen())
                clip->special = 1;
            else
            {
                clip->special = 0;
                if (existing < from)
                    last = GetLinkedRoomsThroughGate(existing, clip, last, end, matrix, position);
            }
        }
    }
    return last;
}

// Reuse the caller's vertex cursor across the frustum and gate loops.
static inline bool OutsideGatePlane(const float* vertices, const float* p, const float*& v)
{
    v = vertices;
    int k = 0;
    for (; k != 12; k += 3, v += 3)
    {
        if (vdot(v, p) + p[3] < 0.0f)
            break;
    }
    return k == 12;
}

// Keep both cursors local to the traversal. Factoring the entire loop
// into an inline function changes the x87 plane distance evaluation.
#define TRANSFORM_GATE_VERTICES(output, gate, geom)                         \
    do                                                                      \
    {                                                                       \
        const float* local = (gate)->m_vertices;                       \
        float* dst = (output);                                              \
        for (int vertex = 0; vertex != 4; ++vertex)                         \
        {                                                                   \
            vmmul(dst + vertex * 3, local + vertex * 3, (geom)->Mat());   \
            vadd(dst + vertex * 3, (geom)->Pos());                        \
        }                                                                   \
    } while (0)

SDrawRoom* ZCAMERA::GetLinkedRoomsThroughGate(SDrawRoom* from, SDrawCheckGate* clip,
    SDrawRoom* last, SDrawRoom* end, const float* matrix, const float* position) const
{
    ZROOM* room = static_cast<ZROOM*>(from->group);
    if (room->m_gates)
    {
        RefRun run;
        REH2_FOR_EACH_REF(room->m_gates, run, ref)
        {
            ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            ZBaseGeom* geom = gate->m_pBaseGeom;
            if (!(geom->Control() & BaseGeomControl::InDrawSet))
                continue;
            float vertices[12];
            TRANSFORM_GATE_VERTICES(vertices, gate, geom);
            const float* v;
            const float* p = clip->planes;
            unsigned int j = 0;
            for (; j != 4; p += 4, ++j)
            {
                if (OutsideGatePlane(vertices, p, v))
                    break;
            }
            if (j != 4)
                continue;
            geom->SetControlDirect(0, BaseGeomControl::InDrawSet);
            last = AddLinkedGatesParentRoom(from, gate, last, end, matrix, position);
        }
    }
    return last;
}

SDrawRoom* ZCAMERA::GetLinkedRooms(SDrawRoom* from, SDrawRoom* last, SDrawRoom* end,
    const float* planes, unsigned int count, const float* matrix, const float* position) const
{
    float a[3], b[3], normal[3];
    RefRun run;
    ZROOM* room = static_cast<ZROOM*>(from->group);
    float origin[3];
    float vertices[12];
    float* localPlanes = from->planes;
    const float* plane = planes;
    float* dest = localPlanes;
    for (unsigned int i = 0; i != count; ++i, plane += 4, dest += 4)
    {
        vmmul(dest, plane, from->matrix);
        vaddscalar(origin, from->position, dest, -plane[3]);
        dest[3] = -(origin[0] * dest[0] + (origin[1] * dest[1] + origin[2] * dest[2]));
    }
    --count;
    localPlanes += 4;
    unsigned int gateCount = from->gateCount;
    if (room->m_gates)
    {
        REH2_FOR_EACH_REF(room->m_gates, run, ref)
        {
            ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            ZBaseGeom* geom = gate->m_pBaseGeom;
            geom->SetControlDirect(0, BaseGeomControl::InDrawSet);
            TRANSFORM_GATE_VERTICES(vertices, gate, geom);

            vsub(a, vertices, vertices + 3);
            vsub(b, vertices, vertices + 6);
            vcross(normal, a, b);
            vsub(a, vertices, from->position);
            if (a[0] * normal[0] + a[1] * normal[1] + a[2] * normal[2] > 0.0f)
                continue;

            unsigned int n;
            const float* v;
            const float* p = localPlanes;
            if (gate->m_useSphereTest)
            {
                float center[3];
                CenterInParent(center, geom);
                float radius = geom->GetRadius();
                n = 0;
                for (; n != count; p += 4, ++n)
                {
                    if (vdot(center, p) + p[3] > radius)
                        break;
                }
                if (n != count)
                    continue;
            }
            else
            {
                n = 0;
                for (; n != count; p += 4, ++n)
                {
                    if (OutsideGatePlane(vertices, p, v))
                        break;
                }
                if (n != count)
                    continue;
            }

            if (gateCount)
            {
                SDrawCheckGate* clip = reinterpret_cast<SDrawCheckGate*>(from->planes + from->planeCount * 4);
                unsigned int g = 0;
                for (; g != gateCount; ++clip, ++g)
                {
                    if (clip->special)
                        continue;
                    p = clip->planes;
                    n = 0;
                    for (; n != 4; p += 4, ++n)
                    {
                        if (OutsideGatePlane(vertices, p, v))
                            break;
                    }
                    if (n == 4)
                        break;
                }
                if (g == gateCount)
                {
                    geom->SetControlDirect(BaseGeomControl::InDrawSet, 0);
                    continue;
                }
            }
            last = AddLinkedGatesParentRoom(from, gate, last, end, matrix, position);
        }
    }
    return last;
}

#undef TRANSFORM_GATE_VERTICES

static inline bool OutsidePlanes(const float* planes, unsigned int count, const float* origin, const ZBaseGeom* geom)
{
    float radius = geom->GetRadius();
    unsigned int j = 0;
    for (const float* p = planes; j != count; p += 4, ++j)
    {
        if (origin[0] * p[0] + origin[2] * p[2] + origin[1] * p[1] + p[3] > radius)
            break;
    }
    return j != count;
}

static inline void DrawLocalGeom(ZRender* render, ZCAMERA* camera, ZBaseGeom* geom,
    const float* matrix, const float* position, float* localMatrix, float* origin)
{
    vsub(origin, geom->Pos(), position);
    vmtmul(origin, matrix);
    mmtmul(localMatrix, geom->Mat(), matrix);
    geom->Draw(render, camera, localMatrix, origin, false);
}

void ZCAMERA::DrawVisibleGeomsRecur(ZRender* render, ZGROUP* group, const float* planes,
    unsigned int count, const float* matrix, const float* position)
{
    AddAllStaticLightsInGroup(render, group, matrix, position);
    ZBaseGeom* previous = 0;
    if (group->IsDerivedFrom(ZROOM::TypeID))
    {
        ZROOM* room = static_cast<ZROOM*>(group);
        AddAllDynamicLightsInRoom(render, room, matrix, position);
        ZBaseGeom* environment = room->GetEnvironment();
        if (environment)
            previous = SetActiveEnvironment(render, environment);
    }

    float localPlanes[48];
    float localMatrix[9], origin[3];
    float* dest = localPlanes;
    const float* plane = planes;
    for (unsigned int i = 0; i != count; ++i, plane += 4, dest += 4)
    {
        vmmul(dest, plane, matrix);
        vaddscalar(origin, position, dest, -plane[3]);
        dest[3] = -(origin[0] * dest[0] + (origin[1] * dest[1] + origin[2] * dest[2]));
    }

    vneg(origin, position);
    vmtmul(origin, matrix);
    tmat(localMatrix, matrix);
    group->Draw(render, this, localMatrix, origin);

    ZBaseGeom* geom;
    if (m_flags & ZCAMERA::SkipPlaneCulling)
    {
        for (geom = group->m_last; ForNotGroupsCheck(geom); geom = geom->GetPrev())
        {
            if (geom->Control() & BaseGeomControl::ExcludedFromRoomLists)
                continue;
            DrawLocalGeom(render, this, geom, matrix, position, localMatrix, origin);
        }
    }
    else
    {
        for (geom = group->m_last; ForNotGroupsCheck(geom); geom = geom->GetPrev())
        {
            if (geom->Control() & BaseGeomControl::ExcludedFromRoomLists)
                continue;
            CenterInParent(origin, geom);
            if (OutsidePlanes(localPlanes, count, origin, geom))
                continue;
            DrawLocalGeom(render, this, geom, matrix, position, localMatrix, origin);
        }
    }
    for (geom = group->m_first; ForGroupsCheck(geom); geom = geom->Next)
    {
        if (geom->Control() & BaseGeomControl::ExcludedFromRoomLists)
            continue;
        ZGROUP* child = static_cast<ZGROUP*>(geom->m_pExtraGeom);
        if (child->m_groupControl & ZGROUP::SkipParentTraversal)
            continue;
        CenterInParent(origin, geom);
        if (!(child->GroupControl() & ZGROUP::BoundsInvalid) && !(m_flags & ZCAMERA::SkipPlaneCulling))
        {
            if (OutsidePlanes(localPlanes, count, origin, geom))
                continue;
        }
        vsub(origin, position, child->m_pBaseGeom->Pos());
        vmtmul(origin, child->m_pBaseGeom->Mat());
        mmtmul(localMatrix, matrix, child->m_pBaseGeom->Mat());
        DrawVisibleGeomsRecur(render, child, planes, count, localMatrix, origin);
    }

    if (!previous)
        render->AddEnvironmentLightPrim(0, 0, 0);
    else
    {
        previous->GetRootTM(localMatrix, origin);
        GetLocalMatPos(localMatrix, origin);
        render->AddEnvironmentLightPrim(previous, localMatrix, origin);
    }
}

static inline void DrawDebugGeom(ZCAMERA* camera, ZRender* render)
{
    if (!camera->m_root)
    {
        ZEngineDataBase* engine = g_pSysInterface->m_engine;
        ZGEOM* debug = engine->GeomRefToPtr(engine->m_rDebugGeom);
        if (debug)
            debug->Draw(render, camera, 0, 0);
    }
}

static inline ZGROUP* GetDrawRoot(const ZCAMERA* camera)
{
    ZGROUP* root = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(camera->m_root));
    if (!root)
        root = g_pSysInterface->m_engine->m_pRoot;
    return root;
}

void ZCAMERA::DrawVisibleGeoms(ZRender* render)
{
    DrawDebugGeom(this, render);

    ClipPlaneBuffer planes;
    unsigned int count = GetDrawPlanes(m_planes, planes);

    M33 matrix;
    V3 position;
    GetRootTM(matrix, position);
    ZGROUP* root = GetDrawRoot(this);
    root->GetLocalMatPos(matrix, position);
    DrawVisibleGeomsRecur(render, root, planes, count, matrix, position);
}

inline void ZCAMERA::FindCurrentRoom(ZROOM** rooms, unsigned int nr)
{
    if (nr == 1)
    {
        m_room = rooms[0];
        return;
    }
    ZROOM* hint = GetCurrentRoomHint();
    if (hint)
    {
        for (unsigned int i = 0; i != nr; ++i)
        {
            if (rooms[i] == hint)
            {
                m_room = hint;
                return;
            }
        }
    }
    if (m_room)
    {
        for (unsigned int j = 0; j != nr; ++j)
            if (rooms[j] == m_room)
                return;
    }
    if (nr)
        m_room = rooms[0];
}

static inline ZBaseGeom** DrawRoomRange(SDrawRoom* room)
{
    return reinterpret_cast<ZBaseGeom**>(room->planes + room->planeCount * 4 +
        room->gateCount * (sizeof(SDrawCheckGate) / sizeof(float)));
}

static inline void CheckDrawRoomEnd(SDrawRoom* room, SDrawRoom* end)
{
    if (end < room + 1)
        ModuleDebugBreak();
}

void ZCAMERA::DrawVisibleGeomsGates(ZRender* render)
{
    DrawDebugGeom(this, render);
    ZGROUP* root = GetDrawRoot(this);

    M33 matrix;
    V3 position, size = {1.0f, 1.0f, 1.0f};
    GetRootTM(matrix, position);
    ZROOM* rooms[256];
    unsigned int nr = g_pSysInterface->m_renderer->m_collision->GetInnerRoomsLst(
        rooms, rooms + 256, matrix, position, size);

    ClipPlaneBuffer planes;
    unsigned int count = GetDrawPlanes(m_planes, planes);

    // A room is appended for each accepted candidate. Swap out rejected
    // candidates before choosing the current room.
    char buffer[0x20000];
    SDrawRoom* begin = reinterpret_cast<SDrawRoom*>(buffer);
    SDrawRoom* end = reinterpret_cast<SDrawRoom*>(buffer + sizeof(buffer));
    SDrawRoom* limit = begin;
    for (unsigned int i = 0; i != nr; ++i)
    {
        if (end < limit + 1)
            break;
        ZROOM* room = rooms[i];
        vcpy(limit->position, position);
        mcpy(limit->matrix, matrix);
        room->GetLocalMatPos(limit->matrix, limit->position);
        if (room->Parent() && room->CheckPointInside(limit->position, 0.0f))
        {
            room->m_drawRoom = limit;
            limit->closedGateCount = 0;
            limit->gateCount = 0;
            limit->group = room;
            limit->planeCount = static_cast<unsigned short>(count);
            ++limit;
        }
        else
        {
            rooms[i] = rooms[nr - 1];
            --i;
            --nr;
        }
    }
    // Both traversal bounds are inclusive. An empty list leaves the
    // last-record cursor immediately before the first record.
    --limit;
    ZROOM* room;
    ZBaseGeom** range;
    SDrawRoom* next = begin;
    SDrawRoom* last = limit;
    FindCurrentRoom(rooms, nr);

    // Finish each layer before visiting rooms reached through its gates.
    bool found = false;
    while (next <= limit)
    {
        for (; next <= limit; ++next)
        {
            CheckDrawRoomEnd(next, end);
            if (next->group == root)
                found = true;
            last = GetLinkedRooms(next, last, end, planes, count, matrix, position);
        }
        limit = last;
    }
    for (next = begin; next <= last; ++next)
    {
        room = static_cast<ZROOM*>(next->group);
        room->m_drawRoom = 0;
        // Static lists are pairs. Dynamic lists later reuse the same
        // storage for individual geometry pointers.
        range = DrawRoomRange(next);
        next->rangeCount = (room->GetStaticPrimDrawGeomsListsRecur(range, range + 256) - range) >> 1;
        CheckAndDrawAllStaticPrimDrawGeomsInRoom(render, next);
        next->rangeCount = (room->GetStaticCustomDrawGeomsListsRecur(range, range + 256) - range) >> 1;
        CheckAndDrawAllStaticCustomDrawGeomsInRoom(render, next);
        AddAllStaticLightsInGroup(render, next->group, next->matrix, next->position);
        if (!next->gateCount || next->gateCount != next->closedGateCount)
        {
            if (room->m_attachedDrawRef)
            {
                ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(room->m_attachedDrawRef);
                if (geom && !(geom->Control() & (BaseGeomControl::TraversalMarker | BaseGeomControl::Hidden)))
                {
                    DrawGroup(render, static_cast<ZGROUP*>(geom->m_pExtraGeom));
                    geom->SetControlDirect(BaseGeomControl::TraversalMarker, 0);
                }
            }
        }
    }
    for (next = begin; next <= last; ++next)
    {
        room = static_cast<ZROOM*>(next->group);
        CheckDrawRoomEnd(next, end);
        range = DrawRoomRange(next);
        next->rangeCount = room->GetDynamicDrawGeomsLists(range, range + 256) - range;
        AddAllDynamicLightsInRoom(render, static_cast<ZROOM*>(next->group), next->matrix, next->position);
        CheckAndDrawAllDynamicGeomsInRoom(render, next);
    }

    // Unassigned dynamic geometry can still be submitted from the root.
    if (!found && root->IsDerivedFrom(ZROOM::TypeID) && end >= next + 1)
    {
        next->planeCount = static_cast<unsigned short>(count);
        next->gateCount = 0;
        next->closedGateCount = 0;
        next->group = root;
        vcpy(next->position, position);
        mcpy(next->matrix, matrix);
        float origin[3];
        const float* plane = planes;
        float* localPlane = next->planes;
        for (i = 0; i != count; ++i, plane += 4, localPlane += 4)
        {
            vmmul(localPlane, plane, next->matrix);
            vaddscalar(origin, next->position, localPlane, -plane[3]);
            localPlane[3] = -(origin[0] * localPlane[0] + (origin[1] * localPlane[1] + origin[2] * localPlane[2]));
        }
        range = DrawRoomRange(next);
        next->rangeCount = static_cast<ZROOM*>(root)->GetDynamicDrawGeomsListsNoRoomAssignGeoms(
            range, range + 256) - range;
        CheckAndDrawAllDynamicGeomsInRoom(render, next);
        last = next;
    }
    for (next = begin; next <= last; ++next)
    {
        CheckDrawRoomEnd(next, end);
        range = DrawRoomRange(next);
        for (i = 0; i != next->rangeCount; ++i)
            (*range++)->SetControlDirect(0, BaseGeomControl::TraversalMarker);
        room = static_cast<ZROOM*>(next->group);
        if (room->m_attachedDrawRef)
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(room->m_attachedDrawRef);
            if (geom)
                geom->SetControlDirect(0, BaseGeomControl::TraversalMarker);
        }
    }
}

void ZCAMERA::DrawGeoms(ZRender* render)
{
    int flags = m_flags;
    render->BeginCamera(this, 0);
    if (m_flags & ZCAMERA::IgnoreGates)
    {
        m_room = 0;
        DrawVisibleGeoms(render);
    }
    else
        DrawVisibleGeomsGates(render);
    UpdateAlwaysDrawGeoms(render);
    render->EndCamera();
    m_flags = flags;
}

void ZCAMERA::DrawGroup(ZRender* render, ZGROUP* group)
{
    if (!group->IsDerivedFrom(ZROOM::TypeID))
        ModuleDebugBreak();

    SDrawRoom room;
    room.group = group;
    room.closedGateCount = 0;
    room.gateCount = 0;
    room.planeCount = 0;
    room.rangeCount = 0;
    ClipPlaneBuffer source;
    unsigned int count = m_planes.GetClipPlanes(source);
    float* dest = room.planes;
    for (unsigned int i = 0; i != count; ++i)
    {
        CopyClipPlane(dest, source, i);
        NormalizeClipPlane(dest);
        if (dest[2] > REH2_CLIP_AXIS_LIMIT)
            continue;
        dest[3] = -dest[3];
        dest += 4;
        ++room.planeCount;
    }
    GetRootTM(room.matrix, room.position);
    group->GetLocalMatPos(room.matrix, room.position);
    DrawVisibleGeomsRecur(render, group, room.planes, count - 1, room.matrix, room.position);
}

void ZCAMERA::ActivateCam()
{
    if (!(m_flags & ZCAMERA::Active))
    {
        if (g_pSysInterface->m_currentRender)
            g_pSysInterface->m_currentRender->m_cameraChanged = true;
        m_flags |= ZCAMERA::Active;
    }
}

void ZCAMERA::DeactivateCam()
{
    if (m_flags & ZCAMERA::Active)
    {
        if (g_pSysInterface->m_currentRender)
            g_pSysInterface->m_currentRender->m_cameraChanged = true;
        m_flags &= ~ZCAMERA::Active;
    }
}

void ZCAMERA::SetCameraListPrio(float priority)
{
    m_priority = (int)priority;
    for (ZRender* render = g_pSysInterface->m_currentRender; render; render = render->m_previous)
        if (render->ChkCamera(this))
            render->SetCameraPrio(this, priority);
}

void ZCAMERA::Update(ZRender* render, BlkMem*)
{
    SetCam6ClipPlanes(m_fieldOfView, m_nearDistance, m_viewDistance,
                      render->GetSizeX(), render->GetSizeY(), render->PixelAspectXY());
    if (m_previousLightMultiplier != m_lightMultiplier)
    {
        m_previousLightMultiplier = m_lightMultiplier;
        render->m_forceLightUpdate = true;
    }
    render->m_lightMultiplier = m_lightMultiplier;
    render->m_forceLightUpdate |= m_forceLightUpdate;
    m_forceLightUpdate = false;
    render->m_nightVision = m_nightVision;
    DrawGeoms(render);
    render->m_forceLightUpdate = false;
}

ZGEOM* ZCAMERA::GetCameraRoot()
{
    if (m_root)
    {
        ZGEOM* root = g_pSysInterface->m_engine->GeomRefToPtr(m_root);
        if (root)
            return root;
    }
    return g_pSysInterface->m_engine->m_pRoot;
}

ZROOM* ZCAMERA::CurrentRoom()
{
    if (m_room)
        return m_room;
    return g_pSysInterface->m_engine->m_pRoot;
}

void ZCAMERA::SetCurrentRoomHint(ZROOM* room)
{
    m_roomHint = room;
}

ZROOM* ZCAMERA::GetCurrentRoomHint()
{
    return m_roomHint;
}

bool ZCAMERA::GetScreenSelect(SScreenSelect* result, bool, unsigned int mask, float offset)
{
    COLI hit;
    vset(hit.lp, 0.0f, 0.0f, m_nearDistance + offset);
    GetRootPoint(hit.lp);
    vset(hit.ln, 0.0f, 0.0f, m_viewDistance);
    GetRootVect(hit.ln);
    hit.m_bBothSides = false;
    if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(&hit, GT_StdObjs, mask, -1, true, true) &&
        g_pSysInterface->m_engine->GeomRefToBasePtr(hit.ColiRef))
    {
        vcpy(result->p0, hit.cp);
        result->rGeom = hit.ColiRef;
        return true;
    }
    vadd(result->p0, hit.lp, hit.ln);
    return false;
}

bool ZCAMERA::Save(ZSaveGame* save)
{
    if (!ZGEOM::Save(save))
        return false;
    *save << m_alwaysDrawCount;
    for (unsigned int i = 0; i < m_alwaysDrawCount; ++i)
        *save << g_pSysInterface->m_engine->GeomPtrToRef(m_alwaysDraw[i]->m_pExtraGeom);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_room);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_roomHint);
    *save << m_root;
    *save << m_clearMode;
    *save << m_unknown_0030;
    *save << m_unknown_0034;
    *save << m_projection;
    *save << m_flags;
    *save << m_priority;
    *save << m_viewSize[0];
    *save << m_viewSize[1];
    *save << m_scale;
    *save << m_fieldOfView;
    *save << m_targetLen;
    *save << m_nearDistance;
    *save << m_viewDistance;
    *save << m_backColor;
    *save << m_fog[0];
    *save << m_fog[1];
    *save << m_planes.m_lNrActiveClipPlanes;
    save->Add(m_planes.m_ActiveClipPlanes, sizeof(m_planes.m_ActiveClipPlanes));
    save->Add(m_planes.m_ClipPlanes, sizeof(m_planes.m_ClipPlanes));
    *save << m_shadowsEnabled;
    *save << m_viewport[0];
    *save << m_viewport[1];
    *save << m_viewport[2];
    *save << m_viewport[3];
    *save << m_aspect;
    *save << m_lightMultiplier;
    *save << m_forceLightUpdate;
    *save << (int)m_nightVision;
    return true;
}

bool ZCAMERA::Load(ZLoadGame* load)
{
    if (!ZGEOM::Load(load))
        return false;
    *load >> m_alwaysDrawCount;
    unsigned int ref;
    unsigned int i;
    for (i = 0; i < m_alwaysDrawCount; ++i)
    {
        *load >> ref;
        m_alwaysDraw[i] = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    }
    *load >> ref;
    m_room = static_cast<ZROOM*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> ref;
    m_roomHint = static_cast<ZROOM*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> m_root;
    *load >> m_clearMode;
    *load >> m_unknown_0030;
    *load >> m_unknown_0034;
    *load >> m_projection;
    *load >> m_flags;
    *load >> m_priority;
    *load >> m_viewSize[0];
    *load >> m_viewSize[1];
    *load >> m_scale;
    *load >> m_fieldOfView;
    *load >> m_targetLen;
    *load >> m_nearDistance;
    *load >> m_viewDistance;
    *load >> m_backColor;
    *load >> m_fog[0];
    *load >> m_fog[1];
    *load >> m_planes.m_lNrActiveClipPlanes;
    load->Get(m_planes.m_ActiveClipPlanes, sizeof(m_planes.m_ActiveClipPlanes));
    load->Get(m_planes.m_ClipPlanes, sizeof(m_planes.m_ClipPlanes));
    *load >> m_shadowsEnabled;
    *load >> m_viewport[0];
    *load >> m_viewport[1];
    *load >> m_viewport[2];
    *load >> m_viewport[3];
    *load >> m_aspect;
    *load >> m_lightMultiplier;
    m_previousLightMultiplier = -1.0f;
    *load >> m_forceLightUpdate;
    *load >> i;
    m_nightVision = i;
    return true;
}

void ZCAMERA::ForceLightUpdate()
{
}

ZCAMERA* ZCAMERA::GetActiveCamera()
{
    CMAINCAMERACONTROL* control = static_cast<CMAINCAMERACONTROL*>(FindEvent("MainCameraControl"));
    return control ? control->GetCamera() : 0;
}

char* ZCameraParameters =
    "double Near=0.1;"
    "double Far=3000;"
    "int32 BackCol[3]={1,2,3};"
    "double m_TargetLen;"
    "double FOV;"
    "int32 TargetWindow=0;"
    "int32 TargetSubWindow=0;"
    "int32 WindowListPri=1000;"
    "enum Aspect={NORMAL,WIDESCREEN,PANAVISION};"
    "BOOL bFogEnabled=true;"
    "float fFogNear=0;"
    "float fFogFar=0;"
    "BOOL bDisableGates=false;"
    "float winpos[4]={0.0,0.0,1.0,1.0};"
    "bool RenderShadows=false;";
