#include "engine/classinfo.h"
#include "engine/timetype_math.inl"
#include "engine/geomsbase/zcubegrid.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/drawing/packedcolor.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomcenter.h"
#include "engine/geomsbase/zcubegrid_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/baseprim.h"
#include "engine/drawing/spritearray_inline.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/texbase.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/_wintel/sysinterfacewintel.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/zcamera_inline.h"
#include "engine/system/cconfiguration.h"
#include "hitman2/camera/hm2cameraclass.h"
#include "engine/system/module_debug.h"
#include <string.h>

// PS2 zparticlebox.cpp gives the classes and their methods. Member names
// follow the parameter strings and observed accesses. Windows packing is
// inferred independently. The SLUS boolean at +0xbc occupies a full word.
#pragma pack(push, 1)
class ZCameraOverlay : public ZCubeGrid
{
public:
    enum { TypeID = 0x2000fa };

    ZCameraOverlay(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZCameraOverlay();
    virtual void Load2();
    virtual void ClassInit();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    float CalcTransparencyFromDisabledBoxes(const float* point, const float* direction) const;
    void UpdateWind(float* output, float time);
    void ConvertFadeAngles();

    M33 m_matrix;
    V3 m_position;
    float m_depth;
    float m_width, m_height;
    unsigned int m_spritesPrim;
    SSpriteArray* m_sprites;
    int m_subDivisions[2];
    V2 m_fadeAnglesUp;
    V2 m_fadeAnglesDown;
    V3 m_windSpeed;
    V3 m_gust;
    float m_pixelSize;
    bool m_lockup;
    float m_rollWindAlign;
    V2 m_offset;
    float m_uvMatrix[4];
};

class ZCubeGridParticles : public ZCubeGrid
{
public:
    enum { TypeID = 0x2000e8 };

    ZCubeGridParticles(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZCubeGridParticles();
    virtual void CopyDataBlock(DBLK*);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);

    ZSubBox* GetSubBoxFromOffset(unsigned int index, int x, int y, int z);
    unsigned int CalcSubBoxHistoryMask(ZSubBox* box);
    void CreateSpriteArraysFromBoxes();

    struct ActiveBox
    {
        ZSubBox* box;
        float radius;
    };

    unsigned int m_color;
    REF m_particleBox;
    SSpriteArrayBox* m_spriteBoxes;
    ActiveBox* m_active;
    unsigned int m_activeCount;
    SSpriteClipPlanes m_planes;
};

class ZParticleBox : public ZSTDOBJ
{
public:
    enum { TypeID = 0x2000e2 };

    ZParticleBox(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZParticleBox();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void CalcCenSize();
    virtual void ClassInit();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual bool Load(ZLoadGame*);
    void Update();

    struct ZParticle
    {
        V3 speed;
        unsigned int history;
    };

    unsigned int CalcHistoryMask(unsigned int history) const;
    void UpdateHistory(ZParticle* particle, SSpriteArrayElementBox* sprite, unsigned int direction) const;
    // Provisional name for the common inline coordinate tests.
    void WrapPosition(ZParticle*, SSpriteArrayElementBox*, int);
    void UpdateParticlePositions();
    void CalcSpawnSpeed(float* speed);
    void ModifySpeed(float* speed);
    void InitBoxSprite(ZParticle*, SSpriteArrayElementBox*, float scale, float& u, bool cycle);
    float GetRandom();

    float m_speedScale;
    float m_lastUpdate;
    V3 m_size;
    unsigned int m_count;
    float m_particleSize, m_particleDepth;
    unsigned int m_handle;
    V3 m_spawnMul, m_spawnAdd;
    SSpriteArrayBox* m_sprites;
    ZParticle* m_particles;
};
#pragma pack(pop)

__declspec(dllexport) ZGEOMCLASSINFO ZParticleBox_ClassInfo("ZParticleBox", sizeof(ZParticleBox),
    "ZSTDOBJ", ZParticleBox::TypeID, 0, 0, ZGEOMAllocator<ZParticleBox>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZCubeGridParticles_ClassInfo("ZCubeGridParticles", sizeof(ZCubeGridParticles),
    "ZCubeGrid", ZCubeGridParticles::TypeID, 0, 0, ZGEOMAllocator<ZCubeGridParticles>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZCameraOverlay_ClassInfo("ZCameraOverlay", sizeof(ZCameraOverlay),
    "ZCubeGrid", ZCameraOverlay::TypeID, 0, 0, ZGEOMAllocator<ZCameraOverlay>::AllocOne);

inline void ZCameraOverlay::ConvertFadeAngles()
{
    m_fadeAnglesUp[0] *= 3.14159265f / 180.0f;
    m_fadeAnglesUp[1] *= 3.14159265f / 180.0f;
    m_fadeAnglesDown[0] *= 3.14159265f / 180.0f;
    m_fadeAnglesDown[1] *= 3.14159265f / 180.0f;
}

ZCameraOverlay::ZCameraOverlay(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCubeGrid(info, name, base)
{
    m_offset[0] = 0.0f;
    m_offset[1] = 0.0f;
    m_uvMatrix[0] = -1.0f;
    m_uvMatrix[1] = 0.0f;
    m_uvMatrix[2] = 0.0f;
    m_subDivisions[0] = 1;
    m_subDivisions[1] = 1;
    m_fadeAnglesUp[0] = 40.0f;
    m_fadeAnglesDown[0] = 80.0f;
    m_fadeAnglesUp[1] = 90.0f;
    m_fadeAnglesDown[1] = 90.0f;
    m_width = 1.0f;
    m_height = 1.0f;
    m_uvMatrix[3] = 1.0f;
    vset(m_windSpeed, 0.0f, 10.0f, 0.0f);
    vset(m_gust, 0.0f, 0.0f, 0.0f);
    m_pixelSize = 1.0f;
    m_rollWindAlign = 0.5f;
    m_depth = 1000.0f;
    m_sprites = 0;
    ConvertFadeAngles();
    vset(m_position, 0.0f, 0.0f, 0.0f);
    mreset(m_matrix);
}

ZCameraOverlay::~ZCameraOverlay()
{
    if (m_sprites)
    {
        delete[] m_sprites->pSpritesRaw;
        delete m_sprites;
    }
}

void ZCameraOverlay::CopyData(const ZGEOM* source)
{
    if (source->IsDerivedFrom(ZCameraOverlay::TypeID))
    {
        const ZCameraOverlay* overlay = static_cast<const ZCameraOverlay*>(source);
        m_lockup = overlay->m_lockup;
        vcpy(m_windSpeed, overlay->m_windSpeed);
        m_pixelSize = overlay->m_pixelSize;
        m_rollWindAlign = overlay->m_rollWindAlign;
        m_subDivisions[0] = overlay->m_subDivisions[0];
        m_subDivisions[1] = overlay->m_subDivisions[1];
        m_fadeAnglesUp[0] = overlay->m_fadeAnglesUp[0];
        m_fadeAnglesUp[1] = overlay->m_fadeAnglesUp[1];
        m_fadeAnglesDown[0] = overlay->m_fadeAnglesDown[0];
        m_fadeAnglesDown[1] = overlay->m_fadeAnglesDown[1];
        m_spritesPrim = overlay->m_spritesPrim;
    }
}

void ZCameraOverlay::CopyDataBlock(DBLK* block)
{
    ZCubeGrid::CopyDataBlock(block);
    block->Get(&m_lockup, 1);
    block->Get(m_windSpeed, 3);
    block->Get(&m_pixelSize, 1);
    block->Get(&m_rollWindAlign, 1);
    block->Get(m_subDivisions, 2);
    block->Get(m_fadeAnglesUp, 2);
    block->Get(m_fadeAnglesDown, 2);
    block->Get(&m_spritesPrim, 1);
    block->NextBlock();
    if (!m_subDivisions[0])
        m_subDivisions[0] = 1;
    if (!m_subDivisions[1])
        m_subDivisions[1] = 1;
    ConvertFadeAngles();
}

void ZCameraOverlay::ClassInit()
{
    unsigned int prim = m_pBaseGeom->Prim();
    ZTextureBase* texture =
        g_pSysInterface->m_renderer->m_frame->GetTextureFromPrim(prim);
    if (texture)
    {
        m_width = texture->GetSizeX();
        m_height = texture->GetSizeY();
    }
    unsigned int count = m_subDivisions[0] * m_subDivisions[1];
    m_sprites = new SSpriteArray;
    m_sprites->lNumSprites = count;
    m_sprites->pSpritesRaw = 0;
    m_sprites->pSpritesRaw = new SSpriteArrayElementRaw[count];
    SSpriteArrayElementRaw* sprite = m_sprites->pSpritesRaw;
    for (unsigned int i = 0; i != count; ++i, ++sprite)
    {
        REH2_INIT_OVERLAY_SPRITE(sprite, 5.0f);
    }
}

void ZCameraOverlay::Load2()
{
    ClassInit();
}

void ZCameraOverlay::UpdateWind(float* output, float time)
{
    float v[3];
    vrand(v);
    vscalar(m_gust, 0.995f);
    vaddscalar(m_gust, v, time * 0.5f);
    vaddscalar(output, m_windSpeed, m_gust, time);
}

static inline void OverlayTriangleNormal(float* normal, const float* tri)
{
    float a[3], b[3];
    vsub(a, tri + 3, tri);
    vsub(b, tri + 6, tri);
    vcross(normal, a, b);
    vnorm(normal);
}

float ZCameraOverlay::CalcTransparencyFromDisabledBoxes(const float* point, const float* direction) const
{
    float triangles[8 * 9], value;
    unsigned int count = GetDisabledTrianglesWithinDistance(triangles, 8, &value, point, 150.0f);
    if (!count)
        return value == 0.0f ? 1.0f : 0.0f;

    float* tri = triangles;
    float sum[3];
    vset(sum, 0.0f, 0.0f, 0.0f);
    float opacity = 1.0f;
    for (unsigned int i = 0; i != count; ++i, tri += 9)
    {
        float normal[3];
        OverlayTriangleNormal(normal, tri);
        float squared = DistanceTriangleAndPoint(point, normal, tri, tri + 3, tri + 6);
        float distance = fast_sqr(squared);
        vadd(sum, normal);
        distance -= 50.0f;
        if (distance < 0.0f)
            distance = 0.0f;
        distance *= 0.01f;
        if (opacity > distance)
            opacity = distance;
    }
    vnorm(sum);
    float facing = -vdot(sum, direction);
    facing += 0.9f;
    facing *= (1.0f / 1.9f);
    if (facing < 0.0f)
        facing = 0.0f;
    if (opacity > facing)
        facing = opacity;
    return 1.0f - facing;
}
void ZCameraOverlay::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (m_spritesPrim)
    {
        CConfiguration* config = g_pSysInterface->GetConfiguration();
        if (config && !config->GetGenericInt("WeatherEffects", 1))
            return;

        float wind[3], camMatrix[9], camPos[3];
        float frame = g_pSysInterface->m_frameDelta * 60.0f;
        UpdateWind(wind, frame);
        camera->GetRootTM(camMatrix, camPos);
        // The same scratch vector holds the local camera point, plane center
        // and projected screen coordinates in successive stages.
        float temp[3], localDir[3];
        vcpy(temp, camPos);
        vcpy(localDir, camMatrix);
        GetLocalPoint(temp);
        GetLocalVect(localDir);
        float transparency = CalcTransparencyFromDisabledBoxes(temp, localDir);
        float angle = ACOS(camMatrix[1]);
        float fade = 0.0f;
        if (angle < 3.14159265f * 0.5f)
        {
            angle = 3.14159265f * 0.5f - angle;
            if (angle > m_fadeAnglesUp[0])
            {
                if (angle < m_fadeAnglesUp[1])
                    fade = (angle - m_fadeAnglesUp[0]) / (m_fadeAnglesUp[1] - m_fadeAnglesUp[0]);
                else
                    fade = 1.0f;
            }
        }
        else
        {
            angle -= 3.14159265f * 0.5f;
            if (angle > m_fadeAnglesDown[0])
            {
                if (angle < m_fadeAnglesDown[1])
                    fade = (angle - m_fadeAnglesDown[0]) / (m_fadeAnglesDown[1] - m_fadeAnglesDown[0]);
                else
                    fade = 1.0f;
            }
        }
        unsigned int color = 0xffffff - ((unsigned int)(int)((1.0f - fade) * (1.0f - transparency) * -255.0f) << 24);
        float offset[3];
        vaddscalar(temp, m_position, m_matrix, m_depth);
        if (!CalcPlaneCut(m_matrix, temp, camPos, camMatrix, offset, true))
        {
            mcpy(m_matrix, camMatrix);
            vcpy(m_position, camPos);
            vaddscalar(temp, m_position, m_matrix, m_depth);
            if (!CalcPlaneCut(m_matrix, temp, camPos, camMatrix, offset, true))
                ModuleDebugBreak();
        }
        vsub(offset, m_position);
        vaddscalar(offset, wind, frame);
        vmtmul(offset, m_matrix);
        if (m_lockup)
        {
            float up[3];
            vset(up, 0.0f, 1.0f, 0.0f);
            vnorm(temp, wind);
            vpul(up, up, temp, m_rollWindAlign);
            vnorm(up);
            vmtmul(up, camMatrix);
            v2norm(m_uvMatrix + 2, up);
        }
        else
        {
            // Pack the two projected axes into the first four floats.
            // v2norm writes axes[3] after reading it as input.
            float axes[9];
            vmtmul(axes + 6, camMatrix + 6, m_matrix);
            vmtmul(axes + 3, camMatrix + 3, m_matrix);
            v2norm(axes, axes + 6);
            v2norm(axes + 2, axes + 3);
            v2mtmul(m_uvMatrix + 2, axes);
            v2norm(m_uvMatrix + 2);
        }
        m_uvMatrix[0] = m_uvMatrix[3];
        m_uvMatrix[1] = -m_uvMatrix[2];
        mcpy(m_matrix, camMatrix);
        vcpy(m_position, camPos);

        float point[3], scaleX, scaleY;
        temp[0] = 1.0f;
        temp[1] = -1.0f;
        point[2] = m_depth;
        point[0] = 0.0f;
        point[1] = 0.0f;
        camera->Proj3D(point, temp);
        scaleX = point[0];
        scaleY = point[1];
        float width = (float)g_pSysInterface->m_currentRender->GetSizeX();
        float height = (float)g_pSysInterface->m_currentRender->GetSizeY();
        float sx = width / m_width;
        float sy = height / m_height;
        vcpy(point, offset);
        camera->Proj2D(temp, point);
        float aspect = height / width;
        temp[1] *= aspect;
        v2scalar(temp, 1.0f / m_pixelSize);
        v2mmul(temp, m_uvMatrix);
        v2add(m_offset, temp);
        float right[2], left[2];
        left[0] = -0.5f;
        left[1] = aspect * 0.5f;
        right[0] = 0.5f;
        right[1] = aspect * -0.5f;
        v2scalar(left, 1.0f / m_pixelSize);
        v2scalar(right, 1.0f / m_pixelSize);
        SSpriteArrayElementRaw* sprite = m_sprites->pSpritesRaw;
        for (unsigned int i = 0; i != m_sprites->lNumSprites; ++i, ++sprite)
        {
            float* uv = sprite->uv;
            uv[0] = left[0]; uv[1] = left[1];
            uv[2] = right[0]; uv[3] = left[1];
            uv[4] = right[0]; uv[5] = right[1];
            uv[6] = left[0]; uv[7] = right[1];
            unsigned int* colors = sprite->lColor;
            for (int j = 0; j < 4; ++j, ++colors)
            {
                v2mmul(uv + j * 2, m_uvMatrix);
                v2add(uv + j * 2, m_offset);
                uv[j * 2] *= sx;
                uv[j * 2 + 1] *= sy;
                *colors = color;
            }
            uv = sprite->uv;
            int x = (int)uv[0];
            int y = (int)uv[1];
            uv[0] -= x;
            uv[1] -= y;
            uv[2] -= x;
            uv[3] -= y;
            uv[4] -= x;
            uv[5] -= y;
            uv[6] -= x;
            uv[7] -= y;
            sprite->fScale[0] = scaleX;
            sprite->fScale[1] = scaleY;
        }
        mreset(camMatrix);
        vset(camPos, 0.0f, 0.0f, m_depth);
        vset(temp, 0.0f, 0.0f, 0.0f);
        render->DrawSpriteArrayRaw(m_spritesPrim, camMatrix, camPos,
            temp, 1.0e38f, m_sprites);
    }
    else
        ZCubeGrid::Draw(render, camera, matrix, position);
}

ZCubeGridParticles::ZCubeGridParticles(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCubeGrid(info, name, base)
{
    m_particleBox = 0;
    m_spriteBoxes = 0;
    m_active = 0;
    m_activeCount = 0;
    m_color = 0xa0a0a0a0;
}

ZCubeGridParticles::~ZCubeGridParticles()
{
    if (m_spriteBoxes)
        delete[] m_spriteBoxes;
    if (m_active)
        delete[] m_active;
}

void ZCubeGridParticles::CopyDataBlock(DBLK* block)
{
    ZCubeGrid::CopyDataBlock(block);
    block->Get(&m_particleBox, 1);
    ZGEOM* box = g_pSysInterface->m_engine->GeomRefToPtr(m_particleBox);
    if (box && box->IsDerivedFrom(ZParticleBox::TypeID))
        box->Hide(true);
    else
        m_particleBox = 0;
    if (block->GetType() == DataTag::Long)
    {
        unsigned int alpha;
        block->Get(&alpha, 1);
        block->Get(&m_color, 1);
        m_color |= alpha << 24;
        PackedChannels color;
        color.rgb[0] = int(m_color >> 16) & 255;
        color.rgb[1] = int(m_color >> 8) & 255;
        color.rgb[2] = m_color & 255;
        color.alpha = int(m_color >> 24);
        vscalar(color.rgb, 1.7f);
        color.alpha *= 2.0f;
        m_color = PackColor(color);
    }
    else
        m_color = 0xa0a0a0a0;
    block->NextBlock();
    if (m_particleBox)
        CreateSpriteArraysFromBoxes();
}

ZCubeGrid::ZSubBox* ZCubeGridParticles::GetSubBoxFromOffset(unsigned int index, int x, int y, int z)
{
    while (index)
    {
        ZSubBox* box = &m_boxes[index - 1];
        if (x > 0) { index = box->neighbors[ZSubBox::PositiveX]; x = 0; }
        else if (x < 0) { index = box->neighbors[ZSubBox::NegativeX]; x = 0; }
        else if (y > 0) { index = box->neighbors[ZSubBox::PositiveY]; y = 0; }
        else if (y < 0) { index = box->neighbors[ZSubBox::NegativeY]; y = 0; }
        else if (z > 0) { index = box->neighbors[ZSubBox::PositiveZ]; z = 0; }
        else if (z < 0) { index = box->neighbors[ZSubBox::NegativeZ]; z = 0; }
        else return box;
    }
    return 0;
}

// Center the 3 by 3 by 3 neighborhood at (1, 1, 1).
static inline unsigned int HistoryBit(int x, int y, int z)
{
    return 1u << (x + 3 * y + 9 * z);
}

template<class T>
static inline void SetHistoryMask(T* sprite, unsigned int mask)
{
    sprite->lMask1 = mask;
    sprite->lMask2 = mask >> 16;
}

unsigned int ZCubeGridParticles::CalcSubBoxHistoryMask(ZSubBox* box)
{
    unsigned int mask = 0x0fffffff;
    for (int x = 0; x != 3; ++x)
        for (int y = 0; y != 3; ++y)
            for (int z = 0; z != 3; ++z)
            {
                ZSubBox* neighbor = GetSubBoxFromOffset(box->index, x - 1, y - 1, z - 1);
                if (neighbor && neighbor != box && (neighbor->flags & ZSubBox::Disabled))
                    mask &= ~HistoryBit(x, y, z);
            }
    return mask;
}

void ZCubeGridParticles::CreateSpriteArraysFromBoxes()
{
    if (m_spriteBoxes)
        delete[] m_spriteBoxes;
    g_pSysInterface->m_engine->GeomRefToPtr(m_particleBox);

    m_spriteBoxes = new SSpriteArrayBox[m_count];
    memset(m_spriteBoxes, 0, m_count * sizeof(SSpriteArrayBox));
    ZSubBox* box = m_boxes;
    m_active = new ActiveBox[m_count];
    ActiveBox* active = m_active;
    SSpriteArrayBox* array = m_spriteBoxes;
    m_activeCount = 0;
    for (unsigned int i = 0; i != m_count; ++i)
    {
        if (box->flags & ZSubBox::Disabled)
        {
            ++box;
            continue;
        }
        V3* corners = box->corners;
        vcpy(array->vCornerTop1, corners[3]);
        vsub(array->vDirectionTop1, corners[0], array->vCornerTop1);
        vcpy(array->vCornerTop0, corners[7]);
        vsub(array->vDirectionTop0, corners[4], array->vCornerTop0);
        vcpy(array->vCornerBot1, corners[2]);
        vsub(array->vDirectionBot1, corners[1], array->vCornerBot1);
        vcpy(array->vCornerBot0, corners[6]);
        vsub(array->vDirectionBot0, corners[5], array->vCornerBot0);
        vadd(array->vCornerBot0, box->center);
        vadd(array->vCornerBot1, box->center);
        vadd(array->vCornerTop0, box->center);
        vadd(array->vCornerTop1, box->center);
        array->lColor = m_color;

        float radiusSquared = 0.0f;
        float center[3];
        vset(center, 0.0f, 0.0f, 0.0f);
        for (int j = 0; j != 8; ++j, ++corners)
            vadd(center, *corners);
        vscalar(center, 0.125f);
        V3* p = box->corners;
        for (j = 0; j != 8; ++j, ++p)
        {
            // Both builds discard this distance and use the local corner length.
            vdist(*p, center);
            float d = vlen2(*p);
            if (radiusSquared < d)
                radiusSquared = d;
        }
        active->box = box;
        active->radius = fast_sqr(radiusSquared);
        unsigned int mask = CalcSubBoxHistoryMask(box);
        SetHistoryMask(array, mask);
        ++m_activeCount;
        ++active;
        ++array;
        ++box;
    }
}

void ZCubeGridParticles::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (m_particleBox)
    {
        CConfiguration* config = g_pSysInterface->GetConfiguration();
        if (config && !config->GetGenericInt("WeatherEffects", 1))
            return;

        V3 point;
        float nearPlane = 10.0f;
        if (camera && camera->IsDerivedFrom(ZHM2CameraClass::TypeID))
        {
            REF contact = static_cast<ZHM2CameraClass*>(camera)->m_contact;
            if (contact)
            {
                ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(contact);
                if (geom)
                {
                    V3 size;
                    M33 local;
                    V3 origin;
                    vcpy(size, geom->Size());
                    geom->GetRootTM(local, origin);
                    REH2_PROJECT_LOCAL_BOX(camera, local, origin, size);
                    nearPlane = origin[2] + size[2];
                    if (nearPlane < 10.0f)
                        nearPlane = 10.0f;
                }
            }
        }

        ZParticleBox* particles = static_cast<ZParticleBox*>(
            g_pSysInterface->m_engine->GeomRefToPtr(m_particleBox));
        particles->Update();
        float scale = particles->m_speedScale;
        V3 zero;
        vset(zero, 0.0f, 0.0f, 0.0f);
        unsigned int handle = particles->m_handle;
        SSpriteArrayBox* sprites = particles->m_sprites;

        ClipPlaneBuffer source;
        unsigned int count = camera->m_planes.GetClipPlanes(source);
        SSpriteArrayBox* array = m_spriteBoxes;
        float* dest = m_planes.ClipPlanes;
        m_planes.lNrClipPlanes = count;
        if (nearPlane < 200.0f)
            nearPlane = 200.0f;
        for (unsigned int i = 0; i != count; dest += 4, ++i)
        {
            CopyClipPlane(dest, source, i);
            NormalizeClipPlane(dest);
            if (dest[2] > REH2_CLIP_AXIS_LIMIT)
                dest[3] = particles->m_particleDepth;
            if (dest[2] < -REH2_CLIP_AXIS_LIMIT)
                dest[3] = -nearPlane;
            dest[3] = -dest[3];
            vscalar(point, dest, -dest[3]);
            vsub(point, position);
            vmtmul(dest, matrix);
            vmtmul(point, matrix);
            dest[3] = -(point[0] * dest[0] + point[1] * dest[1] + point[2] * dest[2]);
        }

        // Keep the active cells and sprite arrays in step even when either test culls the box.
        ActiveBox* active = m_active;
        for (i = 0; i != m_activeCount; ++i)
        {
            ZSubBox* box = active->box;
            vcpy(point, box->center);
            float radius = active->radius;
            unsigned int offset = 0;
            for (unsigned int j = 0; j != count; offset += 4, ++j)
            {
                float* dest = m_planes.ClipPlanes + offset;
                if (vdot(point, dest) + dest[3] > radius)
                    break;
            }
            if (j != count)
            {
                ++array;
                ++active;
                continue;
            }
            V3* corners = box->corners;

            dest = m_planes.ClipPlanes;
            bool outside = false;
            for (j = 0; j != count; dest += 4, ++j)
            {
                V3* corner = corners;
                for (int k = 0; k != 8; ++corner, ++k)
                {
                    V3 cornerWorld;
                    vadd(cornerWorld, *corner, point);
                    float dx = cornerWorld[0] * dest[0];
                    float dist = dx + cornerWorld[1] * dest[1] + cornerWorld[2] * dest[2];
                    if (dist + dest[3] < 0.0f)
                        break;
                }
                if (k == 8)
                {
                    outside = true;
                    break;
                }
            }
            if (outside)
            {
                ++array;
                ++active;
                continue;
            }
            array->fNear = nearPlane;
            array->pSpriteClipPlanes = &m_planes;
            array->lNumSprites = sprites->lNumSprites;
            array->pSprites = sprites->pSprites;
            array->fDirectionScale = scale;
            render->DrawSpriteArrayBox(handle, matrix, position,
                zero, 1.0e10f, array);
            ++array;
            ++active;
        }
    }
    else
        ZCubeGrid::Draw(render, camera, matrix, position);
}

ZParticleBox::ZParticleBox(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    vset(m_spawnMul, 0.0f, 0.0f, 0.0f);
    vset(m_spawnAdd, 0.0f, -1.0f, 0.0f);
    vset(m_size, 100.0f, 100.0f, 100.0f);
    m_handle = 0;
    m_count = 0;
    m_particles = 0;
    m_sprites = 0;
    m_lastUpdate = -1.0f;
}

ZParticleBox::~ZParticleBox()
{
    if (m_particles)
        delete[] m_particles;
    if (m_sprites)
    {
        delete[] m_sprites->pSprites;
        delete m_sprites;
    }
}

void ZParticleBox::CalcCenSize()
{
    SetClampedBounds(this, m_size);
}

void ZParticleBox::CopyData(const ZGEOM* source)
{
    ZSTDOBJ::CopyData(source);
    Display(true);
}

void ZParticleBox::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    block->Get(m_size, 3);
    block->Get(m_spawnMul, 3);
    block->Get(m_spawnAdd, 3);
    float inverse[3] = { 1.0f / m_size[0], 1.0f / m_size[1], 1.0f / m_size[2] };
    vmul(m_spawnMul, inverse);
    vmul(m_spawnAdd, inverse);
    if (block->GetType() == DataTag::Float)
        block->Get(&m_speedScale, 1);
    block->Get(&m_count, 1);
    // The extra version-three value is overwritten by the common read.
    if (block->GetType() == DataTag::Long)
        block->Get(&m_particleSize, 1);
    block->Get(&m_particleSize, 1);
    block->Get(&m_particleDepth, 1);
    if (block->GetType() == DataTag::Long)
    {
        unsigned int value;
        float f;
        block->Get(&value, 1);
        block->Get(&f, 1);
        block->Get(&f, 1);
        block->Get(&f, 1);
        block->Get(&value, 1);
        block->Get(&m_handle, 1);
    }
    else
    {
        char* name;
        block->Get(&name);
        block->Get(&m_handle, 1);
    }
    block->NextBlock();

    m_sprites = new SSpriteArrayBox;
    memset(m_sprites, 0, sizeof(SSpriteArrayBox));
    m_sprites->lNumSprites = m_count;
    m_sprites->pSpriteClipPlanes = 0;
    m_sprites->fDirectionScale = m_speedScale;
    if (m_speedScale != 0.0f)
        m_sprites->pSprites = reinterpret_cast<SSpriteArrayElement*>(new SSpriteArrayElementBoxDirection[m_count]);
    else
        m_sprites->pSprites = reinterpret_cast<SSpriteArrayElement*>(new SSpriteArrayElementBox[m_count]);
    m_particles = new ZParticle[m_count];
}

inline void ZParticleBox::InitBoxSprite(ZParticle* particle, SSpriteArrayElementBox* sprite,
    float scale, float& u, bool cycle)
{
    CalcSpawnSpeed(particle->speed);
    sprite->fScale = scale;
    sprite->fULeft = u;
    sprite->fURight = u + 0.25f;
    if (cycle)
    {
        u += 0.25f;
        if (u >= 1.0f)
            u = 0.0f;
    }
    SetHistoryMask(sprite, 0);
    vset(sprite->p, fast_fabs(GetRandom()), fast_fabs(GetRandom()), fast_fabs(GetRandom()));
}

void ZParticleBox::ClassInit()
{
    ZParticle* particle = m_particles;
    float scale = m_particleSize;
    unsigned int i;
    float u = 0.0f;
    if (m_speedScale != 0.0f)
    {
        SSpriteArrayElementBoxDirection* sprite = m_sprites->DirectionSprites();
        // Direction sprites are grouped by texture column. The plain sprites cycle.
        float fractions[] = { 0.4f, 0.7f, 0.9f, 1.0f };
        unsigned int group = 0;
        unsigned int limit = static_cast<unsigned int>(m_count * fractions[0]);
        for (i = 0; i != m_count; ++particle, ++sprite, ++i)
        {
            if (i > limit)
            {
                if (group < 3)
                    ++group;
                limit = static_cast<unsigned int>(m_count * fractions[group]);
                u += 0.25f;
                if (u >= 1.0f)
                    u = 1.0f;
            }
            InitBoxSprite(particle, sprite, scale, u, false);
            vset(sprite->vDirection, 0.0f, 0.0f, 0.0f);
            particle->history = 0;
        }
    }
    else
    {
        SSpriteArrayElementBox* sprite = m_sprites->BoxSprites();
        for (i = 0; i != m_count; ++particle, ++sprite, ++i)
        {
            InitBoxSprite(particle, sprite, scale, u, true);
            particle->history = 0;
        }
    }

    SSpriteArrayBox* array = m_sprites;
    array->fDirectionScale = 0.0f;
    array->fDirectionScale = m_speedScale;
    SetHistoryMask(array, 0);
    const float* extent = m_pBaseGeom->Size();
    V3 corners[8];
    float* first = corners[0];
    float size[3];
    vcpy(size, extent);
    BoxCorners(corners, size[0], size[1], size[2]);
    vcpy(array->vCornerBot0, corners[6]);
    vsub(array->vDirectionBot0, corners[2], corners[6]);
    vcpy(array->vCornerBot1, corners[5]);
    vsub(array->vDirectionBot1, corners[1], corners[5]);
    vcpy(array->vCornerTop0, corners[7]);
    vsub(array->vDirectionTop0, corners[3], corners[7]);
    vcpy(array->vCornerTop1, corners[4]);
    vsub(array->vDirectionTop1, first, corners[4]);
    array->lColor = 0x7f7f7f7f;
}

unsigned int ZParticleBox::CalcHistoryMask(unsigned int history) const
{
    int x = 1, y = 1, z = 1;
    unsigned int mask = 0;
    for (int i = 0; i != 10; ++i)
    {
        unsigned int direction = history & 7;
        history >>= 3;
        // Walk back across each boundary to the previous cell.
        switch (direction)
        {
        case ZCubeGrid::ZSubBox::PositiveX: --x; break;
        case ZCubeGrid::ZSubBox::NegativeX: ++x; break;
        case ZCubeGrid::ZSubBox::PositiveY: --y; break;
        case ZCubeGrid::ZSubBox::NegativeY: ++y; break;
        case ZCubeGrid::ZSubBox::PositiveZ: --z; break;
        case ZCubeGrid::ZSubBox::NegativeZ: ++z; break;
        }
        if (x > 2 || x < 0 || y > 2 || y < 0 || z > 2 || z < 0)
            break;
        mask |= HistoryBit(x, y, z);
    }
    return mask ? mask : ~0u;
}

void ZParticleBox::UpdateHistory(ZParticle* particle, SSpriteArrayElementBox* sprite, unsigned int direction) const
{
    particle->history = (particle->history << 3) | direction;
    unsigned int mask = CalcHistoryMask(particle->history);
    SetHistoryMask(sprite, mask);
}

void ZParticleBox::Update()
{
    TIMETYPE now = g_pSysInterface->m_frameTime;
    if (now.secs)
    {
        if (TIMETYPE::FromSeconds(m_lastUpdate).secs == now.secs)
            return;
        m_lastUpdate = AsSeconds(now);
    }
    UpdateParticlePositions();
}

inline void ZParticleBox::WrapPosition(ZParticle* particle, SSpriteArrayElementBox* sprite, int one)
{
    // The Windows tests compare signed float representations, including negative zero.
    const int* bits = reinterpret_cast<const int*>(sprite->p);
    if (bits[0] > one)
    {
        UpdateHistory(particle, sprite, ZCubeGrid::ZSubBox::PositiveX);
        sprite->p[0] -= 1.0f;
    }
    else if (bits[0] < 0)
    {
        UpdateHistory(particle, sprite, ZCubeGrid::ZSubBox::NegativeX);
        sprite->p[0] += 1.0f;
    }

    if (bits[1] > one)
    {
        UpdateHistory(particle, sprite, ZCubeGrid::ZSubBox::PositiveY);
        sprite->p[1] -= 1.0f;
    }
    else if (bits[1] < 0)
    {
        UpdateHistory(particle, sprite, ZCubeGrid::ZSubBox::NegativeY);
        sprite->p[1] += 1.0f;
    }

    if (bits[2] > one)
    {
        UpdateHistory(particle, sprite, ZCubeGrid::ZSubBox::PositiveZ);
        sprite->p[2] -= 1.0f;
    }
    else if (bits[2] < 0)
    {
        UpdateHistory(particle, sprite, ZCubeGrid::ZSubBox::NegativeZ);
        sprite->p[2] += 1.0f;
    }
}

void ZParticleBox::UpdateParticlePositions()
{
    float time = g_pSysInterface->m_frameDelta * 60.0f;
    ZParticle* particle = m_particles;
    float one = 1.0f;
    if (m_speedScale != 0.0f)
    {
        SSpriteArrayElementBoxDirection* sprite = m_sprites->DirectionSprites();
        for (unsigned int i = 0; i != m_count; ++particle, ++sprite, ++i)
        {
            vaddscalar(sprite->p, particle->speed, time);
            vscalar(sprite->vDirection, particle->speed, m_speedScale);
            WrapPosition(particle, sprite, *reinterpret_cast<int*>(&one));
        }
    }
    else
    {
        SSpriteArrayElementBox* sprite = m_sprites->BoxSprites();
        for (unsigned int i = 0; i != m_count; ++particle, ++sprite, ++i)
        {
            vaddscalar(sprite->p, particle->speed, time);
            WrapPosition(particle, sprite, *reinterpret_cast<int*>(&one));
        }
    }
}

void ZParticleBox::CalcSpawnSpeed(float* speed)
{
    // VC6 evaluates the three samples from right to left.
    vset(speed, GetRandom(), GetRandom(), GetRandom());
    vmul(speed, m_spawnMul);
    vadd(speed, m_spawnAdd);
}

// The earlier EXE and SLUS keep the middle random draw even though only X and Z change.
inline void ZParticleBox::ModifySpeed(float* speed)
{
    float delta[3];
    vset(delta, GetRandom(), GetRandom(), GetRandom());
    vscalar(delta, 0.0001f);
    delta[1] = 0.0f;
    vadd(speed, delta);
}

float ZParticleBox::GetRandom()
{
    return g_pSysInterface->Rand("Z:\\code\\engine\\geomsbase\\zparticlebox.cpp", 994) * (1.0f / 16383.0f) - 1.0f;
}

void ZParticleBox::Draw(ZRender* render, ZCAMERA*, const float* matrix, const float* position)
{
    render->DrawScaledPrim(BasePrim::Box, matrix, position, m_pBaseGeom->Size());
    Update();
    float center[3] = { 0.0f, 0.0f, 0.0f };
    render->DrawSpriteArrayBox(m_handle, matrix, position,
        center, 1.0e10f, m_sprites);
}

bool ZParticleBox::Load(ZLoadGame* game)
{
    if (!ZSTDOBJ::Load(game))
        return false;
    ClassInit();
    return true;
}

char* pZParticleBoxParameters =
    "float vSize[3]={100,100,100};"
    "float vSpawnMul[3]={0,0,0};"
    "float vSpawnAdd[3]={0,-1,0};"
    "float fSpeedScale=0;"
    "int32 lNrParticles=1000;"
    "float fParticleSize=10;"
    "float fParticleDepth=2000;"
    "GEOMTEX tganame;"
    "@int ParticleInstances;";

char* pZCubeGridParticleParameters =
    "ZGEOMREF rParticleBox;"
    "int Alpha=255;"
    "color Color=10526880;";

char* pZCameraOverlayParameters =
    "bool bLockup=true;"
    "float vWindSpeed[3]={0,10,0};"
    "float fPixelSize=1;"
    "float fRollWindAlign=0.5f;"
    "int vSubDivisions[2]={1,1};"
    "float vFadeAnglesUp[2]={40,90};"
    "float vFadeAnglesDown[2]={80,90};"
    "@int lSpritesPrim;";
