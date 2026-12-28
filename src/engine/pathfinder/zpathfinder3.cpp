#define REH2_SOURCE_FILE "Z:\\code\\engine\\pathfinder\\zpathfinder3.cpp"

#include <string.h>
#include "engine/geomsbase/eventtype.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "zpathfinder3.h"
#include "engine/classinfo.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/geomsbase/zgate_inline.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zbasegeom_command.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/extpolymath.h"
#include "zpfoctreepacked.h"
#include "engine/geomsextend/zpathfinderblocker.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/module_debug.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/cchkpntlst.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/zstdobj.h"

#pragma pack(push, 1)
class CFindPathContext : public CContext
{
public:
    explicit CFindPathContext(STimeSliceControl* control);

    CFindPath3Context_packed m_packed;
};

class CRespondToRequestContext : public CContext
{
public:
    explicit CRespondToRequestContext(STimeSliceControl* control);

    CFindPathContext m_find;
};

class CClassFrameUpdateContext : public CContext
{
public:
    explicit CClassFrameUpdateContext(STimeSliceControl* control);

    CRespondToRequestContext m_respond;
    SPathRequest m_request;
    bool m_pending;
};
#pragma pack(pop)

CFindPathContext::CFindPathContext(STimeSliceControl* control)
    : CContext(control), m_packed(control)
{
    strcpy(m_name, "CFindPathContext");
}

CRespondToRequestContext::CRespondToRequestContext(STimeSliceControl* control)
    : CContext(control), m_find(control)
{
    strcpy(m_name, "CRespondToRequestContext");
}

CClassFrameUpdateContext::CClassFrameUpdateContext(STimeSliceControl* control)
    : CContext(control), m_respond(control)
{
    m_pending = false;
    strcpy(m_name, "CClassFrameUpdateContext");
}

int ZPathfinder3::ClassCommand(unsigned short command, void* data)
{
    ZGEOM::ClassCommand(command, data);
    return 0;
}

void ZPathfinder3::ClassFrameUpdate()
{
    ProcessQueue(false);
}

void ZPathfinder3::ProcessQueue(bool force)
{
    CClassFrameUpdateContext* frame = m_frame;
    bool previous;
    if (m_time && force)
        previous = m_time->Enable(false);
    frame->Begin();
    if (frame->BeginTimeSlice())
    {
        if (m_time)
            m_time->Reset();
        frame->m_pending = m_queue->PeekRequest(&frame->m_request);
        while (frame->m_pending && !frame->m_request.m_user)
        {
            frame->m_pending = m_queue->GetRequest(&frame->m_request);
            frame->m_pending = m_queue->PeekRequest(&frame->m_request);
        }
        if (frame->EndTimeSlice())
        {
            if (m_time && force)
                m_time->Enable(previous);
            return;
        }
    }
    if (frame->BeginTimeSlice())
    {
        if (m_time)
            m_time->SetStartTime();
        if (frame->m_pending)
        {
            RespondToRequest(&frame->m_request, &frame->m_respond);
            if (!frame->m_respond.m_done)
            {
                if (m_time && force)
                    m_time->Enable(previous);
                return;
            }
            frame->m_pending = false;
        }
        if (frame->EndTimeSlice())
        {
            if (m_time && force)
                m_time->Enable(previous);
            return;
        }
    }
    frame->End();
    frame->m_pending = false;
    if (m_time && force)
        m_time->Enable(previous);
}

void ZPathfinder3::Setup()
{
    m_editorCalcTable = REH2_REGISTER_MESSAGE("MSG_EDITORCALCTABLE", 8784);
}

void ZPathfinder3::Load2()
{
    ZGEOM::Load2();
    Setup();
    ProcessAdditionalDoors();
}

void ZPathfinder3::ClassInit()
{
    ZSTDOBJ::ClassInit();
    EnableClassCall(EventType::FrameUpdate, 0);
    Setup();
}

int ZPathfinder3::SerializeData(char* buffer, int mode)
{
    char* data = buffer;
    enum { OriginalLinks = 0x1923482, ExtraLinkData = 0x1923483 };
    int version = ExtraLinkData;
    if (mode == 1)
        memcpy(&version, data, sizeof(version));
    if (mode == 2)
        memcpy(data, &version, sizeof(version));
    data += sizeof(version);
    if (mode == 1 && version != OriginalLinks && version != ExtraLinkData)
    {
        m_disabled = true;
        return 0;
    }
    m_hasExtra = version == ExtraLinkData;
    m_disabled = false;
    char ready;
    if (mode == 2)
        ready = m_ready;
    if (mode == 1)
        memcpy(&ready, data, 1);
    if (mode == 2)
        memcpy(data, &ready, 1);
    ++data;
    if (mode == 1)
        m_ready = ready != 0;
    if (!m_ready)
        ModuleDebugBreak();
    else
    {
        if (mode == 1)
        {
            m_packed = new ZPFOctree_packed;
            m_packed->Init0(m_hasExtra);
        }
        data += m_packed->SerializeData(data, mode);
    }
    return data - buffer;
}

// The earlier tool path also selected modes 0 and 2. Only LoadData
// survives in retail, whose packed octree reader requires an input buffer.
inline int ZPathfinder3::CalcDataLength()
{
    return SerializeData(0, 0);
}

int ZPathfinder3::LoadData(char* buffer)
{
    return SerializeData(buffer, 1);
}

inline int ZPathfinder3::SaveData(char* buffer)
{
    return SerializeData(buffer, 2);
}

bool ZPathfinder3::Save(ZSaveGame* save)
{
    if (!ZGEOM::Save(save))
        return false;
    *save << m_nextRequest;
    m_queue->Save(save);
    return true;
}

bool ZPathfinder3::Load(ZLoadGame* load)
{
    if (!ZGEOM::Load(load))
        return false;
    *load >> m_nextRequest;
    m_queue->Load(load);
    return true;
}

void ZPathfinder3::RespondToRequest(SPathRequest* request, CRespondToRequestContext* context)
{
    context->Begin();
    if (context->BeginTimeSlice())
    {
        if (m_disabled)
        {
            context->End();
            return;
        }
        float from[3];
        vcpy(from, request->m_from);
        if (request->m_user && request->m_user != -1)
        {
            vset(from, 0.0f, 0.0f, 0.0f);
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(request->m_user);
            geom->m_pExtraGeom->GetRootPoint(from);
        }
        CChkPntLst* path = FindPathInternal(from, request->m_to, &context->m_find, m_helpers);
        if (!context->m_find.m_done)
        {
            if (path)
                ModuleDebugBreak();
            return;
        }
        if (path)
            path = PostProcessPath(path);
        if (request->m_user && request->m_user != -1)
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(request->m_user);
            if (geom)
            {
                if (path && path->m_count > 0)
                {
                    float start[3];
                    vcpy(start, request->m_from);
                    float distance = vdist(start, path->m_vertices[0].pos);
                    if (distance > 10.0f && distance < 200.0f)
                    {
                        vcpy(path->m_vertices[0].pos, start);
                        for (int i = 1; i < path->m_count; ++i)
                            path->m_vertices[i].length = path->m_vertices[i - 1].length
                                + vdist(path->m_vertices[i - 1].pos, path->m_vertices[i].pos);
                        path->m_length = path->m_vertices[path->m_count - 1].length;
                    }
                }
                SPathResponse* response = new SPathResponse;
                vcpy(response->m_from, request->m_from);
                vcpy(response->m_to, request->m_to);
                response->m_path = path;
                response->m_requestId = request->m_requestId;
                geom->SendCommand(m_pathResponse, response, 0);
            }
        }
        m_queue->GetRequest(request);
        if (context->EndTimeSlice())
            return;
    }
    context->End();
}

// SLUS order and the adaptive flag's Windows offset suggest this byte.
bool g_bSpecial1;
bool g_bUseAdaptive;

CChkPntLst* ZPathfinder3::FindPathInternal(float* from, float* to, CFindPathContext* context, CHelpers* helpers)
{
    if (m_disabled)
        return 0;
    float ends[2][3];
    vcpy(ends[0], from);
    vcpy(ends[1], to);
    ends[0][1] += m_height;
    ends[1][1] += m_height;
    if (!g_bUseAdaptive)
    {
        context->Begin();
        CChkPntLst* path = 0;
        if (m_ready)
        {
            path = m_packed->FindPath3(ends[0], ends[1], &context->m_packed, helpers);
            if (!context->m_packed.m_done)
                return 0;
        }
        else
            ModuleDebugBreak();
        context->End();
        return path;
    }
    else
    {
        ModuleDebugBreak();
        return 0;
    }
}

CPathRequestQueue::CPathRequestQueue(int capacity)
{
    m_capacity = capacity;
    m_requests = new SPathRequest[capacity];
    m_head = 0;
    m_tail = 0;
}

inline int CPathRequestQueue::GetCurCount()
{
    return (m_tail - m_head + m_capacity) % m_capacity;
}

bool CPathRequestQueue::Save(ZSaveGame* save)
{
    *save << m_capacity;
    *save << m_head;
    *save << m_tail;
    save->Add(m_requests, sizeof(SPathRequest) * m_capacity);
    return true;
}

bool CPathRequestQueue::Load(ZLoadGame* load)
{
    *load >> m_capacity;
    *load >> m_head;
    *load >> m_tail;
    load->Get(m_requests, sizeof(SPathRequest) * m_capacity);
    SPathRequest* request = m_requests;
    for (int i = 0; i < m_capacity; ++request, ++i)
    {
        request->m_transientB = 0;
        request->m_transientC = 0;
        request->m_transientA = 0;
    }
    return true;
}

CPathRequestQueue::~CPathRequestQueue()
{
    if (m_requests)
        delete[] m_requests;
}

SPathRequest* CPathRequestQueue::IterReset()
{
    m_iterator = m_head;
    if (m_iterator == m_tail)
        return 0;
    m_iterator = (m_iterator + 1) % m_capacity;
    return IterNext();
}

SPathRequest* CPathRequestQueue::IterNext()
{
    if (m_iterator == m_tail)
        return 0;
    SPathRequest* request = &m_requests[m_iterator];
    m_iterator = (m_iterator + 1) % m_capacity;
    return request;
}

bool CPathRequestQueue::AddRequest(const SPathRequest* request)
{
    if ((m_tail + 1) % m_capacity == m_head)
        return false;
    m_requests[m_tail] = *request;
    m_tail = (m_tail + 1) % m_capacity;
    return true;
}

bool CPathRequestQueue::GetRequest(SPathRequest* request)
{
    if (m_head == m_tail)
        return false;
    *request = m_requests[m_head];
    m_head = (m_head + 1) % m_capacity;
    return true;
}

bool CPathRequestQueue::PeekRequest(SPathRequest* request)
{
    if (m_head == m_tail)
        return false;
    *request = m_requests[m_head];
    return true;
}

// Provisional record shared by additional doors and gates.
struct SPathQuad
{
    V3 point[4];
    int id;
};

static inline SPathQuad* CheckPathQuads(SPathQuad* quad, const int& count, float* from, float* to,
                                       float& t, float limit)
{
    if (!quad)
        return 0;
    float delta[3];
    vsub(delta, to, from);
    SPathQuad* result = 0;
    float nearest = limit;
    for (int i = 0; i < count; ++quad, ++i)
    {
        if (IntersectTriangleAndLine(from, delta, quad->point[0], quad->point[1], quad->point[2], t, true)
            && t >= 0.0f && t <= nearest)
        {
            nearest = t;
            result = quad;
        }
        if (IntersectTriangleAndLine(from, delta, quad->point[2], quad->point[3], quad->point[0], t, true)
            && t >= 0.0f && t <= nearest)
        {
            nearest = t;
            result = quad;
        }
    }
    t = nearest;
    return result;
}

SPathQuad* ZPathfinder3::CheckLineAgainstAdditionalDoors(float* from, float* to, float& t)
{
    return CheckPathQuads(m_doorQuads, m_doorCount, from, to, t, 10.0f);
}

SPathQuad* ZPathfinder3::CheckLineAgainstGates(float* from, float* to, float& t)
{
    return CheckPathQuads(m_gates, m_gateCount, from, to, t, 1.0f);
}

CDoorBlocker* ZPathfinder3::GetDoorBlockerPtr(int id)
{
    return id ? &m_doors[id - 1] : 0;
}

inline bool ZPathfinder3::IsPathGate(const ZGEOM* obj)
{
    if (!obj || obj->m_classInfo->Type() != ZGATE::TypeID)
        return false;
    return static_cast<const ZGATE*>(obj)->m_useCollisionQuad;
}

void ZPathfinder3::ProcessAdditionalDoors()
{
    const ZBaseGeom* geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
    while (geom)
    {
        ZGEOM* obj = geom->m_pExtraGeom;
        if (IsPathGate(obj))
            ++m_gateCount;
        g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom);
    }
    m_gates = new SPathQuad[m_gateCount];
    int n = 0;
    geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
    while (geom)
    {
        ZGEOM* obj = geom->m_pExtraGeom;
        if (IsPathGate(obj))
        {
            ZGATE* gate = static_cast<ZGATE*>(obj);
            m_gates[n].id = 0;
            const float* points = gate->GetVertices();
            REH2_COPY_ROOT_GATE_QUAD(gate, m_gates[n].point, points);
            ++n;
        }
        g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom);
    }

    m_doorCount = m_additionalDoors->Count();
    m_doorQuads = new SPathQuad[m_doorCount];
    m_doors = new CDoorBlocker[m_doorCount];
    for (int i = 0; i < m_doorCount; ++i)
        m_doorQuads[i].id = 0;

    if (m_additionalDoors)
    {
        RefRun it;
        int index = 0;
        REH2_FOR_EACH_REF(m_additionalDoors, it, ref)
        {
            ZGEOM* door = reinterpret_cast<ZGEOM*>(ref);
            float size[3], center[3];
            door->m_pBaseGeom->GetSize(size);
            int axis = 0;
            float least = 10000000.0f;
            for (int j = 0; j < 3; ++j)
            {
                if (size[j] < least)
                {
                    axis = j;
                    least = size[j];
                }
            }
            door->m_pBaseGeom->GetCen(center);
            SPathQuad* quad = &m_doorQuads[index];
            quad->id = index + 1;
            GetDoorBlockerPtr(index + 1)->m_door = door;
            if (!striwcmp(objectName(door), "*DDoorGarage_0*"))
            {
                vset(quad->point[0], center[0] + size[0], center[1] + size[1], center[2] - size[2]);
                vset(quad->point[1], center[0] - size[0], center[1] + size[1], center[2] - size[2]);
                vset(quad->point[2], center[0] - size[0], center[1] - size[1], center[2] - size[2]);
                vset(quad->point[3], center[0] + size[0], center[1] - size[1], center[2] - size[2]);
            }
            else
            {
                switch (axis)
                {
                case 0:
                    vset(quad->point[0], center[0], center[1] + size[1], center[2] + size[2]);
                    vset(quad->point[1], center[0], center[1] - size[1], center[2] + size[2]);
                    vset(quad->point[2], center[0], center[1] - size[1], center[2] - size[2]);
                    vset(quad->point[3], center[0], center[1] + size[1], center[2] - size[2]);
                    break;
                case 1:
                    vset(quad->point[0], center[0] + size[0], center[1], center[2] + size[2]);
                    vset(quad->point[1], center[0] - size[0], center[1], center[2] + size[2]);
                    vset(quad->point[2], center[0] - size[0], center[1], center[2] - size[2]);
                    vset(quad->point[3], center[0] + size[0], center[1], center[2] - size[2]);
                    break;
                case 2:
                    vset(quad->point[0], center[0] + size[0], center[1] + size[1], center[2]);
                    vset(quad->point[1], center[0] - size[0], center[1] + size[1], center[2]);
                    vset(quad->point[2], center[0] - size[0], center[1] - size[1], center[2]);
                    vset(quad->point[3], center[0] + size[0], center[1] - size[1], center[2]);
                    break;
                }
            }
            for (int k = 0; k < 4; ++k)
                door->GetRootPoint(quad->point[k]);
            // Both edge differences survive in Windows. Only SLUS tests their Y components.
            float a[3], b[3];
            vsub(a, quad->point[0], quad->point[1]);
            vsub(b, quad->point[1], quad->point[2]);
            ++index;
        }
    }
    delete m_additionalDoors;
    m_additionalDoors = 0;
}

static inline void AdvancePastDoor(float* from, const float* to, const float& t)
{
    float delta[3];
    vsub(delta, to, from);
    vaddscalar(from, delta, t + 0.0001f);
}

CChkPntLst* ZPathfinder3::PostProcessPath(CChkPntLst* path)
{
    if (m_additionalDoors)
        ProcessAdditionalDoors();

    float start[3], end[3];
    if (path)
    {
        float t;
        vcpy(start, path->m_vertices[path->m_count - 2].pos);
        vcpy(end, path->m_vertices[path->m_count - 1].pos);
        if (CheckLineAgainstGates(start, end, t))
        {
            delete path;
            return 0;
        }

        int extra = 0;
        for (int i = 0; i < path->m_count - 1; ++i)
        {
            float a[3], b[3];
            vcpy(a, path->m_vertices[i].pos);
            vcpy(b, path->m_vertices[i + 1].pos);
            a[1] += 50.0f;
            b[1] += 50.0f;
            for (int j = 0; j < 5; ++j)
            {
                SPathQuad* door = CheckLineAgainstAdditionalDoors(a, b, t);
                if (!(door && t >= 0.0f && t <= 1.0f))
                    break;
                AdvancePastDoor(a, b, t);
                ++extra;
            }
        }

        if (extra)
        {
            CChkPntLst* result = new CChkPntLst(path->m_count + extra);
            result->m_length = path->m_length;
            int n = 0;
            result->m_vertices[0].length = 0.0f;
            for (int k = 0; k < path->m_count; ++k)
            {
                float cur[3];
                vcpy(cur, path->m_vertices[k].pos);
                vcpy(result->m_vertices[n].pos, cur);
                if (n)
                    result->m_vertices[n].length = result->m_vertices[n - 1].length
                        + vdist(cur, result->m_vertices[n - 1].pos);
                result->m_flags[n] = 0;
                ++n;
                if (k < path->m_count - 1)
                {
                    float next[3];
                    vcpy(next, path->m_vertices[k + 1].pos);
                    cur[1] += 50.0f;
                    next[1] += 50.0f;
                    for (int l = 0; l < 5; ++l)
                    {
                        SPathQuad* door = CheckLineAgainstAdditionalDoors(cur, next, t);
                        if (!(door && t >= 0.0f && t <= 1.0f))
                            break;
                        AdvancePastDoor(cur, next, t);
                        vcpy(result->m_vertices[n].pos, cur);
                        result->m_vertices[n].pos[1] -= 50.0f;
                        result->m_vertices[n].length = result->m_vertices[n - 1].length
                            + vdist(result->m_vertices[n].pos, result->m_vertices[n - 1].pos);
                        result->m_flags[n] = door->id;
                        ++n;
                    }
                }
            }
            result->m_length = result->m_vertices[n - 1].length;
            CChkPntLst* old = path;
            path = result;
            delete old;
        }
    }
    return path;
}

__declspec(dllexport) ZGEOMCLASSINFO ZPathfinder3_ClassInfo("ZPathfinder3", sizeof(ZPathfinder3), "ZSTDOBJ", ZPathfinder3::TypeID, 0, 0,
                                     ZGEOMAllocator<ZPathfinder3>::AllocOne);

bool g_bUseLooseOctree = true;
// Inferred from the adjacent initialized globals on SLUS.
bool g_bEnableRealAStar = true;

ZPathfinder3::ZPathfinder3(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_gateCount = 0;
    m_gates = 0;
    m_hasExtra = false;
    m_packed = 0;
    m_time = new STimeSliceControl(3000000, 60);
    m_frame = new CClassFrameUpdateContext(m_time);
    m_height = 0.0f;
    m_unknown_0046 = false;
    g_bUseLooseOctree = true;
    m_unknown_0025 = 3;
    m_disabled = false;
    m_additionalDoors = 0;
    m_refs = 0;
    m_doors = 0;
    m_ready = true;
    m_capacity = 20000;
    m_unknown_0080 = 0;
    int* defaults = m_unknown_0058;
    defaults[0] = 8;
    defaults[1] = 8;
    defaults[2] = 8;
    m_values[0] = 0;
    m_values[1] = 0;
    m_values[2] = 0;
    m_findPath = REH2_REGISTER_MESSAGE("FindPath", 9449);
    m_pathResponse = REH2_REGISTER_MESSAGE("PathResponse", 9450);
    m_openBoxes = REH2_REGISTER_MESSAGE("msg_OpenBoxes", 9451);
    g_pSysInterface->m_engine->GetSceneCom()->SetVal("rEnemyPathFinder3",
        (int)g_pSysInterface->m_engine->GeomPtrToRef(this));
    m_helpers = 0;
    m_queue = new CPathRequestQueue(50);
    m_nextRequest = 1;
}

ZPathfinder3::~ZPathfinder3()
{
    if (m_gates)
        delete[] m_gates;
    delete m_packed;
    if (m_frame)
        delete m_frame;
    if (m_time)
        delete m_time;
    delete m_queue;
    delete m_additionalDoors;
    delete m_refs;
    if (m_doorQuads)
        delete[] m_doorQuads;
    if (m_doors)
        delete[] m_doors;
}

void ZPathfinder3::CopyDataBlock(DBLK* block)
{
    unsigned int color = g_pSysMem->SetMemColor(0xff00);
    ZGEOM::CopyDataBlock(block);
    {
        void* buffer;
        int length = block->Get(&buffer);
        if (length > 0)
            LoadData(static_cast<char*>(buffer));
        else
            ModuleDebugBreak();
    }

    m_additionalDoors = new REFTAB32;
    const ZBaseGeom* geom = 0;
    geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
    while (geom)
    {
        if (!striwcmp(geom->Name(), "*door*"))
        {
            ZGEOM* obj = geom->m_pExtraGeom;
            if (obj && (obj->m_classInfo->Type() == ZSTDOBJ::TypeID || obj->m_classInfo->Type() == ZGROUP::TypeID))
                m_additionalDoors->Add(reinterpret_cast<unsigned int>(obj));
        }
        g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom);
    }
    if (block->GetType() == DataTag::GeomRefTab)
    {
        REFTAB32 refs;
        block->Get(&refs);
        RefRun it;
        REH2_FOR_EACH_REF(&refs, it, ref)
        {
            ZGEOM* obj = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (obj)
                m_additionalDoors->Add(reinterpret_cast<unsigned int>(obj));
        }
    }
    m_unknown_0046 = false;
    if (block->GetType() == DataTag::Long)
    {
        int flag;
        block->Get(&flag, 1);
        m_unknown_0046 = flag != 0;
    }
    m_unknown_0025 = 3;
    if (block->GetType() == DataTag::Long)
    {
        block->Get(&m_unknown_0025, 1);
        if (m_unknown_0025 < 2)
            m_unknown_0025 = 2;
        if (m_unknown_0025 > 10)
            m_unknown_0025 = 10;
    }
    if (!m_ready)
    {
        int value = m_unknown_0025;
        int* data = m_values[1];
        *data = value;
    }
    m_height = 0.0f;
    if (block->GetType() == DataTag::Float)
        block->Get(&m_height, 1);
    g_bUseLooseOctree = true;
    if (block->GetType() == DataTag::Long)
    {
        int flag;
        block->Get(&flag, 1);
        g_bUseLooseOctree = flag != 0;
    }
    if (block->GetType() == DataTag::GeomRefTab)
    {
        delete m_refs;
        m_refs = new REFTAB32;
        // The second list is consumed into a temporary on both platforms.
        REFTAB32 refs;
        block->Get(&refs);
    }
    m_ready = true;
    if (block->GetType() == DataTag::Long)
    {
        int flag;
        block->Get(&flag, 1);
        m_ready = flag != 0;
    }
    if (block->GetType() == DataTag::Long)
        block->Get(&m_capacity, 1);
    m_packed->Init(m_capacity);
    block->NextBlock();
    g_pSysMem->SetMemColor(color);
}

unsigned int ZPathfinder3::RequestPath(unsigned int user, const float* from, const float* to, bool)
{
    if (!m_queue)
        return 0;
    float ends[2][3];
    vcpy(ends[0], from);
    vcpy(ends[1], to);
    ends[0][1] = ends[0][1] + m_height + 30.0f;
    ends[1][1] = ends[1][1] + m_height + 30.0f;
    CChkPntLst* path = 0;
    if (m_ready)
        path = m_packed->TryLine(ends[0], ends[1], m_helpers);
    else
        ModuleDebugBreak();

    if (path)
    {
        path = PostProcessPath(path);
        SPathResponse* response = new SPathResponse;
        vcpy(response->m_from, ends[0]);
        vcpy(response->m_to, ends[1]);
        response->m_path = path;
        response->m_requestId = -1;
        if (user != -1)
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(user);
            if (geom)
                geom->SendCommand(m_pathResponse, response, 0);
        }
        for (SPathRequest* old = m_queue->IterReset(); old; old = m_queue->IterNext())
            if (old->m_user == user)
                old->m_user = 0;
        return -1;
    }

    for (SPathRequest* existing = m_queue->IterReset(); existing; existing = m_queue->IterNext())
    {
        if (existing->m_user == user)
        {
            existing->m_requestId = m_nextRequest++;
            vcpy(existing->m_from, from);
            vcpy(existing->m_to, to);
            existing->m_transientA = 0;
            existing->m_transientB = 0;
            existing->m_transientC = 0;
            // Both platforms return the user reference for a replacement.
            return existing->m_user;
        }
    }

    SPathRequest request;
    request.m_requestId = m_nextRequest++;
    request.m_user = user;
    vcpy(request.m_from, from);
    vcpy(request.m_to, to);
    request.m_transientA = 0;
    request.m_transientB = 0;
    request.m_transientC = 0;
    if (!m_queue->AddRequest(&request))
    {
        ProcessQueue(true);
        if (!m_queue->AddRequest(&request))
        {
            ModuleDebugBreak();
            return 0;
        }
    }
    return request.m_requestId;
}

bool ZPathfinder3::CheckPosition(float* point)
{
    if (m_ready)
        return m_packed->CheckPosition(point);
    ModuleDebugBreak();
    return false;
}

bool ZPathfinder3::CheckLine(float* start, float* end, bool adjustHeight)
{
    if (m_ready)
        return m_packed->CheckLine(start, end, adjustHeight);
    ModuleDebugBreak();
    return false;
}

inline float ZPathfinder3::FindPathLength(const float*, const float*)
{
    ModuleDebugBreak();
    return 0.0f;
}
