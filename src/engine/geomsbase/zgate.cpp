#include "zgate_inline.h"
#include "zroom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/dblk.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/baseprim.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include <string.h>

__declspec(dllexport) ZGEOMCLASSINFO ZGATE_ClassInfo("ZGATE", sizeof(ZGATE), "ZSTDOBJ", ZGATE::TypeID, 0, 0,
    ZGEOMAllocator<ZGATE>::AllocOne);

ZGATE::ZGATE(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_gates = 0;
    m_useSphereTest = false;
    m_open = true;
    m_linkHalfExtent = 10.0f;
    m_pfExtendFloor = true;
    m_pfEnabled = true;
    m_pBaseGeom->SetControl(BaseGeomControl::HasGate, 0);
    m_soundGraphId = -1;
    memset(m_vertices, 0, sizeof(m_vertices));
}

ZGATE::~ZGATE()
{
    delete m_gates;
}

bool ZGATE::Save(ZSaveGame* save)
{
    if (!ZGEOM::Save(save))
        return false;
    *save << m_open;
    *save << m_soundGraphId;
    return true;
}

bool ZGATE::Load(ZLoadGame* load)
{
    if (!ZGEOM::Load(load))
        return false;
    *load >> m_open;
    *load >> m_soundGraphId;
    return true;
}

void ZGATE::SetSoundGraphId(unsigned int id)
{
    m_soundGraphId = id;
}

void ZGATE::CopyData(const ZGEOM* source)
{
    ZGEOM::CopyData(source);
    memcpy(m_vertices, static_cast<const ZGATE*>(source)->m_vertices, sizeof(m_vertices));
}

void ZGATE::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    m_useCollisionQuad = false;
    double value;
    int flag;
    block->Get(&value, 1);
    block->Get(&flag, 1);
    m_pfExtendFloor = flag != 0;
    block->Get(&flag, 1);
    m_pfEnabled = flag != 0;
    block->Get(&flag, 1);
    m_useCollisionQuad = flag != 0;
    block->Get(m_vertices, 12);
    block->Get(&m_soundGraphId, 1);
    block->NextBlock();
    m_linkHalfExtent = 10.0f;
    m_pBaseGeom->SetControl(0, GeomCollision::Background | GeomCollision::Shot | GeomCollision::Sight);
}

eGlobalTreeType ZGATE::GetBoundTreeType()
{
    return GT_Gates;
}

void ZGATE::LinkGate(unsigned int ref)
{
    if (!m_gates)
        m_gates = new REFTAB(4);
    if (!m_gates->Exists(ref))
        m_gates->Add(ref);
}

void ZGATE::RemoveGate(unsigned int ref)
{
    if (m_gates)
    {
        m_gates->Remove(ref);
        if (!m_gates->Count())
        {
            delete m_gates;
            m_gates = 0;
        }
    }
}

inline void ZGATE::SetOpen(bool open)
{
    m_open = open;
    if (!open)
        m_useSphereTest = true;
    if (m_gates)
    {
        RefRun it;
        REH2_FOR_EACH_REF(m_gates, it, ref)
        {
            ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (gate)
            {
                if (open)
                    gate->Open();
                else
                    gate->Close();
            }
        }
    }
}

void ZGATE::Close()
{
    if (m_open)
        SetOpen(false);
}

void ZGATE::Open()
{
    if (!m_open)
        SetOpen(true);
}

void ZGATE::CalcCenSize()
{
    m_pBaseGeom->CalcCenSize(true);
    float size[3];
    vcpy(size, m_pBaseGeom->Size());
    REH2_CLAMP_EXTENTS(size);
    m_pBaseGeom->SetSize(size);
}

float ZGATE::CalcGateSize()
{
    return PolyArea(m_vertices, 4);
}

// The earlier EXE and SLUS take corners 1, 3, 2, 0. Retail loads them from DBLK.
inline void ZGATE::GetVerticesFromPrim()
{
    float vertices[12];
    g_pSysInterface->m_renderer->m_frame->GetVerticesXYZ(m_pBaseGeom->Prim(), vertices, 4);
    vcpy(m_vertices, vertices + 3);
    vcpy(m_vertices + 3, vertices + 9);
    vcpy(m_vertices + 6, vertices + 6);
    vcpy(m_vertices + 9, vertices);
}

void ZGATE::GetRootNormal(float* normal)
{
    float edges[2][3];
    vsub(edges[0], m_vertices + 3, m_vertices);
    vsub(edges[1], m_vertices + 6, m_vertices);
    vcross(normal, edges[0], edges[1]);
    vnorm(normal);
    GetRootVect(normal);
}

void ZGATE::LinkToOtherGates()
{
    REFTAB32 list;
    float size[3];
    m_pBaseGeom->GetSize(size);
    int axis = 0;
    if (size[1] < size[0])
        axis = 1;
    if (size[2] < size[axis])
        axis = 2;
    size[axis] = 5.0f;

    float matrix[9], pos[3], offset[3];
    GetRootTM(matrix, pos);
    vmmul(offset, m_pBaseGeom->Cen(), matrix);
    vadd(pos, offset);

    const float* points = GetVertices();
    float point[3];
    vcpy(point, points);
    GetRootPoint(point);

    g_pSysInterface->m_engine->m_pRoot->AddZGEOMBoxLst(
        GT_StdObjs, &list, matrix, pos, size, -1, -1, false);
    size[axis] = m_linkHalfExtent;
    {
        RefRun it;
        REH2_FOR_EACH_REF(&list, it, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (geom && !(geom->m_pBaseGeom->GetRadius() > 500.0f))
                geom->m_pBaseGeom->SetControl(BaseGeomControl::NearGate, 0);
        }
    }
    list.Clear();
    g_pSysInterface->m_engine->m_pRoot->AddZGEOMBoxLst(
        GT_Gates, &list, matrix, pos, size, BaseGeomControl::HasGate, -1, false);

    V3 poly[4];
    REH2_COPY_ROOT_GATE_QUAD(this, poly, points);
    float normal[3], basis[9];
    float firstEdge[3], secondEdge[3];
    vsub(firstEdge, poly[1], poly[0]);
    vsub(secondEdge, poly[2], poly[0]);
    vcross(normal, secondEdge, firstEdge);
    vsetlen(normal, 1.0f);
    createmat(basis, normal, 0);

    REFTAB* previous = m_gates;
    m_gates = 0;
    unsigned int self = g_pSysInterface->m_engine->GeomPtrToRef(this);
    float area = CalcGateSize();
    float rootNormal[3], otherNormal[3];
    GetRootNormal(rootNormal);

    {
        RefRun gates;
        REH2_FOR_EACH_REF(&list, gates, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (!geom || geom->m_classInfo->Type() != ZGATE::TypeID || geom == this)
                continue;
            ZGATE* gate = static_cast<ZGATE*>(geom);
            gate->GetRootNormal(otherNormal);
            if (vdot(rootNormal, otherNormal) > -0.995f)
                continue;

            const float* vertices = gate->GetVertices();
            float otherPoint[3];
            {
                float delta[3];
                vcpy(otherPoint, vertices);
                gate->GetRootPoint(otherPoint);
                vsub(delta, otherPoint, point);
                if (fast_fabs(vdot(rootNormal, delta)) > 7.0f)
                    continue;
            }
            if (gate->Parent() == Parent())
            {
                // Windows dispatches both parent queries again on this path.
                Parent();
                gate->Parent();
                continue;
            }
            float otherArea = gate->CalcGateSize();
            if (otherArea > area * 64.0f || area > otherArea * 64.0f)
                continue;

            {
                // Reverse the other gate winding before computing common area.
                V3 other[4];
                float intersection[24];
                vcpy(other[3], vertices);
                vcpy(other[2], vertices + 3);
                vcpy(other[1], vertices + 6);
                vcpy(other[0], vertices + 9);
                REH2_GATE_ROOT_POINTS(gate, other);

                int n = MakeInclusivePolygon(intersection, other[0], 4, poly[0], 4, normal);
                float a = PolyArea(poly[0], 4);
                float b = PolyArea(other[0], 4);
                float overlap = PolyArea(intersection, n);
                if (b < a)
                    a = b;
                if (overlap < a * 0.05f)
                    continue;
            }

            LinkGate(ref);
            RefRun old;
            bool found = false;
            if (previous)
            {
                REH2_FOR_EACH_REF(previous, old, link)
                {
                    if (ref == link)
                    {
                        previous->RunDelRef(&old);
                        found = true;
                        break;
                    }
                }
            }
            if (!found)
                gate->LinkGate(self);
        }
    }

    if (previous)
    {
        RefRun it;
        REH2_FOR_EACH_REF(previous, it, link)
        {
            ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(link));
            if (gate)
                gate->RemoveGate(self);
        }
        delete previous;
    }
}

REFTAB* ZGATE::GetGates()
{
    return m_gates;
}

bool ZGATE::IsOpen()
{
    return m_open;
}

void ZGATE::Draw(ZRender* render, ZCAMERA*, const float* matrix, const float* position)
{
    if (!(m_control & 1))
        return;

    float a[3], b[3], c[3], d[3];
    vmmul(a, m_vertices, matrix);
    vmmul(b, m_vertices + 3, matrix);
    vmmul(c, m_vertices + 6, matrix);
    vmmul(d, m_vertices + 9, matrix);
    vadd(a, position);
    vadd(b, position);
    vadd(c, position);
    vadd(d, position);
    if (m_gates && m_gates->Count())
    {
        render->DrawTrianglePrim(a, b, c, BasePrim::Triangle);
        render->DrawTrianglePrim(c, d, a, BasePrim::Triangle);
    }
    else
    {
        render->DrawTrianglePrim(a, b, c, BasePrim::UnlinkedGateTriangle);
        render->DrawTrianglePrim(c, d, a, BasePrim::UnlinkedGateTriangle);
    }
}
