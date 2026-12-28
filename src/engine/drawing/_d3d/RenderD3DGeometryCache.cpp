#include "RenderD3DPch.h"
#include "engine/zstdlib/offsetalloc.h"
#include "engine/geomsextend/zlnkobj.h"
#include "engine/drawing/renderbase_inline.h"
#include "RenderD3DMeshRanges.h"
#include "RenderD3DFrameRecord.h"
#include "RenderD3DFrameRecord.inl"
#include "RenderD3DDrawOrder.h"
#include "RenderD3DMeshLOD.h"
#include <string.h>
#include "engine/drawing/_wintel/renderd3d/renderwinteld3ddraw.h"
#include "RenderD3DProjection.h"
#include "RenderD3DTextureObject.h"
#include "RenderD3DTextureStage.h"
#include "RenderD3DMeshVertex.h"
#include "RenderD3DDrawMode.h"
#include "RenderD3DFrameAnimation.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/prims.h"
#include "engine/drawing/zbonemodifybase.h"
#include "engine/geomsbase/zlight.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/smoothstep.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/reftab.h"
#include "RenderD3DGpuBuffers.h"
#include "RenderD3DSubmissionLights.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/geomsextend/ziklnkobj.h"
#include "engine/drawing/packedcolor.h"

ZDrawBaseGeomsD3D::ZDrawBaseGeomsD3D(unsigned int pages, unsigned int pageVertices,
    unsigned int skinnedVertices, unsigned int indices)
    : m_pageVertices(pageVertices), m_pageCount(pages),
      m_indexCount(indices), m_skinnedVertexCount(skinnedVertices)
{
    m_pages = new ZOffsetAlloc*[m_pageCount];
    for (unsigned int i = 0; i < m_pageCount; ++i)
        m_pages[i] = new ZOffsetAlloc(1, pageVertices, 0x400);
    m_indices = new ZOffsetAlloc(1, m_indexCount, 0x400);
    m_skinnedVertices = new ZOffsetAlloc(1, skinnedVertices, 0x100);
    m_ranges = new ZOffsetAlloc(4, RangeBytes, 0x400);
    m_rangeData = new unsigned char[RangeBytes];
    memset(m_shared, 0, sizeof(m_shared));
    m_removedLifetimeFrames = 10;
    m_queueLifetimeFrames = 10;
}

ZDrawBaseGeomsD3D::~ZDrawBaseGeomsD3D()
{
    for (unsigned int i = 0; i < m_pageCount; ++i)
        delete m_pages[i];
    delete[] m_pages;
    delete m_indices;
    delete m_skinnedVertices;
    delete m_ranges;
    delete[] m_rangeData;
}

void ZDrawBaseGeomsD3D::Reset()
{
    ZDrawBaseGeoms::Reset();
    for (unsigned int i = 0; i < m_pageCount; ++i)
        m_pages[i]->Reset(1, m_pageVertices);
    m_skinnedVertices->Reset(1, m_skinnedVertexCount);
    m_ranges->Reset(4, RangeBytes);
    memset(m_shared, 0, sizeof(m_shared));
}

void ZDrawBaseGeomsD3D::ChangePrim(ZBaseGeom* descriptor,
    unsigned int value)
{
    ZDrawBaseGeoms::ChangePrim(descriptor, value);
    ZDrawEntry* record = this->GetDrawEntry(descriptor);
    unsigned char mode = record->m_lLODLevel;
    RemoveBaseGeom(descriptor);
    Notify(descriptor, mode, 0);
}

void ZDrawBaseGeomsD3D::Enter(ZBaseGeom* descriptor)
{
    ZDrawBaseGeoms::Enter(descriptor);
    EnterRetry(descriptor);
}

void ZDrawBaseGeomsD3D::EnterLOD(ZBaseGeom* geom)
{
    ZDrawBaseGeoms::EnterLOD(geom);
    ZDrawEntry* entry = GetDrawEntry(geom);
    if (entry->m_lPrimType != SPrimHeader::Strip)
        return;
    unsigned int prim = geom->Prim();
    if (!prim)
        return;
    unsigned char* buffer = g_pSysInterface->m_renderer->m_primBuffer;
    ZRenderD3DMeshRanges* meshes = entry->meshes;
    if (!meshes)
        return;

    unsigned int oldMask = MeshLOD::Mask(entry->m_lLODLevel);
    unsigned int newMask = MeshLOD::Mask(entry->m_lWantedLODLevel);
    unsigned int handle = prim;
    do
    {
        ZRenderD3DMeshRecord* record = reinterpret_cast<ZRenderD3DMeshRecord*>(buffer + handle);
        ZRenderD3DMeshRanges* mesh = meshes + record->lSubPrimNr;
        unsigned int mask = record->lLODControl;
        if ((mask & newMask) && !(mask & oldMask))
        {
            if (!AllocateMeshRanges(record, mesh))
            {
                ReleaseRecordRanges(entry, prim);
                entry->m_lSize = ZDrawEntry::RetryAllocation;
                return;
            }
        }
        else if (!(mask & newMask) && (mask & oldMask))
            ReleaseMeshRanges(mesh, true);
        handle = record->lNextPrim;
    } while (handle);
    geom->SetUpdateLight(true);
}

// The free paths keep the two allocator calls separate. The upload
// and draw paths decode a page number before indexing their arrays.
inline void ZDrawBaseGeomsD3D::FreePageVertices(unsigned int start, unsigned int size)
{
    if (start > m_pageVertices)
        m_pages[start >> 16]->Free(start & 0xffff, size);
    else
        m_pages[0]->Free(start, size);
}

void ZDrawBaseGeomsD3D::ReleaseMeshRanges(ZRenderD3DMeshRanges* mesh, bool defer)
{
    if (mesh->vertexStart)
    {
        unsigned int start = mesh->vertexStart;
        unsigned int count = mesh->vertexCount;
        if (defer && !m_deferredVertices.Full())
        {
            ZRenderD3DCacheQueue::Entry& entry = m_deferredVertices.Push();
            entry.frame = g_pSysInterface->m_renderPasses + ZRenderD3DCacheQueue::ReleaseDelay;
            entry.start = start;
            entry.size = count;
        }
        else
            FreePageVertices(start, count);
        mesh->vertexStart = 0;
    }

    if (mesh->indices)
    {
        if (mesh->indices->start)
        {
            if (defer && !m_deferredIndices.Full())
            {
                ZRenderD3DCacheQueue::Entry& entry = m_deferredIndices.Push();
                entry.frame = g_pSysInterface->m_renderPasses + ZRenderD3DCacheQueue::ReleaseDelay;
                entry.start = mesh->indices->start & ~ZRenderD3DIndexRange::NeedsUpload;
                entry.size = mesh->indexCount;
            }
            else
                m_indices->Free(mesh->indices->start & ~ZRenderD3DIndexRange::NeedsUpload, mesh->indexCount);
        }
        delete mesh->indices;
        mesh->indices = 0;
    }
}

bool ZDrawBaseGeomsD3D::AllocateMeshRanges(ZRenderD3DMeshRecord* record, ZRenderD3DMeshRanges* mesh)
{
    unsigned char* buffer = g_pSysInterface->m_renderer->m_primBuffer;
    // Device startup constructs the cache with one or two pages.
    int start;
    unsigned int vertices = record->lNrEntries;
    for (unsigned int page = 0; page < m_pageCount; ++page)
    {
        start = m_pages[page]->Alloc(vertices, true);
        if (start != -1)
        {
            start |= page << 16;
            break;
        }
    }
    if (start == -1)
        return false;
    mesh->vertexStart = start;
    mesh->vertexCount = record->lNrEntries;

    unsigned short* data = record->Indices(buffer);
    unsigned int count = *data++;
    mesh->stripCount = count;
    mesh->indices = new ZRenderD3DIndexRange[count];
    unsigned int total = 0;
    for (unsigned int i = 0; i < count; ++i)
    {
        unsigned int length = *data;
        total += length;
        mesh->indices[i].count = length;
        data += length + 1;
    }
    mesh->indexCount = total;
    start = m_indices->Alloc(total, true);
    if (start == -1)
    {
        mesh->indices->start = 0;
        return false;
    }
    unsigned int position = start;
    for (unsigned int j = 0; j < count; ++j)
    {
        mesh->indices[j].start = position | ZRenderD3DIndexRange::NeedsUpload;
        position += mesh->indices[j].count;
    }
    return true;
}

void ZDrawBaseGeomsD3D::EnterRetry(ZBaseGeom* geom)
{
    ZDrawBaseGeoms::EnterRetry(geom);
    ZDrawEntry* entry = GetDrawEntry(geom);
    entry->m_pMemory = 0;
    entry->starts = 0;
    entry->meshCount = 0;
    entry->meshes = 0;
    unsigned int prim = geom->Prim();
    if (!prim)
        return;

    unsigned char* buffer = g_pSysInterface->m_renderer->m_primBuffer;
    ZRenderD3DMeshRecord* record = reinterpret_cast<ZRenderD3DMeshRecord*>(buffer + prim);
    if (record->lType != SPrimHeader::Strip && record->lType != SPrimHeader::Bones)
        return;
    entry->m_lPrimType = static_cast<unsigned char>(record->lType);
    if (record->lType == SPrimHeader::Bones)
    {
        entry->m_pBones = 0;
        AllocateLinkedRanges(geom);
        return;
    }
    if (geom->ListId() == ~0u || !geom->ListId())
        return;
    if (g_pSysInterface->m_renderer->m_hitman2 && !g_pSysInterface->m_currentRender->m_cutSequenceLights)
    {
        if (geom->Control() & BaseGeomControl::DynamicOrOwnerDraw)
            return;
    }
    else if (geom->Control() & BaseGeomControl::OwnerDraw)
        return;

    unsigned int count = 0;
    unsigned int handle = prim;
    do
    {
        record = reinterpret_cast<ZRenderD3DMeshRecord*>(buffer + handle);
        if (count < record->lSubPrimNr)
            count = record->lSubPrimNr;
        handle = record->lNextPrim;
    } while (handle);
    ++count;
    ZRenderD3DMeshRanges* meshes = new ZRenderD3DMeshRanges[count];
    memset(meshes, 0, count * sizeof(*meshes));
    entry->meshCount = count;
    entry->meshes = meshes;
    unsigned int mask = MeshLOD::Mask(entry->m_lLODLevel);
    handle = prim;
    do
    {
        record = reinterpret_cast<ZRenderD3DMeshRecord*>(buffer + handle);
        if (record->lLODControl & mask)
        {
            ZRenderD3DMeshRanges* mesh = meshes + record->lSubPrimNr;
            if (!AllocateMeshRanges(record, mesh))
            {
                ReleaseRecordRanges(entry, prim);
                entry->m_lSize = ZDrawEntry::RetryAllocation;
                return;
            }
        }
        handle = record->lNextPrim;
    } while (handle);
    geom->SetControl(BaseGeomControl::LightingDirty, 0);
}

void ZDrawBaseGeomsD3D::AllocateLinkedRanges(ZBaseGeom* geom)
{
    ZDrawEntry* entry = GetDrawEntry(geom);
    unsigned int prim = geom->Prim();
    unsigned char* buffer = g_pSysInterface->m_renderer->m_primBuffer;
    ZRenderD3DSkinnedMesh* mesh = reinterpret_cast<ZRenderD3DSkinnedMesh*>(buffer + prim);
    unsigned int bytes = mesh->m_boneCount * (sizeof(ZBone) + sizeof(ZBlendBone));
    entry->m_pBones = reinterpret_cast<ZBone*>(new unsigned char[bytes]);
    CreateDefaultBones(entry->m_pBones, static_cast<ZLNKOBJ*>(geom->GetGeom()));

    unsigned int available = 0;
    for (unsigned int i = 1; i < MaxSharedRanges; ++i)
    {
        if (m_shared[i].prim == prim)
        {
            ++m_shared[i].references;
            entry->shared = &m_shared[i];
            return;
        }
        if (!available && !m_shared[i].prim)
            available = i;
    }

    unsigned int vertices = 0;
    unsigned int count = 0;
    unsigned int handle = prim;
    while (handle)
    {
        ZRenderD3DMeshRecord* record = reinterpret_cast<ZRenderD3DMeshRecord*>(buffer + handle);
        vertices += record->lNrEntries;
        ++count;
        handle = record->lNextPrim;
    }
    entry->rangeBytes = count * sizeof(unsigned int);
    int offset = m_ranges->Alloc(entry->rangeBytes, true);
    if (offset == -1)
    {
        entry->m_lSize = ZDrawEntry::RetryAllocation;
        return;
    }
    entry->starts = reinterpret_cast<unsigned int*>(m_rangeData + offset);
    entry->m_lSize = vertices;
    int start = m_skinnedVertices->Alloc(vertices, true);
    if (start == -1)
    {
        ReleaseRecordRanges(entry, prim);
        entry->m_lSize = ZDrawEntry::RetryAllocation;
        return;
    }
    entry->vertexStart = start;
    unsigned int position = start;
    handle = prim;
    while (handle)
    {
        ZRenderD3DMeshRecord* record = reinterpret_cast<ZRenderD3DMeshRecord*>(buffer + handle);
        entry->starts[record->lSubPrimNr] = position;
        position += record->lNrEntries;
        handle = record->lNextPrim;
    }

    m_shared[available].prim = prim;
    ++m_shared[available].references;
    m_shared[available].vertexCount = entry->m_lSize;
    m_shared[available].vertexStart = entry->vertexStart;
    m_shared[available].byteCount = entry->rangeBytes;
    m_shared[available].starts = entry->starts;
    m_shared[available].needsUpload = 1;
    entry->shared = &m_shared[available];
    geom->SetControl(BaseGeomControl::LightingDirty, 0);
}

void ZDrawBaseGeomsD3D::ReleaseRecordRanges(ZDrawEntry* record, unsigned int)
{
    if (record->m_lPrimType == SPrimHeader::Bones)
    {
        ZRenderD3DSharedRanges* shared = record->shared;
        if (!--shared->references)
        {
            m_skinnedVertices->Free(shared->vertexStart, shared->vertexCount);
            m_ranges->Free(reinterpret_cast<unsigned char*>(shared->starts) - m_rangeData, shared->byteCount);
            memset(shared, 0, sizeof(*shared));
        }
        if (record->m_pBones)
            delete[] reinterpret_cast<unsigned char*>(record->m_pBones);
        record->m_pBones = 0;
    }
    record->m_pMemory = 0;
    record->starts = 0;
    if (record->meshCount)
    {
        ZRenderD3DMeshRanges* mesh = record->meshes;
        for (unsigned int i = 0; i < record->meshCount; ++i)
            ReleaseMeshRanges(&mesh[i], false);
        delete[] record->meshes;
        record->meshes = 0;
    }
    record->meshCount = 0;
}

void ZDrawBaseGeomsD3D::Leave(ZDrawEntry* record)
{
    unsigned int prim = 0;
    if (record->m_pBaseGeom)
        prim = record->m_pBaseGeom->Prim();
    ReleaseRecordRanges(record, prim);
    ZDrawBaseGeoms::Leave(record);
}

bool ZDrawBaseGeomsD3D::Update()
{
    while (!m_deferredVertices.Empty() &&
           m_deferredVertices.Front().frame < g_pSysInterface->m_renderPasses)
    {
        ZRenderD3DCacheQueue::Entry& entry = m_deferredVertices.Front();
        unsigned int start = entry.start;
        unsigned int size = entry.size;
        FreePageVertices(start, size);
        m_deferredVertices.Pop();
    }
    while (!m_deferredIndices.Empty() &&
           m_deferredIndices.Front().frame < g_pSysInterface->m_renderPasses)
    {
        ZRenderD3DCacheQueue::Entry& entry = m_deferredIndices.Front();
        m_indices->Free(entry.start, entry.size);
        m_deferredIndices.Pop();
    }
    return ZDrawBaseGeoms::Update();
}

// Only the Windows shadow pass calls this pair. Shift takes bottom
// before top and passes them in the opposite order to Build.
struct ShadowProjection : D3DMATRIX
{
    void Build(float left, float right, float top, float bottom, float nearZ, float farZ);
    void Shift(float left, float right, float bottom, float top, float nearZ, float farZ,
               float offsetX, float offsetY, float width, float height);
};

void ShadowProjection::Build(float left, float right, float top, float bottom, float nearZ, float farZ)
{
    float q = farZ / (farZ - nearZ);
    _11 = 2.0f * nearZ / (right - left);
    _12 = 0;
    _13 = 0;
    _14 = 0;
    _21 = 0;
    _22 = 2.0f * nearZ / (top - bottom);
    _23 = 0;
    _24 = 0;
    _31 = (left + right) / (right - left);
    _32 = (top + bottom) / (top - bottom);
    _33 = q;
    _34 = 1;
    _41 = 0;
    _42 = 0;
    _43 = -(nearZ * q);
    _44 = 0;
    _31 -= (left + right) * _11;
    _32 -= (top + bottom) * _22;
}

void ShadowProjection::Shift(float left, float right, float bottom, float top, float nearZ, float farZ,
                             float offsetX, float offsetY, float width, float height)
{
    float dx = -((right - left) / width * offsetX);
    float dy = -((top - bottom) / height * offsetY);
    Build(left + dx, right + dx, top + dy, bottom + dy, nearZ, farZ);
}

void ZRenderD3DResource::BeginShadows()
{
    if (!g_renderSceneDisabled)
    {
        m_device->GetRenderTarget(&m_savedRenderTarget);
        m_device->GetDepthStencilSurface(&m_savedDepthStencil);
        ResetState();
        g_shadowCount = 0;
        m_shadowMode = true;
    }
}

template<class T>
static __forceinline float GetShadowAttenuation(const T* light, const float* lightPosition,
    const float* center, float* eye, float* direction, float* viewAxes, float& range)
{
    vcpy(eye, lightPosition);
    vsub(direction, center, eye);
    createmat(viewAxes, direction, 0);
    range = light->fFarRange;
    return (range - vlen(direction)) / range;
}

void ZRenderD3DResource::AddShadow(ZBaseGeom* camera, ZBaseGeom* source, ZBaseGeom* caster,
    ZBaseGeom** receivers, unsigned int receiverCount)
{
    if (g_renderSceneDisabled)
        return;
    m_sceneCamera = 0;

    SDrawOrderEntry entries[64];
    D3DXVECTOR3 from;
    float cameraPoint[3];
    if (caster->DrawId())
    {
        ZDrawEntry* draw = m_cache->GetDrawEntry(caster->DrawId());
        // AddShadow stops at 15 even though the device owns 16 textures.
        if (!draw->m_pBones || g_shadowCount == 15)
            return;
        if (static_cast<ZLIGHT*>(source->GetGeom())->EffectLight())
            return;
        if (!caster->GetGeom()->IsDerivedFrom(ZIKLNKOBJ::TypeID))
            return;

        unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
        SPrimLight* light = reinterpret_cast<SPrimLight*>(base + source->Prim());
        float casterMatrix[9], casterPosition[3], center[3];
        caster->GetRootTM(casterMatrix, casterPosition);
        ZLNKOBJ* owner = static_cast<ZLNKOBJ*>(caster->GetGeom());
        vcpy(center, caster->Cen());
        vmmul(center, casterMatrix);
        vadd(center, casterPosition);

        float lightMatrix[9], lightPosition[3];
        source->GetRootTM(lightMatrix, lightPosition);
        vcpy(cameraPoint, center);
        camera->GetLocalPoint(cameraPoint);
        float strength = (2000.0f - vlen(cameraPoint)) * 0.001f;
        if (m_cutSequenceCount)
            strength = 1.0f;
        else
        {
            if (strength < 0.0f)
                return;
            if (strength > 1.0f)
                strength = 1.0f;
        }

        float eye[3], direction[3], viewAxes[9], range, attenuation;
        if (light->lLightType == SPrimLight::Omni)
        {
            attenuation = GetShadowAttenuation(static_cast<SPrimLightOmni*>(light),
                lightPosition, center, eye, direction, viewAxes, range);
        }
        else if (light->lLightType == SPrimLight::Directional)
        {
            vcpy(direction, lightMatrix);
            vaddscalar(eye, center, direction, -5000.0f);
            createmat(viewAxes, direction, 0);
            range = 10000.0f;
            attenuation = 1.0f;
        }
        else if (light->lLightType == SPrimLight::Spot)
        {
            attenuation = GetShadowAttenuation(static_cast<SPrimLightSpot*>(light),
                lightPosition, center, eye, direction, viewAxes, range);
        }
        else if (light->lLightType == SPrimLight::SpotSquare)
        {
            attenuation = GetShadowAttenuation(static_cast<SPrimLightSpotSquare*>(light),
                lightPosition, center, eye, direction, viewAxes, range);
        }
        else
        {
            ModuleDebugBreak();
            // The unexpected light path leaves the view and range unset.
            attenuation = strength;
        }
        strength *= attenuation;
        if (strength < 0.0f)
            return;

        ZRenderD3DTextureObject* shadow = m_shadowTextures[g_shadowCount];
        if (!shadow->GetTexture())
            return;
        unsigned int width = shadow->m_width, height = shadow->m_height;
        vcpy(&shadow->m_position.x, eye);
        shadow->m_range = range;
        IDirect3DSurface8* surface;
        shadow->GetTexture()->GetSurfaceLevel(0, &surface);
        m_device->SetRenderTarget(surface, 0);
        m_device->SetRenderState(D3DRS_ZENABLE, FALSE);
        D3DVIEWPORT8 viewport = { 0, 0, width, height };
        m_device->SetViewport(&viewport);
        m_device->Clear(0, 0, D3DCLEAR_TARGET, 0, 1.0f, 0);
        if (FAILED(m_device->BeginScene()))
        {
            ModuleDebugBreak();
        }

        g_pRenderDevice = m_device;
        m_inScene = 1;
        vset(&from.x, eye[0], eye[1], eye[2]);
        D3DXVECTOR3 at(center[0], center[1], center[2]);
        D3DXVECTOR3 up(viewAxes[3], viewAxes[4], viewAxes[5]);
        D3DXMATRIX view;
        D3DXMatrixLookAtLH(&view, &from, &at, &up);
        shadow->m_view = view;

        // The device projection includes a half-texel shift. The saved one does not.
        ShadowProjection projection;
        {
            float plane[4], localPosition[3];
            {
                float localMatrix[9];
                vcpy(localPosition, casterPosition);
                mcpy(localMatrix, casterMatrix);
                vsub(localPosition, eye);
                vmtmul(localPosition, viewAxes);
                mmtmul(localMatrix, viewAxes);
                owner->CalcShadowProjectPlane(plane, localMatrix, localPosition);
            }
            float left = plane[0], right = plane[1], bottom = plane[2], top = plane[3];
            projection.Shift(left, right, bottom, top, 1.0f, range, 0.5f, 0.5f, width, height);
            m_device->SetTransform(D3DTS_PROJECTION, &projection);
            projection.Shift(left, right, bottom, top, 1.0f, range, 0, 0, width, height);
            static_cast<D3DMATRIX&>(shadow->m_projection) = projection;
        }

        {
            D3DXMATRIX bias;
            D3DXMatrixIdentity(&bias);
            bias._11 = 0.5f;
            bias._22 = -0.5f;
            bias._33 = 0.0f;
            bias._42 = bias._41 = 0.5f;
            bias._43 = 1.0f;
            shadow->m_bias = bias;
        }

        float forward[3], side[3];
        vsub(forward, center, eye);
        vcross(side, &up.x, forward);
        vadd(side, &at.x);
        forward[1] = 0;
        vnorm(forward);
        vaddscalar(side, forward, -25.0f);
        vaddscalar(&at.x, forward, -25.0f);
        D3DXVECTOR3 other(side[0], side[1], side[2]);
        D3DXMATRIX sideView;
        D3DXMatrixLookAtLH(&sideView, &other, &at, &up);
        shadow->m_sideView = sideView;

        m_enabledFeatures = 0;
        SetLightingState(FALSE);
        SetFogState(FALSE);
        if (g_renderState.cullEnabled)
        {
            g_renderState.cullEnabled = FALSE;
            g_pRenderDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        }

        // Subtract weighted backlighting from the directional lights.
        ZBaseGeom* environment[8];
        unsigned char weights[8];
        ZBaseGeom* parent = caster->GetDynamicParent();
        unsigned int count = parent->GetEnvironmentLights(environment, weights, 8, true);
        float color[4] = {0, 0, 0, 1};
        for (unsigned int i = 0; i < count; ++i)
        {
            ZBaseGeom* node = environment[i];
            if (node->Control() & BaseGeomControl::Invisible)
                continue;
            unsigned int handle = node->Prim();
            SPrimLight* prim = static_cast<SPrimLight*>(
                g_pSysInterface->m_renderer->m_frame->GetPrimData(handle));
            if (prim->lLightType != SPrimLight::Directional)
                continue;
            const unsigned int& packed = static_cast<SPrimLightDirectional*>(prim)->lDiffuseColorBack;
            float rgb[3];
            rgb[0] = int((packed >> 16) & 255);
            rgb[1] = int((packed >> 8) & 255);
            rgb[2] = packed & 255;
            vaddscalar(color, rgb, weights[i] * (1.0f / 255.0f));
        }
        color[0] = (255.0f - color[0]) * strength;
        color[1] = (255.0f - color[1]) * strength;
        color[2] = (255.0f - color[2]) * strength;
        m_device->SetRenderState(D3DRS_TEXTUREFACTOR,
            D3DCOLOR_ARGB(255, int(color[0]), int(color[1]), int(color[2])));
        SetStageColor(0, D3DTOP_SELECTARG1, D3DTA_TFACTOR, D3DTA_DIFFUSE);
        SetStageAlpha(0, D3DTOP_SELECTARG1, D3DTA_TFACTOR, D3DTA_DIFFUSE);

        {
            // Build one list of caster meshes at the selected shadow LOD.
            SDrawOrderEntry* head;
            m_activeDrawLists = m_drawLists;
            m_activeDrawLists->PrimType[SPrimHeader::Strip].lNumData = 0;
            m_activeDrawLists->PrimType[SPrimHeader::Strip].lLowDrawOrders = 0;
            m_activeDrawLists->PrimType[SPrimHeader::Strip].lNumDrawOrders = 0;
            m_drawLists->lNumPrims = 0;
            m_drawLists->lNumDataBlock = 0;
            m_drawLists->lNumData = 0;

            mmtmul(casterMatrix, viewAxes);
            vsub(casterPosition, eye);
            vmtmul(casterPosition, viewAxes);
            float origin[3];
            {
                float axes[9], position[3];
                mcpy(axes, casterMatrix);
                vcpy(position, casterPosition);
                caster->GetCen(origin);
                float radius = caster->GetRadius();

                SDrawOrderEntryData data;
                mcpy(data.m, axes);
                vcpy(data.p, position);
                vcpy(data.c, origin);
                data.r = radius;
                data.lMainPrim = caster->Prim();
                data.lEnvironmentLightDrawId = m_environmentLightDrawId;
                data.SetDrawIds(caster);
                head = 0;

                SDrawOrderList list;
                list.pDrawOrderEntry = &head;
                list.lLowDrawOrders = 0;
                list.lNumDrawOrders = 0;
                list.lNumData = 1;
                list.pDataBuffer[0] = &data;
                ZLNKOBJ* attached = static_cast<ZLNKOBJ*>(caster->GetGeom());
                SPrimStrips* record =
                    reinterpret_cast<SPrimStrips*>(base + data.lMainPrim);
                ZBoneModifyBase* modifier = attached->GetBoneModifier();
                unsigned int level = 0;
                if (!m_cutSequenceCount)
                    level = modifier->GetShadowDrawLODLevel();
                const ZRenderD3DPackedWord* meshes = MeshLOD::MeshList(base, record, level);
                unsigned int meshCount = meshes++->value;
                for (unsigned int j = 0; j != meshCount; ++j)
                {
                    SPrimStrips* mesh =
                        reinterpret_cast<SPrimStrips*>(base + meshes++->value);
                    if (list.lNumDrawOrders < 1)
                        list.lNumDrawOrders = 1;
                    SDrawOrderEntry* entry = &entries[j];
                    REH2_PUSH_BUCKET(&list, 0, entry, &data, mesh);
                }
                m_primitiveCount += meshCount;
                FlushPrimsBones(&list);
                modifier->DrawAttachedGeoms(attached, this, 0, draw->m_pBones, data.m,
                    data.p, data.lMainPrim, data.lights);
                if (m_activeDrawLists->PrimType[SPrimHeader::Strip].lNumData)
                {
                    SortByTexture(m_activeDrawLists->PrimType);
                    FlushPrimsStrip(m_activeDrawLists->PrimType);
                }
            }
        }
        // Draw the two transparent edge loops when border addressing is absent.
        if (!(m_caps.TextureAddressCaps & D3DPTADDRESSCAPS_BORDER))
        {
            SetModelView(0, 0, 0, 0);
            ZRenderD3DProjection frame;
            frame.Orthographic(0, width - 1, 0, height - 1, -5.0f, 5.0f);
            m_device->SetTransform(D3DTS_PROJECTION, &frame);
            unsigned short indices[5] = {0, 1, 2, 3, 0};
            for (unsigned int inset = 0; inset < 2; ++inset)
            {
                m_device->SetRenderState(D3DRS_TEXTUREFACTOR, 0);
                float x0 = inset, x1 = width - inset - 1;
                float y0 = inset, y1 = height - inset - 1;
                ZRenderD3DMeshVertex border[4];
                memset(border, 0, sizeof(border));
                vset(border[0].position, x0, y0, 0);
                vset(border[1].position, x1, y0, 0);
                vset(border[2].position, x1, y1, 0);
                vset(border[3].position, x0, y1, 0);
                DrawIndexedMesh(MeshPrimitive::LineStrip, border, 4, indices, 5);
            }
        }

        if (FAILED(m_device->EndScene()))
        {
            ModuleDebugBreak();
        }
        g_pRenderDevice = 0;
        m_inScene = 0;
        surface->Release();
        for (unsigned int index = 0; index < receiverCount; ++index)
        {
            ZBaseGeom* receiver = receivers[index];
            if (!receiver || !receiver->DrawId())
                continue;
            ZDrawEntry* entry = m_cache->GetDrawEntry(receiver->DrawId());
            if (entry)
                entry->shadowMask |= 1U << g_shadowCount;
        }
        ++g_shadowCount;
    }
}

void ZRenderD3DResource::EndShadows()
{
    if (!g_renderSceneDisabled)
    {
        m_shadowMode = false;
        m_device->SetRenderTarget(m_savedRenderTarget, m_savedDepthStencil);
        D3DXMATRIX identity;
        D3DXMatrixIdentity(&identity);
        m_device->SetTransform(D3DTS_VIEW, &identity);
        m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
        m_savedRenderTarget->Release();
        m_savedDepthStencil->Release();
    }
}

void ZRenderD3DResource::FlushDebugGeoms()
{
    unsigned short edges[4][4] = {
        {1, 2, 3, 0}, {7, 1, 0, 4}, {6, 7, 4, 5}, {2, 6, 5, 3}
    };
    float corners[8][3] = {
        {0, 0, 0}, {0, 1, 0}, {1, 1, 0}, {1, 0, 0},
        {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}
    };

    BindBucketTexture(0, 0, true);
    ApplyMeshRenderState(DrawMode::Blend, 0, 0);
    if (m_debugGeoms.prtLines)
    {
        SetModelView(m_debugGeoms.m, m_debugGeoms.p, 0.0f, 0.99f);
        unsigned short indices[2] = {0, 1};
        ZRenderD3DMeshVertex vertices[2];
        vset(vertices[0].normal, 0.0f, 0.0f, 1.0f);
        vset(vertices[1].normal, 0.0f, 0.0f, 1.0f);
        vertices[0].uv[1] = vertices[0].uv[0] = 0.0f;
        vertices[1].uv[1] = vertices[1].uv[0] = 0.0f;
        if (m_debugGeoms.prtLines)
        {
            RefRun run;
            m_debugGeoms.prtLines->RunInitNxtRef(&run);
            unsigned int* ref;
            while (ref = m_debugGeoms.prtLines->RunNxtRefPtr(&run))
            {
                const SRenderDebugGeomLine* line = reinterpret_cast<const SRenderDebugGeomLine*>(ref + 1);
                vcpy(vertices[0].position, line->p1);
                vcpy(vertices[1].position, line->p2);
                vertices[0].color = line->lColor;
                vertices[1].color = line->lColor;
                DrawIndexedMesh(MeshPrimitive::LineStrip, vertices, 2, indices, 2);
            }
        }
    }

    if (m_debugGeoms.prtTriangles)
    {
        SetModelView(m_debugGeoms.m, m_debugGeoms.p, 0.0f, 0.99f);
        ZRenderD3DMeshVertex vertices[3];
        memset(vertices, 0, sizeof(vertices));
        unsigned short indices[3] = {0, 1, 2};
        if (m_debugGeoms.prtTriangles)
        {
            RefRun run;
            m_debugGeoms.prtTriangles->RunInitNxtRef(&run);
            unsigned int* ref;
            while (ref = m_debugGeoms.prtTriangles->RunNxtRefPtr(&run))
            {
                const SRenderDebugGeomTriangle* tri = reinterpret_cast<const SRenderDebugGeomTriangle*>(ref + 1);
                unsigned int color = tri->lColor;
                vcpy(vertices[0].position, tri->p1);
                vcpy(vertices[1].position, tri->p2);
                vcpy(vertices[2].position, tri->p3);
                vertices[2].color = vertices[1].color = vertices[0].color = color;
                DrawIndexedMesh(MeshPrimitive::TriangleFan, vertices, 3, indices, 3);
            }
        }
    }

    if (m_debugGeoms.prtBoxes)
    {
        SetModelView(m_debugGeoms.m, m_debugGeoms.p, 0.0f, 0.99f);
        if (m_debugGeoms.prtBoxes)
        {
            RefRun run;
            m_debugGeoms.prtBoxes->RunInitNxtRef(&run);
            unsigned int* ref;
            while (ref = m_debugGeoms.prtBoxes->RunNxtRefPtr(&run))
            {
                const SRenderDebugGeomBox* box = reinterpret_cast<const SRenderDebugGeomBox*>(ref + 1);
                unsigned int color = box->lColor;
                ZRenderD3DMeshVertex vertices[8];
                for (int i = 0; i < 8; ++i)
                {
                    float point[3];
                    vcpy(point, corners[i]);
                    vmul(point, box->s);
                    vscalar(point, 2.0f);
                    vsub(point, box->s);
                    vmmul(point, box->m);
                    vadd(point, box->p);
                    vcpy(vertices[i].position, point);
                    vertices[i].color = color;
                }

                unsigned int mask = 0;
                int axes[3][2] = {{3, 0}, {1, 0}, {4, 0}};
                float view[3];
                vmmul(view, box->p, m_debugGeoms.m);
                vadd(view, m_debugGeoms.p);
                vmtmul(view, m_debugGeoms.m);
                const float* direction = view;
                for (i = 0; i < 3; ++i)
                {
                    float axis[3];
                    vsub(axis, corners[axes[i][0]], corners[axes[i][1]]);
                    if (vdot(axis, direction) > 0.0f)
                        mask |= 1 << i;
                }
                unsigned short fans[8][8] = {
                    {6, 2, 3, 5, 4, 7, 1, 2},
                    {7, 6, 5, 4, 0, 1, 2, 6},
                    {5, 6, 2, 3, 0, 4, 7, 6},
                    {4, 7, 6, 5, 3, 0, 1, 7},
                    {2, 1, 0, 3, 5, 6, 7, 1},
                    {1, 7, 4, 0, 3, 2, 6, 7},
                    {3, 2, 1, 0, 4, 5, 6, 2},
                    {0, 1, 7, 4, 5, 3, 2, 1}
                };
                if (box->bSolid)
                    DrawIndexedMesh(MeshPrimitive::TriangleFan, vertices, 8, fans[mask], 8);
                else
                {
                    DrawIndexedMesh(MeshPrimitive::LineStrip, vertices, 8, edges[0], 4);
                    DrawIndexedMesh(MeshPrimitive::LineStrip, vertices, 8, edges[1], 4);
                    DrawIndexedMesh(MeshPrimitive::LineStrip, vertices, 8, edges[2], 4);
                    DrawIndexedMesh(MeshPrimitive::LineStrip, vertices, 8, edges[3], 4);
                }
            }
        }
    }
}

void ZRenderD3DResource::LightVertices(ZRenderD3DMeshVertex* dest, const ZRenderD3DMeshVertex* src,
    unsigned int count, ZRenderD3DObjectLight* lights, unsigned int lightCount, unsigned int flags)
{
    float (*lit)[4] = g_lightColors;
    float (*vertex)[3] = g_vertexColors;
    float square;
    float distance;
    float intensity;

    if (!(flags & DrawMode::ReceiveLight))
    {
        for (unsigned int j = 0; j < count; ++j)
            REH2_COPY_MESH_VERTEX(dest[j], src[j], MeshAnimation::HalfColor(src[j].color));
        return;
    }

    const unsigned int& translucent = flags & DrawMode::Shadow;
    if (flags & DrawMode::Shadow)
    {
        for (unsigned int j = 0; j < count; ++j)
        {
            unsigned int color = src[j].color;
            REH2_UNPACK_VERTEX_RGB(vertex[j], color);
            lit[j][3] = (color >> 24) * (2.0f / 255.0f);
            lit[j][0] = 2.0f - lit[j][3];
            lit[j][1] = 2.0f - lit[j][3];
            lit[j][2] = 2.0f - lit[j][3];
        }
    }
    else
    {
        for (unsigned int j = 0; j < count; ++j)
        {
            unsigned int color = src[j].color;
            REH2_UNPACK_VERTEX_RGB(vertex[j], color);
            lit[j][0] = 0.0f;
            lit[j][1] = 0.0f;
            lit[j][2] = 0.0f;
            lit[j][3] = (color >> 24) * (1.0f / 255.0f);
        }
    }

    for (unsigned int i = 0; i < lightCount; ++i)
    {
        ZRenderD3DObjectLight* light = &lights[i];
        switch (light->type)
        {
        case SPrimLight::Omni:
        {
            if (translucent && !(light->control & ZLIGHT::StaticShadows))
                break;
            for (unsigned int j = 0; j < count; ++j)
            {
                const ZRenderD3DMeshVertex* inputVertex = src + j;
                const float* rgb = vertex[j];
                const float* channel = light->color;
                float* output = lit[j];
                float delta[3];
                vsub(delta, inputVertex->position, light->position);
                float dot = vdot(delta, inputVertex->normal);
                if (dot >= 0.0f)
                    continue;
                square = vlen2(delta);
                if (square > light->farSquared)
                    continue;

                float attenuation;
                if (square < light->nearSquared)
                {
                    distance = fast_sqr(square);
                    attenuation = 1.0f;
                }
                else
                {
                    distance = fast_sqr(square);
                    attenuation = (light->farRange - distance) * light->inverseRange;
                }
                intensity = -dot / distance * attenuation;
                output[0] += channel[0] * rgb[0] * intensity;
                output[1] += channel[1] * rgb[1] * intensity;
                output[2] += channel[2] * rgb[2] * intensity;
            }
            break;
        }
        case SPrimLight::Spot:
        {
            if (translucent && !(light->control & ZLIGHT::StaticShadows))
                break;
            for (unsigned int j = 0; j < count; ++j)
            {
                float delta[3];
                vsub(delta, src[j].position, light->position);
                float dot = vdot(delta, src[j].normal);
                if (dot >= 0.0f)
                    continue;
                // Reuse the squared distance for the reciprocal after the range check.
                float scale = vlen2(delta);
                if (scale >= light->farSquared)
                    continue;
                distance = fast_sqr(scale);
                float attenuation;
                if (distance > light->nearRange)
                    attenuation = (light->farRange - distance) * light->inverseRange;
                else
                    attenuation = 1.0f;
                scale = 1.0f / distance;
                vscalar(delta, scale);
                float cosine = vdot(delta, light->matrix);
                if (cosine < light->outerCos)
                    continue;
                float scaled = scale * attenuation;
                intensity = -(dot * scaled);
                if (cosine < light->innerCos)
                {
                    float t = (cosine - light->outerCos) * light->inverseCosRange;
                    intensity *= SmoothStep(t);
                }
                const float* rgb = vertex[j];
                lit[j][0] += light->color[0] * rgb[0] * intensity;
                lit[j][1] += light->color[1] * rgb[1] * intensity;
                lit[j][2] += light->color[2] * rgb[2] * intensity;
            }
            break;
        }
        case SPrimLight::Directional:
            if (flags & DrawMode::Shadow)
            {
                for (unsigned int j = 0; j < count; ++j)
                {
                    g_lightColors[j][0] += 2.0f * light->color[0];
                    g_lightColors[j][1] += 2.0f * light->color[1];
                    g_lightColors[j][2] += 2.0f * light->color[2];
                }
            }
            else if (flags & DrawMode::FlatDirectional)
            {
                for (unsigned int j = 0; j < count; ++j)
                {
                    const float* lightColor = light->color;
                    float red = vertex[j][0];
                    lit[j][0] += lightColor[0] * red;
                    lit[j][1] += lightColor[1] * vertex[j][1];
                    float blue = lightColor[2];
                    lit[j][2] += vertex[j][2] * blue;
                }
            }
            else
            {
                for (unsigned int j = 0; j < count; ++j)
                {
                    const float* m = light->matrix;
                    // Keep the two conversions distinct. VC6 schedules the red
                    // channel multiply before reloading the loop counter.
                    float f = (float)(static_cast<float>(1.0f - src[j].normal[2] * m[2]
                        - src[j].normal[1] * m[1] - src[j].normal[0] * m[0]) * 0.5f);
                    float color[3];
                    vaddscalar(color, light->color, light->difference, f);
                    lit[j][0] += color[0] * vertex[j][0];
                    lit[j][1] += color[1] * vertex[j][1];
                    lit[j][2] += color[2] * vertex[j][2];
                }
            }
            break;
        case SPrimLight::SpotSquare:
        {
            if (translucent && !(light->control & ZLIGHT::StaticShadows))
                break;
            for (unsigned int j = 0; j < count; ++j)
            {
                const ZRenderD3DMeshVertex* inputVertex = src + j;
                float delta[3];
                vsub(delta, inputVertex->position, light->position);
                float dot = -vdot(delta, inputVertex->normal);
                if (dot <= 0.0f)
                    continue;
                vmtmul(delta, light->matrix);
                float x = delta[0], y = delta[1], z = delta[2];
                if (z <= 0.0f)
                    continue;
                float attenuation = 1.0f;
                float range = fast_sqr(x * x + y * y + z * z);
                if (range > light->farRange)
                    continue;
                if (range > light->nearRange)
                    attenuation = (light->farRange - range) * light->inverseRange;
                attenuation *= dot / range;

                float inv = 1.0f / z;
                x *= light->scaleX;
                y *= light->scaleY;
                x *= inv;
                y *= inv;
                float a, b;
                float u = a = fast_fabs(x);
                float v = b = fast_fabs(y);
                if (u > 1.0f || v > 1.0f)
                    continue;
                unsigned int mask = 0;
                if (u > light->limit)
                {
                    mask = 1;
                    a = (u - light->limit) * light->inverseLimit;
                }
                if (v > light->limit)
                {
                    mask |= 2;
                    b = (v - light->limit) * light->inverseLimit;
                }
                float t;
                switch (mask)
                {
                case 0: t = 1.0f; break;
                case 1: t = 1.0f - a; break;
                case 2: t = 1.0f - b; break;
                case 3: t = (1.0f - a) * (1.0f - b); break;
                }
                attenuation *= SmoothStep(t);
                lit[j][0] += light->color[0] * vertex[j][0] * attenuation;
                lit[j][1] += light->color[1] * vertex[j][1] * attenuation;
                lit[j][2] += light->color[2] * vertex[j][2] * attenuation;
            }
            break;
        }
        }
    }

    for (unsigned int j = 0; j < count; ++j)
    {
        int r = static_cast<int>(g_lightColors[j][0] * 127.5f);
        int g = static_cast<int>(g_lightColors[j][1] * 127.5f);
        int b = static_cast<int>(g_lightColors[j][2] * 127.5f);
        int a = static_cast<int>(g_lightColors[j][3] * 127.5f);
        if (r < 0) r = 0; else if (r > 255) r = 255;
        if (g < 0) g = 0; else if (g > 255) g = 255;
        if (b < 0) b = 0; else if (b > 255) b = 255;
        const ZRenderD3DMeshVertex& input = src[j];
        REH2_COPY_MESH_VERTEX(dest[j], input, (((((a << 8) + r) << 8) + g) << 8) + b);
    }
}

#include "engine/zstdlib/trigonometry_sqrt.inl"

void ZRenderD3DResource::UpdateLight(SDrawOrderList* group)
{
    if (group == &m_activeDrawLists->PrimType[SPrimHeader::Bones])
    {
        UpdateLightForBones(group);
        return;
    }
    if (group->lLowDrawOrders == group->lNumData)
        return;

    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    ZRenderD3DMeshVertex** pages = new ZRenderD3DMeshVertex*[m_pageCount];
    for (unsigned int page = 0; page < m_pageCount; ++page)
        pages[page] = static_cast<ZRenderD3DMeshVertex*>(m_meshVertexPages[page]->Lock(0, 0));
    unsigned short* indices = static_cast<unsigned short*>(m_meshIndices->Lock(0, 0));
    for (unsigned int i = 0; i != group->lNumData; ++i)
    {
        SDrawOrderEntryData* submission = group->pDataBuffer[i];
        if (!submission->lDrawId || !submission->uListID)
            continue;

        ZDrawEntry* draw = m_cache->GetDrawEntry(submission->lDrawId);
        ZBaseGeom* geom = draw->m_pBaseGeom;
        CheckDrawLights(geom);
        if (!draw->m_pBaseGeom->UpdateLight() && !m_forceLightUpdate && !m_deviceReset)
            continue;
        if (!draw->meshes)
            continue;
        if (g_pSysInterface->m_renderer->m_hitman2 && !m_cutSequenceLights)
        {
            if (geom->Control() & BaseGeomControl::DynamicOrOwnerDraw)
            {
                static_cast<ZDrawBaseGeomsD3D*>(m_cache)->ReleaseRecordRanges(draw, geom->Prim());
                continue;
            }
        }
        else if (geom->Control() & BaseGeomControl::OwnerDraw)
        {
            static_cast<ZDrawBaseGeomsD3D*>(m_cache)->ReleaseRecordRanges(draw, geom->Prim());
            continue;
        }

        ZRenderD3DObjectLight lights[ZRenderD3DObjectLight::MaxLights];
        unsigned int lightCount = PrepareObjectLights(lights, submission);

        unsigned int handle = geom->Prim();
        ZRenderD3DMeshRanges* meshes = draw->meshes;
        unsigned int mask = MeshLOD::Mask(draw->m_lLODLevel);
        bool animated = false;
        while (handle)
        {
            ZRenderD3DMeshRecord* record = reinterpret_cast<ZRenderD3DMeshRecord*>(base + handle);
            if (record->lLODControl & mask)
            {
                ZRenderD3DMeshRanges* mesh = meshes + record->lSubPrimNr;
                ZRenderD3DMeshVertex* source = record->Vertices(base);
                unsigned int start = mesh->vertexStart;
                unsigned int pageIndex = ZDrawBaseGeomsD3D::DecodePage(start, m_verticesPerPage);
                ZRenderD3DMeshVertex* dest = pages[pageIndex] + start;
                unsigned int remaining = record->lNrEntries;
                unsigned int frames = record->m_frameCount;
                if (frames == 1)
                {
                    while (remaining)
                    {
                        unsigned int n = remaining > LightingBatchSize ? LightingBatchSize : remaining;
                        remaining -= n;
                        LightVertices(dest, source, n, lights, lightCount, record->lDrawMode);
                        dest += n;
                        source += n;
                    }
                }
                else
                {
                    animated = true;
                    int frame;
                    unsigned int next;
                    float fraction = MeshAnimation::SelectFrames(*record, draw->m_fFrameNr, frame, next);
                    ZRenderD3DMeshVertex* a = source + frame * remaining;
                    ZRenderD3DMeshVertex* b = source + next * remaining;
                    while (remaining)
                    {
                        unsigned int n = remaining > LightingBatchSize ? LightingBatchSize : remaining;
                        remaining -= n;
                        for (unsigned int j = 0; j < n; ++j)
                            MeshAnimation::Interpolate(g_interpolatedVertices[j], a, b, fraction, false, j);
                        LightVertices(dest, g_interpolatedVertices, n, lights, lightCount, record->lDrawMode);
                        a += n;
                        b += n;
                        dest += n;
                    }
                }

                unsigned short* strip = record->Indices(base) + 1;
                for (unsigned int k = 0; k < mesh->stripCount; ++k)
                {
                    unsigned int length = *strip++;
                    ZRenderD3DIndexRange* range = mesh->indices + k;
                    if ((range->start & ZRenderD3DIndexRange::NeedsUpload) || m_deviceReset)
                    {
                        range->start &= ~ZRenderD3DIndexRange::NeedsUpload;
                        unsigned short* out = indices + range->start;
                        for (unsigned int l = 0; l < length; ++l)
                            out[l] = strip[l];
                    }
                    strip += length;
                }
            }
            handle = record->lNextPrim;
        }
        if (!animated)
            draw->m_pBaseGeom->SetUpdateLight(false);
    }
    m_meshIndices->Unlock();
    for (page = 0; page < m_pageCount; ++page)
        m_meshVertexPages[page]->Unlock();
    delete[] pages;
}

inline ZRenderD3DCacheQueue::~ZRenderD3DCacheQueue()
{
    delete[] entries;
}
