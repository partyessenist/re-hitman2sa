#include "zgeom.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/dblk.h"
#include "engine/drawing/renderbase.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/reftab_run.h"

class ZDebugGeom : public ZGEOM
{
public:
    ZDebugGeom(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZDebugGeom();
    virtual void CalcCenSize() {}
    virtual void CopyDataBlock(DBLK* block);
    virtual void Draw(ZRender* renderer, ZCAMERA* camera, const float* transform, const float* position);

    unsigned int AddLine(const float* p1, const float* p2, unsigned int color);
    bool ModifyLine(unsigned int id, const float* p1, const float* p2, unsigned int color);
    bool RemoveLine(unsigned int id);
    unsigned int AddTriangle(const float* p1, const float* p2, const float* p3, unsigned int color);
    bool ModifyTriangle(unsigned int id, const float* p1, const float* p2, const float* p3, unsigned int color);
    bool RemoveTriangle(unsigned int id);
    unsigned int AddBox(const float* m, const float* p, const float* s, unsigned int color, bool solid);
    bool ModifyBox(unsigned int id, const float* m, const float* p, const float* s, unsigned int color, bool solid);
    bool RemoveBox(unsigned int id);

    unsigned int m_nextId;
    REFTAB* m_lines;
    REFTAB* m_triangles;
    REFTAB* m_boxes;
};

__declspec(dllexport) ZGEOMCLASSINFO ZDebugGeom_ClassInfo("ZDebugGeom", sizeof(ZDebugGeom), "ZGEOM", 0xe3, 0, 0,
    ZGEOMAllocator<ZDebugGeom>::AllocOne);

ZDebugGeom::ZDebugGeom(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGEOM(info, name, base), m_nextId(1)
{
    m_lines = new REFTAB(32, sizeof(SRenderDebugGeomLine) / sizeof(unsigned int));
    m_triangles = new REFTAB(32, sizeof(SRenderDebugGeomTriangle) / sizeof(unsigned int));
    m_boxes = new REFTAB(32, sizeof(SRenderDebugGeomBox) / sizeof(unsigned int));
}

ZDebugGeom::~ZDebugGeom()
{
    delete m_lines;
    delete m_triangles;
    delete m_boxes;
}

void ZDebugGeom::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    int unused;
    block->Get(&unused, 1);
    block->NextBlock();
}

void ZDebugGeom::Draw(ZRender* renderer, ZCAMERA* camera, const float* transform, const float*)
{
    if (g_pSysInterface->m_debug && !transform)
    {
        float axes[9];
        mreset(axes);
        float position[3];
        position[0] = position[1] = position[2] = 0.0f;
        camera->GetLocalMatPos(axes, position);
        renderer->DrawDebugGeoms(axes, position, m_lines, m_triangles, m_boxes);
    }
}

static inline unsigned int DebugColor(unsigned int color)
{
    if (!(color & 0xff000000))
        color |= 0xff000000;
    return color;
}

static inline REF* FindDebugRecord(REFTAB*& table, unsigned int id)
{
    if (table)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(table, it, ref)
            if (*ref == id)
                return ref;
    }
    return 0;
}

static inline void SetDebugLine(SRenderDebugGeomLine* line, const float* p1, const float* p2, unsigned int color)
{
    vcpy(line->p1, p1);
    vcpy(line->p2, p2);
    line->lColor = DebugColor(color);
}

inline unsigned int ZDebugGeom::AddLine(const float* p1, const float* p2, unsigned int color)
{
    SRenderDebugGeomLine* line = reinterpret_cast<SRenderDebugGeomLine*>(m_lines->Add(m_nextId));
    SetDebugLine(line, p1, p2, color);
    return m_nextId++;
}

inline bool ZDebugGeom::ModifyLine(unsigned int id, const float* p1, const float* p2, unsigned int color)
{
    REF* ref = FindDebugRecord(m_lines, id);
    if (!ref)
        return false;
    SRenderDebugGeomLine* line = reinterpret_cast<SRenderDebugGeomLine*>(ref + 1);
    SetDebugLine(line, p1, p2, color);
    return true;
}

inline bool ZDebugGeom::RemoveLine(unsigned int id)
{
    return m_lines->RemoveIfExists(id);
}

unsigned int ZDebugGeom::AddTriangle(const float* p1, const float* p2, const float* p3, unsigned int color)
{
    SRenderDebugGeomTriangle* triangle = reinterpret_cast<SRenderDebugGeomTriangle*>(m_triangles->Add(m_nextId));
    vcpy(triangle->p1, p1);
    vcpy(triangle->p2, p2);
    vcpy(triangle->p3, p3);
    triangle->lColor = DebugColor(color);
    return m_nextId++;
}

bool ZDebugGeom::ModifyTriangle(unsigned int id, const float* p1, const float* p2, const float* p3,
    unsigned int color)
{
    REF* ref = FindDebugRecord(m_triangles, id);
    if (!ref)
        return false;
    SRenderDebugGeomTriangle* triangle = reinterpret_cast<SRenderDebugGeomTriangle*>(ref + 1);
    vcpy(triangle->p1, p1);
    vcpy(triangle->p2, p2);
    // Both the PC prototype and SLUS write the third point over the second.
    vcpy(triangle->p2, p3);
    triangle->lColor = DebugColor(color);
    return true;
}

bool ZDebugGeom::RemoveTriangle(unsigned int id)
{
    return m_triangles->RemoveIfExists(id);
}

static inline void SetDebugBox(SRenderDebugGeomBox* box, const float* m, const float* p, const float* s,
    unsigned int color, bool solid)
{
    mcpy(box->m, m);
    vcpy(box->p, p);
    vcpy(box->s, s);
    box->lColor = DebugColor(color);
    box->bSolid = solid;
}

inline unsigned int ZDebugGeom::AddBox(const float* m, const float* p, const float* s, unsigned int color, bool solid)
{
    SRenderDebugGeomBox* box = reinterpret_cast<SRenderDebugGeomBox*>(m_boxes->Add(m_nextId));
    SetDebugBox(box, m, p, s, color, solid);
    return m_nextId++;
}

inline bool ZDebugGeom::ModifyBox(unsigned int id, const float* m, const float* p, const float* s,
    unsigned int color, bool solid)
{
    REF* ref = FindDebugRecord(m_boxes, id);
    if (!ref)
        return false;
    SRenderDebugGeomBox* box = reinterpret_cast<SRenderDebugGeomBox*>(ref + 1);
    SetDebugBox(box, m, p, s, color, solid);
    return true;
}

inline bool ZDebugGeom::RemoveBox(unsigned int id)
{
    return m_boxes->RemoveIfExists(id);
}
