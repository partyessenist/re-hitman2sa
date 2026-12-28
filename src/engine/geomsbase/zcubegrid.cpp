#include "engine/classinfo.h"
#include "engine/geomsbase/zcubegrid.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomcenter.h"
#include "engine/geomsbase/zcubegrid_inline.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/baseprim.h"

#include <string.h>

__declspec(dllexport) ZGEOMCLASSINFO ZCubeGrid_ClassInfo("ZCubeGrid", sizeof(ZCubeGrid), "ZSTDOBJ", 0x2000e7, 0, 0,
    ZGEOMAllocator<ZCubeGrid>::AllocOne);

ZCubeGrid::ZCubeGrid(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    vset(m_size, 100.0f, 100.0f, 100.0f);
    vset(m_center, 0.0f, 0.0f, 0.0f);
    m_count = 0;
    m_boxes = 0;
}

ZCubeGrid::~ZCubeGrid()
{
    if (m_boxes)
        delete[] m_boxes;
}

void ZCubeGrid::CalcCenSize()
{
    m_pBaseGeom->SetCen(m_center);
    SetClampedBounds(this, m_size);
}

void ZCubeGrid::CopyData(const ZGEOM* source)
{
    ZSTDOBJ::CopyData(source);
    Display(true);
}

void ZCubeGrid::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    void* data;
    int length = block->Get(&data);
    if (length > 0)
    {
        char* buffer = static_cast<char*>(data);
        struct Header
        {
            unsigned int version;
            unsigned int count; // The loader derives it from the block length.
            V3 size;
            V3 step;
        } header;
        memcpy(&header, buffer, sizeof(header));
        if (header.version >= 1)
        {
            m_count = (length - sizeof(header)) / sizeof(ZSubBox);
            vcpy(m_size, header.size);
            m_boxes = new ZSubBox[m_count];
            vcpy(m_step, header.step);
            memcpy(m_boxes, buffer + sizeof(header), m_count * sizeof(ZSubBox));
        }
        ZSubBox* box = m_boxes;
        bool first = true;
        float point[3];
        float minimum[3], maximum[3];
        for (unsigned int i = 0; i != m_count; ++i)
        {
            if (box->flags & ZSubBox::Disabled)
            {
                ++box;
                continue;
            }
            V3* corner = box->corners;
            for (int j = 0; j < 8; ++j, ++corner)
            {
                vadd(point, box->center, *corner);
                if (first)
                {
                    first = false;
                    vcpy(minimum, point);
                    vcpy(maximum, point);
                }
                else
                {
                    vmin(minimum, point);
                    vmax(maximum, point);
                }
            }
            ++box;
        }
        vsub(m_size, maximum, minimum);
        vscalar(m_size, 0.5f);
        vsub(m_center, maximum, m_size);
    }

    if (!m_boxes)
    {
        m_boxes = new ZSubBox[1];
        memset(m_boxes, 0, sizeof(ZSubBox));
        ZSubBox* box = m_boxes;
        vset(m_size, 100.0f, 100.0f, 100.0f);
        m_count = 1;
        box->index = 1;
        BoxCorners(box->corners, 100.0f, 100.0f, 100.0f);
        vset(m_step, 100.0f, 100.0f, 100.0f);
    }
    block->NextBlock();
}

void ZCubeGrid::CopyTriangle(float* output, const float* a, const float* b, const float* c) const
{
    vcpy(output, a);
    vcpy(output + 3, b);
    vcpy(output + 6, c);
}

// SLUS also emits all twelve triangles without testing any neighbor.
inline void ZCubeGrid::GetBoxTriangles(float* output, const ZSubBox* box) const
{
    const bool exposedOnly = false;
#include "zcubegrid_faces.inl"
}

ZCubeGrid::ZSubBox* ZCubeGrid::GetSubBoxFromIndex(unsigned int index) const
{
    if (!index)
        return 0;
    return &m_boxes[index - 1];
}

unsigned int ZCubeGrid::GetOneWayDisabledBoxTriangles(float* output, const ZSubBox* box) const
{
    const bool exposedOnly = true;
#include "zcubegrid_faces.inl"
    return count;
}

void ZCubeGrid::GetThetrasFromSubBox(float* output, const ZSubBox* box) const
{
    // Five tetrahedra, four offsets into the corner coordinates each.
    int vertices[20] = {
        0, 3, 9, 12, 3, 6, 9, 18, 3, 12, 15, 18,
        9, 18, 21, 12, 3, 9, 12, 18
    };
    for (int i = 0; i != 20; output += 3, ++i)
        vadd(output, reinterpret_cast<const float*>(box->corners) + vertices[i], box->center);
}

bool ZCubeGrid::CheckPointInsideThetra(const float* point, const float* tetra) const
{
    int faces[4][3] = { {0, 3, 6}, {9, 3, 0}, {9, 6, 3}, {9, 0, 6} };
    for (int i = 0; i != 4; ++i)
    {
        float a[3], b[3], c[3], normal[3];
        vcpy(a, tetra + faces[i][0]);
        vsub(b, tetra + faces[i][1], a);
        vsub(c, tetra + faces[i][2], a);
        vcross(normal, c, b);
        vsub(b, point, a);
        if (vdot(b, normal) > 0.0f)
            return false;
    }
    return true;
}

bool ZCubeGrid::CheckPointInsideSubBox(const float* point, const ZSubBox* box) const
{
    float tetra[60];
    GetThetrasFromSubBox(tetra, box);
    const float* current = tetra;
    for (int i = 0; i != 5; current += 12, ++i)
        if (CheckPointInsideThetra(point, current))
            return true;
    return false;
}

unsigned int ZCubeGrid::GetDisabledTrianglesWithinDistance(float* output, unsigned int capacity,
    float* value, const float* point, float distance) const
{
    float distance2 = distance * distance;
    unsigned int count = 0;
    const ZSubBox* box = m_boxes;
    for (unsigned int i = 0; i != m_count; ++i)
    {
        if (!(box->flags & ZSubBox::Disabled))
        {
            ++box;
            continue;
        }

        float radius = 0.0f;
        const V3* corner = box->corners;
        for (int j = 0; j != 8; ++corner, ++j)
        {
            float length = vlen2(*corner);
            if (radius < length)
                radius = length;
        }
        radius = fast_sqr(radius);
        if (vdist(point, box->center) < radius + distance)
        {
            if (CheckPointInsideSubBox(point, box))
            {
                *value = 0.0f;
                return 0;
            }
            float triangles[12 * 9];
            unsigned int n = GetOneWayDisabledBoxTriangles(triangles, box);
            float* tri = triangles;
            for (unsigned int k = 0; k != n; tri += 9, ++k)
            {
                float a[3], b[3], normal[3];
                vsub(a, tri + 3, tri);
                vsub(b, tri + 6, tri);
                vcross(normal, a, b);
                vsub(a, tri, point);
                if (vdot(a, normal) > 0.0f)
                {
                    vnorm(normal);
                    if (DistanceTriangleAndPoint(point, normal, tri, tri + 3, tri + 6) < distance2)
                    {
                        mcpy(output, tri);
                        if (++count == capacity)
                        {
                            *value = 1.0e38f;
                            return count;
                        }
                        output += 9;
                    }
                }
            }
        }
        ++box;
    }
    *value = 1.0e38f;
    return count;
}

// Retained on SLUS and in the earlier EXE. Retail draws single edges only.
inline void ZCubeGrid::Draw3Lines(ZRender* render, const float* a, const float* b, const float* c,
    const float* d, const float* matrix, const float* position)
{
    float end[3], start[3], axes[9];
    vmmul(start, a, matrix);
    vadd(start, position);
    vmmul(end, b, matrix);
    vadd(end, position);
    vsub(axes + 6, end, start);
    vmmul(end, c, matrix);
    vadd(end, position);
    vsub(axes + 3, end, start);
    vmmul(end, d, matrix);
    vadd(end, position);
    vsub(axes, end, start);
    render->DrawBasePrim(BasePrim::UnitAxes, axes, start);
}

void ZCubeGrid::DrawLine(ZRender* render, const float* a, const float* b,
    const float* matrix, const float* position)
{
    float start[3], end[3], axes[9];
    vmmul(start, a, matrix);
    vadd(start, position);
    vmmul(end, b, matrix);
    vadd(end, position);
    vsub(axes + 6, end, start);
    vset(axes + 3, 0.0f, 1.0f, 0.0f);
    vset(axes, 0.0f, 0.0f, 1.0f);
    render->DrawBasePrim(BasePrim::CubeGridLine, axes, start);
}

void ZCubeGrid::Draw(ZRender* render, ZCAMERA*, const float* matrix, const float* position)
{
    const ZSubBox* box = m_boxes;
    for (unsigned int i = 0; i != m_count; ++box, ++i)
    {
        float center[3];
        vmmul(center, box->center, matrix);
        vadd(center, position);

        unsigned int edges = ~0u;
        if (box->neighbors[ZSubBox::PositiveX]) edges &= ~0x311u;
        if (box->neighbors[ZSubBox::NegativeX]) edges &= ~0xc44u;
        if (box->neighbors[ZSubBox::PositiveY]) edges &= ~0x988u;
        if (box->neighbors[ZSubBox::NegativeY]) edges &= ~0x622u;
        if (box->neighbors[ZSubBox::PositiveZ]) edges &= ~0x00fu;
        if (box->neighbors[ZSubBox::NegativeZ]) edges &= ~0x0f0u;

        const V3* p = box->corners;
        if (edges & 0x001) DrawLine(render, p[0], p[1], matrix, center);
        if (edges & 0x002) DrawLine(render, p[1], p[2], matrix, center);
        if (edges & 0x004) DrawLine(render, p[2], p[3], matrix, center);
        if (edges & 0x008) DrawLine(render, p[3], p[0], matrix, center);
        if (edges & 0x010) DrawLine(render, p[4], p[5], matrix, center);
        if (edges & 0x020) DrawLine(render, p[5], p[6], matrix, center);
        if (edges & 0x040) DrawLine(render, p[6], p[7], matrix, center);
        if (edges & 0x080) DrawLine(render, p[7], p[4], matrix, center);
        if (edges & 0x100) DrawLine(render, p[0], p[4], matrix, center);
        if (edges & 0x200) DrawLine(render, p[1], p[5], matrix, center);
        if (edges & 0x400) DrawLine(render, p[2], p[6], matrix, center);
        if (edges & 0x800) DrawLine(render, p[3], p[7], matrix, center);
    }
}

char* pZCubeGridParameters =
    "data SubBoxes;";
