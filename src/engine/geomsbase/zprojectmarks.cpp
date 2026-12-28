#define REH2_INLINE_TIME_CONVERSION
#include "engine/classinfo.h"
#include "engine/geomsbase/eventtype.h"
#include "engine/geomsbase/zprojectmarks.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zmaterialdescriptor.h"
#include "engine/system/sysinterface.h"
#include "engine/system/debugbreak.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/texbase.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zbasegeom_inline.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/zstdlib/uvproject.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/extpolymath_inline.h"
#include "engine/timetype_math.inl"

extern void (__fastcall* g_pInt3Handler)();

ZProjectMarks::ZProjectMarks(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_head = 0;
    m_tail = 0;
    m_NrRemove = 0;
    m_nextIndex = 0;
    m_lFrameCount = 0;
    m_capacity = 0;
    m_lookupCount = 0;
    m_keep = 0;
    m_fadeStart = 8;
    m_lifetime = 10;
}

ZProjectMarks::~ZProjectMarks()
{
}

void ZProjectMarks::SaveCleanup(bool before)
{
    if (before)
    {
        for (unsigned int i = 0; i < m_capacity; ++i)
        {
            if (m_owners[i] && !g_pSysInterface->m_currentRender->DetachPrim(m_owners[i], m_prims[i]))
            {
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
        }
    }
    else
    {
        for (unsigned int i = 0; i < m_capacity; ++i)
        {
            if (m_owners[i] && !g_pSysInterface->m_currentRender->AttachPrim(m_owners[i], m_prims[i]))
            {
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
        }
    }
}

bool ZProjectMarks::Save(ZSaveGame* game)
{
    if (!ZSTDOBJ::Save(game))
        return false;
    return true;
}

bool ZProjectMarks::Load(ZLoadGame* game)
{
    CreateMarkLookupRemap();
    if (!ZSTDOBJ::Load(game))
        return false;
    return true;
}

void ZProjectMarks::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    block->Get(&m_fadeStart, 1);
    block->Get(&m_lifetime, 1);
    block->Get(m_prims, m_capacity);
    block->NextBlock();
}

void ZProjectMarks::ClassInit()
{
    EnableClassCall(EventType::FrameUpdate, 0);
    ZSTDOBJ::ClassInit();
    CreateMarkLookupRemap();
}

void ZProjectMarks::FadeMark(unsigned int index, float level)
{
    unsigned int alpha = (1.0f - level) * 255.0f;
    if (alpha > 255)
        alpha = 255;
    unsigned int color = (alpha << 24) + 0xffffff;
    unsigned int colors[MaxVertices];
    unsigned int prim = m_prims[index];
    unsigned int count = g_pSysInterface->m_renderer->m_frame->GetActiveNrTriangles(prim) * 3;
    for (unsigned int i = 0; i != count; ++i)
        colors[i] = color;
    g_pSysInterface->m_renderer->m_frame->SetPrimExtraData(
        prim, ZPrimControlBase::ColorData, colors, count);
    m_owners[index]->SetUpdateLight(true);
}

void ZProjectMarks::CreateMark(const COLI* coli, unsigned int mark, float size, float value)
{
    float values[4] = {value, value, value, value};
    CreateMark(coli, mark, size, size, values);
}

void ZProjectMarks::CreateMark(const COLI* coli, unsigned int mark, float width, float height, const float* values)
{
    float matrix[9], size[3];
    mreset(matrix);
    if (width < 1)
        width = 1;
    if (height < 1)
        height = 1;
    float extent = width > height ? width : height;
    vset(size, extent, extent, extent);

    float center[3];
    unsigned int count;
    char buffer[8192];
    g_pSysInterface->m_renderer->m_collision->GetStripsInsideBox(
        &count, buffer, sizeof(buffer), matrix, coli->cp, size, GeomCollision::Shot, GT_StdObjs);
    ZRawStrip* strip = reinterpret_cast<ZRawStrip*>(buffer);
    while (count)
    {
        ZBaseGeom* geom = strip->m_pBaseGeom;
        unsigned int geomPrim = geom ? geom->Prim() : 0;
        if (!geom || g_pSysInterface->m_renderer->m_frame->HasKeys(geomPrim))
        {
            --count;
            strip = NextRawStrip(strip);
            continue;
        }
        if (!(geom->GetType() & GeomType::StdObj))
        {
            if (g_pInt3Handler)
                g_pInt3Handler();
            else
                ZDebugBreak();
        }

        float normals[MaxVertices * 3], positions[MaxVertices * 3];
        MarkUV uv;
        float* dest = positions;
        float* normalDest = normals;
        float* texture = uv;
        float origin[3], direction[3], up[3], unit[3], root[9], position[3];
        unsigned int triangles = 0;
        vcpy(origin, coli->cp);
        vcpy(direction, coli->ln);
        geom->GetLocalPoint(origin);
        geom->GetLocalVect(direction);
        // Explicit assignments preserve the x87 dot product order below.
        up[0] = 0.0f;
        up[1] = 1.0f;
        up[2] = 0.0f;
        geom->GetLocalVect(up);
        vcpy(center, origin);
        vcpy(unit, direction);
        vnorm(unit);
        geom->GetRootTM(root, position);
        while (count && geom == strip->m_pBaseGeom)
        {
            unsigned int length = strip->m_lLength;
            float* begin = RawStripVertices(strip);
            float* v = begin;
            for (unsigned int j = 0; j != length; ++j, v += 3)
            {
                vmmul(v, matrix);
                vadd(v, coli->cp);
                vsub(v, position);
                vmtmul(v, root);
            }

            // Revisit the transformed strip with alternating winding.
            v = begin;
            for (unsigned int t = 0; t != length - 2; ++t)
            {
                if (SameVector(v, v + 3) || SameVector(v, v + 6))
                {
                    v += 3;
                    continue;
                }
                float edgeAB[3], edgeAC[3];
                float face[9];
                if (t & 1)
                {
                    vcpy(face, v + 6);
                    vcpy(face + 3, v + 3);
                    vcpy(face + 6, v);
                }
                else
                {
                    vcpy(face, v);
                    vcpy(face + 3, v + 3);
                    vcpy(face + 6, v + 6);
                }
                v += 3;

                float normal[3];
                {
                    vsub(edgeAB, face + 3, face);
                    vsub(edgeAC, face + 6, face);
                    vcross(normal, edgeAC, edgeAB);
                    vnorm(normal);
                }
                if (vdot(normal, unit) > -0.2)
                    continue;
                ClipLinePlane(center, face, normal, origin, direction);
                vneg(normal);
                float axes[9];
                if (fast_fabs(vdot(normal, up)) > 0.9)
                    createmat(axes, normal, 0);
                else
                    createmat(axes, normal, up);
                vneg(normal);
                vscalar(axes + 6, width);
                vscalar(axes + 3, height);
                float corners[12];
                vsub(corners, center, axes + 6);
                vsub(corners, axes + 3);
                vadd(corners + 3, center, axes + 6);
                vsub(corners + 3, axes + 3);
                vadd(corners + 6, center, axes + 6);
                vadd(corners + 6, axes + 3);
                vsub(corners + 9, center, axes + 6);
                vadd(corners + 9, axes + 3);
                float polygon[7 * 3], projected[7 * 2];
                unsigned int n = MakeInclusivePolygon(polygon, corners, 4, face, 3, normal);
                if (n < 2)
                    continue;

                float coords[8] = {
                    1 + values[1], -values[0], 1 + values[1], 1 + values[2],
                    -values[3], 1 + values[2], -values[3], -values[0]
                };
                ZUVProject project;
                project.CalcST(corners + 3, corners, corners + 6, normal, coords);
                for (unsigned int i = 0; i != n; ++i)
                    project.CalcUV(projected + 2 * i, polygon + 3 * i);

                // Emit a triangle fan within the per-geometry budget.
                unsigned int fan = n - 2;
                int excess = fan + triangles - MaxTriangles;
                if (excess > 0)
                    fan -= excess;
                float tex[6], vertices[9];
                vcpy(vertices, polygon);
                tex[0] = projected[0];
                tex[1] = projected[1];
                for (unsigned int j = 0; j != fan; ++j)
                {
                    vcpy(vertices + 3, polygon + 3 * j + 3);
                    vcpy(vertices + 6, polygon + 3 * j + 6);
                    tex[2] = projected[2 * j + 2];
                    tex[3] = projected[2 * j + 3];
                    tex[4] = projected[2 * j + 4];
                    tex[5] = projected[2 * j + 5];
                    texture[0] = tex[0];
                    texture[1] = tex[1];
                    texture[2] = tex[2];
                    texture[3] = tex[3];
                    texture[4] = tex[4];
                    texture[5] = tex[5];
                    texture += 6;
                    vcpy(dest, vertices);
                    vcpy(dest + 3, vertices + 3);
                    vcpy(dest + 6, vertices + 6);
                    dest += 9;
                    vcpy(normalDest, normal);
                    vcpy(normalDest + 3, normal);
                    vcpy(normalDest + 6, normal);
                    normalDest += 9;
                    if (++triangles == MaxTriangles)
                        break;
                }
            }
            --count;
            strip = NextRawStrip(v, 2);
            if (triangles == MaxTriangles)
            {
                while (count && geom == strip->m_pBaseGeom)
                {
                    --count;
                    strip = NextRawStrip(strip);
                }
                break;
            }
        }

        if (triangles)
        {
            unsigned int index = AddActive();
            unsigned int prim = m_prims[index];
            g_pSysInterface->m_renderer->m_frame->CopyPrimDrawMode(prim, mark);
            g_pSysInterface->m_renderer->m_frame->SetActiveNrTriangles(prim, triangles);
            g_pSysInterface->m_renderer->m_frame->SetSubPrimOnTop(geom->Prim(), prim);
            NotifyMarkUV(index, uv, triangles);
            unsigned int vertices = triangles * 3;
            if (vertices > MaxVertices)
            {
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
            unsigned int colors[MaxVertices];
            unsigned int bytes = vertices << 2;
            memset(colors, 0xff, bytes);
            g_pSysInterface->m_renderer->m_frame->SetPrimExtraData(
                prim, ZPrimControlBase::PositionData, positions, vertices);
            g_pSysInterface->m_renderer->m_frame->SetPrimExtraData(
                prim, ZPrimControlBase::UVData, uv, vertices);
            g_pSysInterface->m_renderer->m_frame->SetPrimExtraData(
                prim, ZPrimControlBase::NormalData, normals, vertices);
            g_pSysInterface->m_renderer->m_frame->SetPrimExtraData(
                prim, ZPrimControlBase::ColorData, colors, vertices);
            g_pSysInterface->m_currentRender->AttachPrim(geom, prim);
            m_owners[index] = geom;
        }
    }
}

void ZProjectMarks::NotifyMarkUV(unsigned int, const float*, unsigned int)
{
}

void ZProjectMarks::RemoveMark(unsigned int index)
{
    g_pSysInterface->m_currentRender->DetachPrim(m_owners[index], m_prims[index]);
    m_owners[index] = 0;
}

void ZProjectMarks::ClassFrameUpdate()
{
    UpdateActiveMarks();
}

static inline int MarkFrame(const TIMETYPE& time)
{
    return MultiplyTime(time, TIMETYPE(60)).secs >> REH2_TIME_FRACTION_BITS;
}

void ZProjectMarks::UpdateActiveMarks()
{
    int count = m_head - m_tail;
    if (count < 0)
        count += m_capacity;
    unsigned int limit;
    if (count <= m_keep)
        limit = m_tail;
    else
        limit = (m_head - m_keep) & (m_capacity - 1);

    m_lFrameCount = MarkFrame(g_pSysInterface->m_frameTime);
    int expire = MarkFrame(g_pSysInterface->m_frameTime - m_lifetime);
    while (m_tail != m_head && m_tail != limit)
    {
        unsigned int index = m_active[m_tail];
        if (!m_frames[index])
            m_frames[index] = m_lFrameCount;
        if (m_frames[index] > expire)
            break;
        RemoveActive(index);
        m_tail = (m_tail + 1) & (m_capacity - 1);
    }

    int fade = MarkFrame(g_pSysInterface->m_frameTime - m_fadeStart);
    float scale = 1.0f / (expire - fade);
    unsigned int cursor = m_tail;
    while (cursor != m_head && cursor != limit)
    {
        unsigned int index = m_active[cursor];
        cursor = (cursor + 1) & (m_capacity - 1);
        RunMark(index);
        if (!m_frames[index])
            m_frames[index] = m_lFrameCount;
        if (m_frames[index] <= fade)
            FadeMark(index, (m_frames[index] - fade) * scale);
    }
    while (cursor != m_head)
    {
        RunMark(m_active[cursor]);
        cursor = (cursor + 1) & (m_capacity - 1);
    }
}

unsigned int ZProjectMarks::GetRemovePrimIndex()
{
    if (m_NrRemove)
    {
        unsigned int index = m_free[0];
        m_free[0] = m_free[--m_NrRemove];
        return index;
    }
    if (m_nextIndex == m_capacity - 1)
    {
        unsigned int index = m_active[m_tail++];
        RemoveMark(index);
        m_tail &= m_capacity - 1;
        return index;
    }
    return m_nextIndex++;
}

void ZProjectMarks::RemoveActive(unsigned int index)
{
    m_free[m_NrRemove++] = index;
    RemoveMark(index);
}

unsigned int ZProjectMarks::AddActive()
{
    unsigned int index = GetRemovePrimIndex();
    m_active[m_head++] = index;
    m_frames[index] = 0;
    m_head &= m_capacity - 1;
    return index;
}

// SLUS retains the frame conversions and ring walk. The earlier PC
// build also prints the queue totals and each active mark's fade level.
inline void ZProjectMarks::PlotStatus()
{
    int fade = MarkFrame(g_pSysInterface->m_frameTime - m_fadeStart);
    int expire = MarkFrame(g_pSysInterface->m_frameTime - m_lifetime);
    float scale = 1.0f / (expire - fade);
    unsigned int cursor = m_tail;
    while (cursor != m_head)
    {
        unsigned int index = m_active[cursor];
        float level = 0.0f;
        if (m_frames[index] <= fade)
            level = (m_frames[index] - fade) * scale;
        cursor = (cursor + 1) & (m_capacity - 1);
    }
}

static inline void RemapMarkTextures(ZProjectMarks* marks, bool setMaterial)
{
    for (unsigned int i = 0; i != marks->m_lookupCount; ++i)
    {
        unsigned int head = marks->m_pBaseGeom->Prim();
        unsigned int prim = g_pSysInterface->m_renderer->m_frame->GetSubPrim(head, i);
        if (!prim)
            break;
        unsigned int id = g_pSysInterface->m_renderer->m_frame->GetPrimTextureId(prim, "*");
        if (id)
        {
            ZTextureBase* texture = g_pSysInterface->m_renderer->GetTexture(id);
            if (texture)
            {
                if (!setMaterial)
                {
                    marks->m_lookup[i] = prim;
                    continue;
                }
                ZMaterialDesc* material = g_pSysInterface->m_engine->GetMaterialDesc(texture->GetTextureTypeId());
                if (material)
                {
                    material->m_bulletMark = i;
                    marks->m_lookup[i] = prim;
                }
            }
        }
    }
}

void ZProjectMarks::CreateMarkLookupRemap()
{
    RemapMarkTextures(this, false);
}

template<class T>
static inline void InitMarkStorage(T* marks, int keep)
{
    memset(marks->m_storage.owners, 0, sizeof(marks->m_storage.owners));
    memset(marks->m_storage.lookup, 0, sizeof(marks->m_storage.lookup));
    marks->m_owners = marks->m_storage.owners;
    marks->m_active = marks->m_storage.active;
    marks->m_free = marks->m_storage.freeList;
    marks->m_prims = marks->m_storage.prims;
    marks->m_frames = marks->m_storage.frames;
    marks->m_lookup = marks->m_storage.lookup;
    marks->m_capacity = marks->m_storage.Capacity;
    marks->m_lookupCount = marks->m_storage.NumTextures;
    marks->m_keep = keep;
}

__declspec(dllexport) ZGEOMCLASSINFO ZBulletMarks_ClassInfo("ZBulletMarks", sizeof(ZBulletMarks), "ZSTDOBJ", 0x2000ee, 0, 0,
    ZGEOMAllocator<ZBulletMarks>::AllocOne);

ZBulletMarks::ZBulletMarks(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZProjectMarks(info, name, base)
{
    InitMarkStorage(this, 96);
}

ZBulletMarks::~ZBulletMarks()
{
}

bool ZBulletMarks::Save(ZSaveGame* game)
{
    if (!ZProjectMarks::Save(game))
        return false;
    return true;
}

bool ZBulletMarks::Load(ZLoadGame* game)
{
    if (!ZProjectMarks::Load(game))
        return false;
    return true;
}

void ZBulletMarks::ClassInit()
{
    SetSceneGeomRef("rBulletMarks", this, CCOM_TYPE_REF);
    ZProjectMarks::ClassInit();
}

void ZBulletMarks::CreateBulletMark(const COLI* coli, unsigned int material, float size)
{
    unsigned int prim = m_storage.lookup[material];
    if (prim)
        CreateMark(coli, prim, size, 0);
}

void ZBulletMarks::CreateMarkLookupRemap()
{
    RemapMarkTextures(this, true);
}

__declspec(dllexport) ZGEOMCLASSINFO ZBloodSplatters_ClassInfo("ZBloodSplatters", sizeof(ZBloodSplatters), "ZSTDOBJ", 0x2000f1, 0, 0,
    ZGEOMAllocator<ZBloodSplatters>::AllocOne);

ZBloodSplatters::ZBloodSplatters(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZProjectMarks(info, name, base)
{
    InitMarkStorage(this, 16);
}

ZBloodSplatters::~ZBloodSplatters()
{
}

bool ZBloodSplatters::Save(ZSaveGame* game)
{
    if (!ZProjectMarks::Save(game))
        return false;
    return true;
}

bool ZBloodSplatters::Load(ZLoadGame* game)
{
    SetSceneGeomRef("rBloodSplatters", this, CCOM_TYPE_REF);
    if (!ZProjectMarks::Load(game))
        return false;
    return true;
}

void ZBloodSplatters::ClassInit()
{
    SetSceneGeomRef("rBloodSplatters", this, CCOM_TYPE_REF);
    ZProjectMarks::ClassInit();
}

void ZBloodSplatters::CreateBloodSplatter(const COLI* coli, unsigned int material, float size, bool fade)
{
    if (!g_pSysInterface->m_blood)
        return;
    if (size < 2.0)
        size = 2;
    unsigned int prim = m_storage.lookup[material];
    if (!prim)
        return;
    unsigned int head = m_head;
    float normal[3];
    coli->Normal(normal);
    g_pSysInterface->m_engine->GeomRefToBasePtr(coli->ColiRef)->GetRootVect(normal);
    if (fast_fabs(normal[1]) < 0.3)
    {
        float values[4] = {0, 0.5f, 0, 0};
        CreateMark(coli, prim, size * 0.6f, size * 1.5f, values);
        if (m_head != head)
            m_spread[m_active[head]] = 0.5f;
    }
    else
    {
        CreateMark(coli, prim, size * 0.75, 0);
        if (m_head != head)
            m_spread[m_active[head]] = 0;
    }
    if (m_head != head)
    {
        if (fade)
        {
            m_strength[m_active[head]] = size;
            FadeMark(m_active[head], 0);
        }
        else
            m_strength[m_active[head]] = 0;
    }
}

void ZBloodSplatters::FadeMark(unsigned int index, float level)
{
    if (m_strength[index] > 60)
    {
        float offset = (m_strength[index] - 60) * 0.025f;
        level += offset * 0.5f;
    }
    if (level > 1.0)
        level = 1;
    ZProjectMarks::FadeMark(index, level);
}

void ZBloodSplatters::ClassFrameUpdate()
{
    m_damping = SignedPower(0.99f, g_pSysInterface->m_frameDelta * 60);
    ZProjectMarks::ClassFrameUpdate();
}

static inline void CopyMarkUV(ZProjectMarks::MarkUV& dest, const float* uv, unsigned int triangles)
{
    memcpy(dest, uv, triangles * 6 * sizeof(float));
}

static inline void UpdateMarkUV(ZProjectMarks* marks, int index, unsigned int prim,
    unsigned int triangles, ZProjectMarks::MarkUV& uv)
{
    g_pSysInterface->m_renderer->m_frame->SetPrimExtraData(
        prim, ZPrimControlBase::UVData, uv, triangles * 3);
    marks->m_owners[index]->SetUpdateLight(true);
}

void ZBloodSplatters::NotifyMarkUV(unsigned int index, const float* uv, unsigned int count)
{
    CopyMarkUV(m_uv[index], uv, count);
}

void ZBloodSplatters::RunMark(int index)
{
    if (g_pSysInterface->m_engine->IsPaused())
        return;
    if (!(m_spread[index] > 0.01f))
        return;
    float old = m_spread[index];
    m_spread[index] *= m_damping;
    float scale = (1 + m_spread[index]) / (1 + old);
    unsigned int prim = m_prims[index];
    unsigned int count = g_pSysInterface->m_renderer->m_frame->GetActiveNrTriangles(prim);
    float* uv = m_uv[index];
    for (unsigned int i = 0; i != count; ++i, uv += 6)
    {
        for (int j = 0; j < 6; j += 2)
            uv[j] *= scale;
    }
    UpdateMarkUV(this, index, prim, count, m_uv[index]);
}

__declspec(dllexport) ZGEOMCLASSINFO ZBloodStains_ClassInfo("ZBloodStains", sizeof(ZBloodStains), "ZSTDOBJ", 0x2000ef, 0, 0,
    ZGEOMAllocator<ZBloodStains>::AllocOne);

ZBloodStains::ZBloodStains(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZProjectMarks(info, name, base)
{
    InitMarkStorage(this, 24);
}

ZBloodStains::~ZBloodStains()
{
}

bool ZBloodStains::Save(ZSaveGame* game)
{
    if (!ZProjectMarks::Save(game))
        return false;
    return true;
}

bool ZBloodStains::Load(ZLoadGame* game)
{
    SetSceneGeomRef("rBloodStains", this, CCOM_TYPE_REF);
    if (!ZProjectMarks::Load(game))
        return false;
    return true;
}

void ZBloodStains::ClassInit()
{
    SetSceneGeomRef("rBloodStains", this, CCOM_TYPE_REF);
    ZProjectMarks::ClassInit();
}

void ZBloodStains::CreateBloodStain(const COLI* coli, unsigned int material, float size)
{
    if (!g_pSysInterface->m_blood)
        return;
    unsigned int prim = m_storage.lookup[material];
    if (prim)
    {
        unsigned int head = m_head;
        CreateMark(coli, prim, size, 10);
        if (m_head != head)
            m_time[m_active[head]] = 15;
    }
}

void ZBloodStains::ClassFrameUpdate()
{
    m_damping = SignedPower(0.993f, g_pSysInterface->m_frameDelta * 60);
    ZProjectMarks::ClassFrameUpdate();
}

void ZBloodStains::NotifyMarkUV(unsigned int index, const float* uv, unsigned int count)
{
    CopyMarkUV(m_uv[index], uv, count);
}

void ZBloodStains::RunMark(int index)
{
    if (g_pSysInterface->m_engine->IsPaused())
        return;
    if (m_time[index] < 0.0001220703125f)
        return;
    m_time[index] -= g_pSysInterface->m_frameDelta;
    unsigned int prim = m_prims[index];
    unsigned int count = g_pSysInterface->m_renderer->m_frame->GetActiveNrTriangles(prim);
    float* uv = m_uv[index];
    for (unsigned int i = 0; i != count; ++i, uv += 6)
    {
        for (int j = 0; j < 6; ++j)
        {
            if (uv[j] > 0)
                uv[j] = (uv[j] - 1) * m_damping + 1;
            else
                uv[j] *= m_damping;
        }
    }
    UpdateMarkUV(this, index, prim, count, m_uv[index]);
}

char* pBulletMarksParameters =
    "float fFade=8;"
    "float fRemove=10;"
    "@int PreCalcPrims[128];";

char* pBloodSplattersParameters =
    "float fFade=8;"
    "float fRemove=10;"
    "@int PreCalcPrims[32];";

char* pBloodStainsParameters =
    "float fFade=0;"
    "float fRemove=10;"
    "@int PreCalcPrims[32];";
