// The Windows declarations affect VC6 call ordering in Spline<float>::ToSplineTime.
#include <windows.h>
#include "engine/classinfo.h"
#include "engine/geomsbase/zshape.h"

__declspec(dllexport) ZGEOMCLASSINFO ZSHAPE_ClassInfo("ZSHAPE", sizeof(ZSHAPE), "ZGEOM", ZSHAPE::TypeID, 0, 0,
    ZGEOMAllocator<ZSHAPE>::AllocOne);

#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/dynamics/bezier.h"
#include "engine/geomsbase/zroom.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "engine/system/module_debug.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/system/sysinterface.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/zbasegeom.h"

ZSHAPE::ZSHAPE(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGEOM(info, name, base)
{
    length = -1.0f;
    splines = 0;
}

ZSHAPE::~ZSHAPE()
{
    if (splines)
        delete[] splines;
}

bool ZSHAPE::Save(ZSaveGame* game)
{
    if (!ZGEOM::Save(game))
        return false;
    if (splines)
        delete[] splines;
    splines = 0;
    *game << length;
    return true;
}

bool ZSHAPE::Load(ZLoadGame* game)
{
    if (!ZGEOM::Load(game))
        return false;
    *game >> length;
    return true;
}

static inline ZEngineDataBase* ShapeEngine()
{
    return g_pSysInterface->m_engine;
}

void ZSHAPE::CopyData(const ZGEOM* source)
{
    ZGEOM::CopyData(source);
    if (source->IsDerivedFrom(ZSHAPE::TypeID))
    {
        const ZSHAPE* shape = static_cast<const ZSHAPE*>(source);
        if (shape->splines)
        {
            splines = shape->splines;
            if (!ShapeEngine()->CheckInPackBuffer(shape->splines))
                g_pSysMem->AddLink(splines);
        }
    }
}

void ZSHAPE::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    block->NextBlock();
}

float* ZSHAPE::GetVertices()
{
    unsigned int prim = m_pBaseGeom->Prim();
    return g_pSysInterface->m_renderer->m_frame->GetPrimSplineVertices(prim);
}

int* ZSHAPE::GetIndices()
{
    unsigned int prim = m_pBaseGeom->Prim();
    return g_pSysInterface->m_renderer->m_frame->GetPrimSplineIndices(prim);
}

// Provisional views of the handles returned by the renderer. Windows
// curves and knots can start two bytes off a word boundary. Gameplay
// uses the first curve and ignores the closing edge of a closed line.
#pragma pack(push, 1)
struct ShapeCurve
{
    int knotCount;
    int closed;
};

struct ShapeControl
{
    V3 value;
};

struct ShapeKnot
{
    V3 point;
    V3 outgoing;
    V3 nextIncoming;
};
#pragma pack(pop)

enum { ControlsPerKnot = sizeof(ShapeKnot) / sizeof(ShapeControl) };

static inline int ShapeKnotCount(ZSHAPE* shape)
{
    return reinterpret_cast<ShapeCurve*>(shape->GetIndices())->knotCount;
}

static inline ShapeKnot* ShapeKnots(ZSHAPE* shape)
{
    return reinterpret_cast<ShapeKnot*>(shape->GetVertices());
}

static inline void DefineSegment(Spline<float>& spline, const float* segment)
{
    ShapeKnot* knot = reinterpret_cast<ShapeKnot*>(const_cast<float*>(segment));
    spline.Define(knot->point, knot->outgoing, knot->nextIncoming, knot[1].point);
}

void ZSHAPE::DefineSplines()
{
    splines = 0;
    if (m_pBaseGeom->Prim())
    {
        int count = ShapeKnotCount(this);
        splines = 0;
        if (count)
        {
            int segments = count - 1;
            splines = new Spline<float>[segments];
            ShapeKnot* knot = ShapeKnots(this);
            for (int i = 0; i != segments; ++i)
            {
                DefineSegment(splines[i], knot->point);
                ++knot;
            }
        }
    }
}

float ZSHAPE::GetClosestPoint(float best, const float* point, float step)
{
    float t = -step;
    float closest = 0.0f;
    best = 1.0e38f;
    while (t < 1.0)
    {
        t += step;
        if (t > 1.0f)
            t = 1.0f;
        float pos[3];
        GetSplinePos(pos, t);
        GetRootPoint(pos);
        float dist = vdist2(pos, point);
        if (dist < best)
        {
            best = dist;
            closest = t;
        }
    }
    return closest;
}

float ZSHAPE::GetEvenLen(float start, float end)
{
    if (!splines)
        DefineSplines();
    if (end < start)
    {
        float tmp = start;
        start = end;
        end = tmp;
    }
    start *= GetShapeLen();
    end *= GetShapeLen();
    int count = ShapeKnotCount(this) - 1;
    float total = 0.0f;
    float result = 0.0f;
    for (int i = 0; i != count; ++i)
    {
        if (end <= total)
            break;
        float len = splines[i].GetSplineLen();
        float next = total + len;
        if (next <= start)
        {
            total = next;
            continue;
        }
        if (start <= total)
        {
            if (next <= end)
                result += len;
            else
                return result + splines[i].GetEvenLen(0.0f, (end - total) / len);
        }
        else
        {
            if (next <= end)
                result += splines[i].GetEvenLen((start - total) / len, 1.0f);
            else
                return result + splines[i].GetEvenLen((start - total) / len, (end - total) / len);
        }
        total = next;
    }
    return result;
}

float ZSHAPE::GetShapeLen()
{
    if (length != -1.0f)
        return length;
    if (!m_pBaseGeom->Prim())
        return 0.0f;
    if (!splines)
        DefineSplines();
    int count = ShapeKnotCount(this) - 1;
    length = 0.0f;
    for (int i = 0; i != count; ++i)
        length += splines[i].GetSplineLen();
    return length;
}

// Keep the scan in each caller. VC6 expands GetSplineLen differently
// depending on which endpoint overload and final conversion it sees.
#define REH2_FIND_EVEN_SPLINE(splines, count, distance, i, total, len) \
    do { \
        total = 0.0f; \
        for (i = 0; i != (count); ++i) \
        { \
            len = (splines)[i].GetSplineLen(); \
            total += len; \
            if ((distance) <= total) \
                break; \
        } \
    } while (0)

// Keep the assertion with the final distance conversion. The split
// controls VC6's choice of which spline calls to inline in the scan.
__forceinline void ZSHAPE::FinishEvenSplinePos(int i, float* pos, float distance,
                                              float total, float len, bool exhausted)
{
    if (exhausted)
        ModuleDebugBreak();
    total -= len;
    splines[i].GetEvenPoint(pos, (distance - total) / len);
}

void ZSHAPE::GetEvenSplinePos(float* pos, float t)
{
    if (!splines)
        DefineSplines();
    int count = ShapeKnotCount(this) - 1;
    if (t <= 0.0f)
    {
        splines[0].GetPoint(pos, t);
        return;
    }
    if (1.0f <= t)
    {
        splines[count - 1].GetPoint(pos, t);
        return;
    }

    float shapeLen = GetShapeLen();
    float distance = t * shapeLen;
    float total;
    float len;
    int i;
    REH2_FIND_EVEN_SPLINE(splines, count, distance, i, total, len);
    FinishEvenSplinePos(i, pos, distance, total, len, i == count);
}

inline void ZSHAPE::FinishEvenSplinePos(int i, float* pos, float* velocity,
                                       float distance, float total, float len, bool exhausted)
{
    if (exhausted)
        ModuleDebugBreak();
    total -= len;
    splines[i].GetEvenPoint(pos, velocity, (distance - total) / len);
}

void ZSHAPE::GetEvenSplinePosVelocity(float* pos, float* velocity, float t)
{
    if (!m_pBaseGeom->Prim())
    {
        vset(pos, 0.0f, 0.0f, 0.0f);
        vset(velocity, 0.0f, 0.0f, 0.0f);
        return;
    }
    if (!splines)
        DefineSplines();
    int count = ShapeKnotCount(this) - 1;
    if (t <= 0.0f)
    {
        splines[0].GetPoint(pos, velocity, t);
        return;
    }
    if (1.0f <= t)
    {
        splines[count - 1].GetPoint(pos, velocity, t);
        return;
    }

    float distance = t * GetShapeLen();
    float total;
    float len;
    int i;
    REH2_FIND_EVEN_SPLINE(splines, count, distance, i, total, len);
    FinishEvenSplinePos(i, pos, velocity, distance, total, len, i == count);
}

#undef REH2_FIND_EVEN_SPLINE

float* ZSHAPE::GetSegment(float t, float* local)
{
    ShapeKnot* knots = ShapeKnots(this);
    t = t <= 0.0f ? 0.0f : t >= 1.0f ? 1.0f : t;
    int count = ShapeKnotCount(this);
    float width = 1.0f / (count - 1);
    float scale = 1.0f / width;
    int index = (int)(t * scale);
    if (index > count - 2)
        index = count - 2;
    if (t < 1.0f)
        t = (t - index * width) * scale;
    knots += index;
    if (local)
        *local = t;
    return knots->point;
}

float ZSHAPE::GetSegmentTimeFromPos(const float* segment, const float* point)
{
    Spline<float> spline;
    DefineSegment(spline, segment);
    float t, pos[3];
    spline.GetClosestPoint(point, t, pos, 10);
    return t;
}

static inline float SegmentBoundary(ZSHAPE* shape, const float* segment, int offset)
{
    int count = ShapeKnotCount(shape);
    ShapeKnot* knot = ShapeKnots(shape);
    for (int i = 0; i != count; ++i)
    {
        if (segment == knot->point)
            return (float)(i + offset) / (count - 1);
        ++knot;
    }
    return 0.0f;
}

float ZSHAPE::GetSegmentStartTime(const float* segment)
{
    return SegmentBoundary(this, segment, 0);
}

float ZSHAPE::GetSegmentEndTime(const float* segment)
{
    return SegmentBoundary(this, segment, 1);
}

float ZSHAPE::GetTimeFromPos(const float* point, const float* segment)
{
    ShapeControl* v = reinterpret_cast<ShapeControl*>(GetVertices());
    float best = 1.0e38f;
    const float* selected = 0;
    int index = 0;
    int count = ShapeKnotCount(this);
    if (segment)
    {
        int i = 0;
        for (; i != count; ++i)
        {
            if (segment == v->value)
            {
                selected = segment;
                index = i;
                break;
            }
            v += ControlsPerKnot;
        }
        if (!selected)
            ModuleDebugBreak();
    }
    else
    {
        for (int i = 0; i != count; ++i)
        {
            float* first = v->value;
            for (int j = 0; j != ControlsPerKnot; ++j)
            {
                float distance = vdist2(v->value, point);
                if (best > distance)
                {
                    best = distance;
                    selected = first;
                    index = i;
                }
                ++v;
            }
        }
    }
    float t = GetSegmentTimeFromPos(selected, point);
    return t / (count - 1) + (float)index / (count - 1);
}

float ZSHAPE::GetDistToSegment(float* pos, const float* segment, const float* point)
{
    Spline<float> spline;
    DefineSegment(spline, segment);
    float t;
    return spline.GetClosestPoint(point, t, pos, 10);
}

void ZSHAPE::GetSplinePos(float* pos, float t)
{
    float* v = GetSegment(t, &t);
    Spline<float> spline;
    DefineSegment(spline, v);
    spline.GetPoint(pos, t);
}

void ZSHAPE::GetSplineVelocity(float* velocity, float t)
{
    float pos[3];
    GetSplinePosVelocity(pos, velocity, t);
}

void ZSHAPE::GetSplinePosVelocity(float* pos, float* velocity, float t)
{
    float local;
    float* v = GetSegment(t, &local);
    Spline<float> spline;
    DefineSegment(spline, v);
    spline.GetPoint(pos, velocity, local);
}

float ZSHAPE::GetSplinePosVelocity(float* pos, float* velocity, float t, float* offset)
{
    GetSplinePosVelocity(pos, velocity, t);
    float distance = vlen(offset);
    float step = 0.001f;
    if (vdot(velocity, offset) > 0.0f)
        step = -0.001f;

    float sample[3];
    while (true)
    {
        float next = t - step;
        if (next < 0.0f)
        {
            GetSplinePosVelocity(pos, velocity, 0.0f);
            return 0.0f;
        }
        if (next > 1.0f)
        {
            GetSplinePosVelocity(pos, velocity, 1.0f);
            return 1.0f;
        }
        GetSplinePos(sample, next);
        if (vdist(pos, sample) > distance)
            break;
        step *= 2.0f;
    }

    while (fast_fabs(step) > 0.000001f)
    {
        t -= step;
        GetSplinePos(sample, t);
        float error = vdist(pos, sample) - distance;
        if (fast_fabs(error) < 0.1f)
            break;
        if (error > 0.0f)
            t += step;
        step *= 0.5f;
    }
    GetSplinePosVelocity(pos, velocity, t);
    return t;
}

void ZSHAPE::CalcCenSize()
{
    m_pBaseGeom->CalcCenSize(true);
}

void ZSHAPE::DebugDraw(float step)
{
    float random = (g_pSysInterface->FRand("Z:\\code\\engine\\geomsbase\\zshape.cpp", 485) + 1.0f) * 0.5f;
    int color = (int)(random * 4294967295.0f);
    float t = step;
    float pos[3], top[3], velocity[3], end[3];
    GetSplinePos(pos, 0.0f);
    GetRootPoint(pos);
    vcpy(top, pos);
    top[1] += 200.0;
    ShapeEngine()->m_pRoot->AddLine(pos, top, color);

    while (t < 1.0f - step)
    {
        GetSplinePosVelocity(pos, velocity, t);
        GetRootVect(velocity);
        vnorm(velocity);
        vscalar(velocity, 30.0f);
        GetRootPoint(pos);
        vcpy(top, pos);
        top[1] += 100.0;
        vadd(end, top, velocity);
        ShapeEngine()->m_pRoot->AddLine(pos, top, color);
        ShapeEngine()->m_pRoot->AddLine(top, end, color);
        t += step;
    }

    GetSplinePos(pos, 1.0f);
    GetRootPoint(pos);
    vcpy(top, pos);
    top[1] += 200.0;
    ShapeEngine()->m_pRoot->AddLine(pos, top, color);
}
