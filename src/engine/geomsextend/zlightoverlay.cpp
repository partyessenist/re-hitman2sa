#include "engine/classinfo.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/spritearray_inline.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/system/sysinterface.h"
#include "engine/system/module_debug.h"

// PS2 zlightoverlay.cpp supplies the nested type and method names.
// Provisional member names follow pLightOverlayParameters and the compiled
// FlareInstances array. Draw submits the six flare slots only.
class ZLightOverlay : public ZSTDOBJ
{
public:
    enum { TypeID = 0x2000fc };

    ZLightOverlay(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZLightOverlay();
    virtual void CalcCenSize();
    virtual void CopyData(const ZGEOM*);
    virtual void CopyDataBlock(DBLK*);
    virtual void ClassInit();
    virtual bool Load(ZLoadGame*);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);

    enum { FlareCount = 6, OcclusionSamples = 8 };
    struct ZFlare
    {
        unsigned int prim;
        float depth, size;
    };
    struct OverlayData
    {
        unsigned int feedbackPrim;
        ZFlare flares[FlareCount];
    };

    void InitSprites();
    void InitFeedBackSprite();
    SSpriteArray* InitFlare(ZFlare*);
    unsigned int CalcTrans(ZCAMERA*, const float*) const;

    float m_radius;
    float m_fallOff;
    float m_hotSpot;
    OverlayData m_data;
    SSpriteArray* m_flares[FlareCount];
    SSpriteArray* m_feedback;
};

__declspec(dllexport) ZGEOMCLASSINFO ZLightOverlay_ClassInfo("ZLightOverlay", sizeof(ZLightOverlay), "ZSTDOBJ", ZLightOverlay::TypeID, 20000, 0,
    ZGEOMAllocator<ZLightOverlay>::AllocOne);

ZLightOverlay::ZLightOverlay(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_radius = 100.0f;
    m_hotSpot = 0.5f;
    m_fallOff = 1.0f;
    m_feedback = 0;
}

ZLightOverlay::~ZLightOverlay()
{
    if (m_feedback)
    {
        delete m_feedback->pSpritesRaw;
        delete m_feedback;
    }
}

void ZLightOverlay::CalcCenSize()
{
    V3 size, center;
    vset(size, m_radius, m_radius, m_radius);
    vset(center, 0.0f, 0.0f, 0.0f);
    m_pBaseGeom->SetSize(size);
    float radius = m_radius;
    m_pBaseGeom->SetRadius(radius);
    m_pBaseGeom->SetCen(center);
}

void ZLightOverlay::CopyData(const ZGEOM* source)
{
    ModuleDebugBreak();
    ZGEOM::CopyData(source);
    if (source->IsDerivedFrom(ZLightOverlay::TypeID))
    {
        const ZLightOverlay* other = static_cast<const ZLightOverlay*>(source);
        m_data = other->m_data;
        m_hotSpot = other->m_hotSpot;
        m_fallOff = other->m_fallOff;
        m_radius = other->m_radius;
    }
}

void ZLightOverlay::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    block->Get(&m_radius, 1);
    block->Get(&m_hotSpot, 1);
    block->Get(&m_fallOff, 1);
    block->Goto(-1);
    // The 21 packed words end with two unused zeros.
    block->Get(reinterpret_cast<unsigned int*>(&m_data), sizeof(OverlayData) / sizeof(unsigned int));
    block->NextBlock();
}

void ZLightOverlay::ClassInit()
{
    InitSprites();
}

bool ZLightOverlay::Load(ZLoadGame* game)
{
    ZGEOM::Load(game);
    InitSprites();
    return true;
}

void ZLightOverlay::InitSprites()
{
    InitFeedBackSprite();
    for (unsigned int i = 0; i != FlareCount; ++i)
        m_flares[i] = InitFlare(&m_data.flares[i]);
}

void ZLightOverlay::InitFeedBackSprite()
{
    m_feedback = new SSpriteArray;
    m_feedback->lNumSprites = 1;
    m_feedback->pSpritesRaw = new SSpriteArrayElementRaw;
    SSpriteArrayElementRaw* sprite = m_feedback->pSpritesRaw;
    REH2_INIT_OVERLAY_SPRITE(sprite, m_radius * 2.0f);
}

SSpriteArray* ZLightOverlay::InitFlare(ZFlare* flare)
{
    if (flare->size == 0.0f)
        return 0;
    SSpriteArray* array = new SSpriteArray;
    array->lNumSprites = 1;
    array->pSprites = new SSpriteArrayElement;
    SSpriteArrayElement* sprite = array->pSprites;
    sprite->lColor = ~0u;
    vset(sprite->p, 0.0f, 0.0f, 0.0f);
    return array;
}

unsigned int ZLightOverlay::CalcTrans(ZCAMERA* camera, const float* point) const
{
    V3 corner = {0.5f, -0.5f, 0.0f};
    V3 projected;
    projected[2] = point[2];
    camera->Proj3D(projected, corner);
    float radius = (projected[0] < projected[1] ? projected[0] : projected[1]) + m_radius;
    float distance = v2len(point) / radius;
    if (distance > m_fallOff)
        return 0;
    if (distance < m_hotSpot)
        return 255;
    return unsigned((1.0f - (distance - m_hotSpot) / (m_fallOff - m_hotSpot)) * 255.0f);
}

void ZLightOverlay::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    const float flareDepth = 5.0f;
    if (position[2] < flareDepth)
        return;
    unsigned int alpha = CalcTrans(camera, position);
    if (!alpha)
        return;

    M33 identity;
    mreset(identity);
    V2 screen, projected;
    camera->Proj2D(screen, position);
    V3 spritePos, lightPos;
    vset(spritePos, 0.0f, 0.0f, flareDepth);
    vset(lightPos, 0.0f, 0.0f, position[2]);
    if (lightPos[2] > camera->m_viewDistance)
        lightPos[2] = camera->m_viewDistance;
    camera->Proj3D(lightPos, screen);

    V3 center, origin, light, offset, angles;
    vset(center, 0.0f, 0.0f, 0.0f);
    vset(origin, 0.0f, 0.0f, 0.0f);
    vset(light, 0.0f, 0.0f, 0.0f);
    unsigned int hits = 0;
    vset(offset, 0.0f, 0.1f * m_radius, 0.0f);
    vset(angles, 0.0f, 0.0f, 2.0f * 3.14159265f / OcclusionSamples);
    camera->GetRootPoint(origin);
    GetRootPoint(light);
    for (unsigned int i = 0; i != OcclusionSamples; ++i)
    {
        V3 ray;
        vcpy(ray, offset);
        camera->GetRootVect(ray);
        vadd(ray, light);
        vsub(ray, origin);
        SExtendedImpactInfo impact;
        impact.fPercent = 1.0f;
        if (g_pSysInterface->m_renderer->m_collision->CalcLineColi(
                &impact, GT_StdObjs, origin, ray, true, ~0u, true, true))
            ++hits;
        vrot(offset, angles);
    }
    alpha = unsigned(alpha * (1.0f - (float)hits / OcclusionSamples));
    unsigned int color = (alpha << 24) | 0xffffff;
    for (i = 0; i != FlareCount; ++i)
    {
        ZFlare* flare = m_data.flares + i;
        if (flare->size != 0.0f)
        {
            projected[0] = flare->size;
            projected[1] = -flare->size;
            camera->Proj3D(spritePos, projected);
            m_flares[i]->pSprites->fScale = spritePos[0];
            projected[0] = screen[0];
            projected[1] = screen[1];
            v2scalar(projected, 1.0f - flare->depth);
            camera->Proj3D(spritePos, projected);
            m_flares[i]->pSprites->lColor = color;
            render->DrawSpriteArray(flare->prim, identity, spritePos,
                center, 1.0e38f, m_flares[i]);
        }
    }
}

char* pLightOverlayParameters =
    "float fRadius=100;"
    "float fHotSpot=0.5f;"
    "float fFallOff=1.0f;"
    "GEOMTEX FeedBack;"
    "GEOMTEX Flare0;"
    "float fFlare0Depth=0;"
    "float fFlare0Size=1;"
    "GEOMTEX Flare1;"
    "float fFlare1Depth=0.2;"
    "float fFlare1Size=1;"
    "GEOMTEX Flare2;"
    "float fFlare2Depth=0.4;"
    "float fFlare2Size=1;"
    "GEOMTEX Flare3;"
    "float fFlare3Depth=0.6;"
    "float fFlare3Size=1;"
    "GEOMTEX Flare4;"
    "float fFlare4Depth=0.8;"
    "float fFlare4Size=1;"
    "GEOMTEX Flare5;"
    "float fFlare5Depth=1;"
    "float fFlare5Size=1;"
    "@int FlareInstances[21];";
