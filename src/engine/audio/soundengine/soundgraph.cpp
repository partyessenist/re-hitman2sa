#define REH2_GAME_IMPORT_VIEW
#include "engine/system/module_operators.h"
#include "engine/audio/soundengine/soundgraph.h"
#include "engine/audio/soundengine/sound.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/geomsbase/zgate_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/zstring.h"
#include "engine/system/debugbreak.h"
#include "engine/classinfo.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include <string.h>

extern REH2_GAME_IMPORT void (__fastcall* g_pInt3Handler)();

ZSoundGraph::ZSoundGraph()
{
    m_exits = 0;
    m_pairs = 0;
    m_rooms = 0;
    m_connections = 0;
    m_exitCount = 0;
    m_roomCount = 0;
    m_pairCount = 0;
    m_connectionCount = 0;
    m_pathCount = 0;
    m_data = 0;
    m_size = 0;
    m_soundInRoot = false;
}

ZSoundGraph::~ZSoundGraph()
{
    CleanUp();
}

void ZSoundGraph::CleanUp()
{
    if (m_exits)
        delete[] m_exits;
    if (m_pairs)
        delete[] m_pairs;
    if (m_rooms)
        delete[] m_rooms;
    if (m_connections)
        delete[] m_connections;
    if (m_data)
        delete[] m_data;
    m_exits = 0;
    m_pairs = 0;
    m_rooms = 0;
    m_connections = 0;
    m_exitCount = 0;
    m_roomCount = 0;
    m_pairCount = 0;
    m_connectionCount = 0;
    m_data = 0;
    m_size = 0;
    m_soundInRoot = false;
}

void ZSoundGraph::InstallLoadedGraph(char* data, int size)
{
    m_data = data;
    m_size = size;
}

int __fastcall GetSoundGraphIndex(char* name, char* data, int size)
{
    int offset = 0;
    while (offset < size)
    {
        char* key = data + offset;
        int length = strlen(key) + 1;
        if (!stricmp(name, key))
            return *reinterpret_cast<int*>(data + offset + length);
        offset += length + sizeof(int);
    }
    return -1;
}

void ZSoundGraph::Initialize()
{
    char* data = m_data;
    if (!data)
        return;
    // The SGP header orders pairs before rooms.
    unsigned int* counts = reinterpret_cast<unsigned int*>(data);
    m_exitCount = *counts++;
    m_pairCount = *counts++;
    m_roomCount = *counts++;
    m_connectionCount = *counts++;
    data = reinterpret_cast<char*>(counts);

    m_exits = new SExit[m_exitCount];
    memcpy(m_exits, data, m_exitCount * sizeof(SExit));
    char* pairs = data + m_exitCount * sizeof(SExit);

    m_pairs = new SExitPair[m_pairCount];
    memcpy(m_pairs, pairs, m_pairCount * sizeof(SExitPair));
    data = pairs + m_pairCount * sizeof(SExitPair);

    m_rooms = new Room[m_roomCount];
    memcpy(m_rooms, data, m_roomCount * sizeof(Room));
    data += m_roomCount * sizeof(Room);

    m_connections = new unsigned int[m_connectionCount];
    memcpy(m_connections, data, m_connectionCount * sizeof(unsigned int));
    data += m_connectionCount * sizeof(unsigned int);

    int remaining = m_size - (data - m_data);
    if (!g_pSysInterface->m_engine->IsLoading())
    {
        const ZBaseGeom* geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
        for (; geom; g_pSysInterface->m_engine->m_pRoot->RecurGetNext(&geom))
        {
            ZGEOM* obj = geom->m_pExtraGeom;
            if (obj == g_pSysInterface->m_engine->m_pRoot)
                continue;
            if (geom->IsDerivedFrom(ZGATE::TypeID))
            {
                MYSTR name = obj->CalcTotalName(false);
                static_cast<ZGATE*>(obj)->SetSoundGraphId(GetSoundGraphIndex(name, data, remaining));
            }
            if (geom->IsDerivedFrom(ZROOM::TypeID))
            {
                MYSTR name = obj->CalcTotalName(false);
                static_cast<ZROOM*>(obj)->m_soundGraphId = GetSoundGraphIndex(name, data, remaining);
            }
        }
    }
    delete[] m_data;
    m_data = 0;
}

static inline ZGATE* SoundGate(REF ref)
{
    return static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

static inline unsigned int SoundRoomId(ZGATE* gate)
{
    return static_cast<ZROOM*>(gate->Parent())->m_soundGraphId;
}

inline void ZSoundGraph::GetGateVertices(SExit* exit, unsigned int room, float* a, float* b, float* c, float* d,
                                  float* center, float* normal, bool opposite)
{
    vcpy(center, exit->center[0]);
    vcpy(normal, exit->normal[0]);

    // SLUS resolves the local gate even though the geometry is already cached.
    bool other = SoundRoomId(SoundGate(exit->gate)) != room;
    SoundGate(other ? exit->other : exit->gate);
    int side = other != opposite;
    if (other || opposite)
    {
        vcpy(center, exit->center[side]);
        vcpy(normal, exit->normal[side]);
    }
    float (*vertices)[3] = exit->vertices[side];
    vcpy(a, vertices[0]);
    vcpy(b, vertices[1]);
    vcpy(c, vertices[2]);
    vcpy(d, vertices[3]);
}

// Provisional names for the repeated Windows path and list updates.
static inline void AppendSoundPath(ZSoundObject* obj, unsigned int index)
{
    obj->m_paths[obj->m_pathCount] = index;
    ++obj->m_pathCount;
}

static inline void ActivateSound(REFTAB32& pending, REFTAB32& active, RefRun& it, unsigned int ref)
{
    active.Add(ref);
    pending.RunDelRef(&it);
}

void ZSoundGraph::GetAudiable(ZROOM* room, REFTAB32& pending, REFTAB32& active)
{
    ZDllSound* sound = static_cast<ZDllSound*>(g_pSysInterface->m_sound);
    ZGEOM* listener = sound->GetListener();
    float pos[3];
    pos[0] = pos[1] = pos[2] = 0.f;
    listener->GetRootPoint(pos);
    m_room = room->m_soundGraphId;
    if (static_cast<ZDllSound*>(g_pSysInterface->m_sound)->m_envMorphEnabled)
        m_morphEnvironment = GetGateEnvironment(room, pos, m_environment, m_blend);
    else
        m_morphEnvironment = false;

    SPath paths[32];
    if (room->GetEnv())
    {
        paths[0].count = 1;
        paths[0].nodes[0].index = room->GetEnv();
        paths[0].chainKeys[0] = paths[0].nodes[0].index;
        paths[0].nodes[0].type = m_morphEnvironment ? SoundFilter::MorphReverb : SoundFilter::Reverb;
    }
    else
    {
        paths[0].count = 1;
        paths[0].nodes[0].index = 0x12345678;
        paths[0].nodes[0].type = SoundFilter::DefaultReverb;
        paths[0].chainKeys[0] = 0x12345678;
    }

    int count = 1;
    if (&pending)
    {
        RefRun it;
        REH2_FOR_EACH_REF(&pending, it, ref)
        {
            ZSoundObject* obj = REH2_RESOLVE_SOUND(ref);
            obj->m_pathCount = 0;
            if (!obj->m_parent)
            {
                ActivateSound(pending, active, it, ref);
                continue;
            }
            ZGEOM* parent = g_pSysInterface->m_engine->GeomRefToPtr(obj->m_parent);
            ZROOM* owner = parent->m_pBaseGeom->GetOwnerRoom();
            if (!m_connectionCount)
            {
                ActivateSound(pending, active, it, ref);
                continue;
            }
            if ((obj->m_flags & ZSoundObject::ActiveInRoot) && room == g_pSysInterface->m_engine->m_pRoot)
            {
                ActivateSound(pending, active, it, ref);
                continue;
            }
            if (m_soundInRoot || (!(obj->m_flags & ZSoundObject::AutoCull) &&
                room != g_pSysInterface->m_engine->m_pRoot))
            {
                ActivateSound(pending, active, it, ref);
                continue;
            }
            if (owner == room)
            {
                AppendSoundPath(obj, 0);
                ActivateSound(pending, active, it, ref);
                continue;
            }
            if (obj->m_flags & ZSoundObject::RoomFilter)
            {
                bool permitted = false;
                ZRefAlloc::Entry* entry = sound->m_chains.GetEntry(obj->m_canPlayIn);
                while (entry)
                {
                    ZGEOM* objRoom = g_pSysInterface->m_engine->GeomRefToPtr(entry->value);
                    if (objRoom && objRoom == room)
                    {
                        permitted = true;
                        AppendSoundPath(obj, 0);
                        active.Add(ref);
                        break;
                    }
                    entry = sound->m_chains.GetEntry(entry->next);
                }
                if (permitted)
                {
                    pending.RunDelRef(&it);
                    continue;
                }
            }

            // The path search has its own scope. VC6 delays both initial stores
            // until the room IDs have been pushed for TestGraph.
            {
                unsigned int length = 0;
                SPath path;
                float volume = 0.f;
                if (!TestGraph(owner->m_soundGraphId, room->m_soundGraphId, length, &path, volume, pos))
                    continue;

                if (owner->GetEnv())
                {
                    path.nodes[length].index = owner->GetEnv();
                    path.nodes[length].type = SoundFilter::Reverb;
                    path.chainKeys[length] = 0;
                    ++length;
                }
                path.count = length;
                int index = count;
                int found = FindChain(paths, count, &path);
                if (found == -1)
                {
                    int old = FindChain(m_paths, m_pathCount, &path);
                    if (old == -1)
                        path.newChain = 1;
                    else
                    {
                        path.previousChain = old;
                        path.newChain = 0;
                    }
                    CopyChain(&paths[count], &path);
                    ++count;
                }
                else
                    index = found;
                AppendSoundPath(obj, index);
                ActivateSound(pending, active, it, ref);
            }
        }
    }

    m_removedChains.Clear();
    int i;
    for (i = 0; i < m_pathCount; ++i)
        if (FindChain(paths, count, &m_paths[i]) == -1)
            m_removedChains.Add(i);
    for (i = 0; i < count; ++i)
        CopyChain(&m_paths[i], &paths[i]);
    m_pathCount = count;
}

float __fastcall GetCosAngle(float* pos, unsigned int ref)
{
    ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    float center[3];
    center[0] = center[1] = center[2] = 0.f;
    gate->GetRootPoint(center);
    float dir[3];
    vsub(dir, center, pos);
    vnorm(dir);
    float normal[3];
    gate->GetRootNormal(normal);
    return vdot(dir, normal);
}

float __fastcall GetSquaredDist(float* pos, unsigned int ref)
{
    ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    float center[3];
    center[0] = center[1] = center[2] = 0.f;
    gate->GetRootPoint(center);
    return vdist2(center, pos);
}

// Provisional names for the connection words written by the editor and
// read by both room queries. The editor trusts the supplied field widths.
struct SoundConnection
{
    enum { Exit = 0, ExitPair = 1, ViaRoom = 2 };

    static unsigned int Type(unsigned int word) { return word >> 30; }
    static unsigned int Room(unsigned int word) { return (word >> 16) & 0x3fff; }
    static unsigned int Index(unsigned int word) { return word & 0xffff; }
    static unsigned int Header(unsigned int type, unsigned int room)
    {
        return ((type << 14) | room) << 16;
    }
};

unsigned int* ZSoundGraph::GetConnection(unsigned int index)
{
    return &m_connections[index];
}

bool ZSoundGraph::GetGateEnvironment(ZROOM* room, float* pos, unsigned int& env, float& blend)
{
    if (!m_connectionCount)
        return false;
    float best = 1.0e38f;
    ZGATE* gate = 0;
    REFTAB* gates = room->m_gates;
    if (gates)
    {
        RefRun it;
        REH2_FOR_EACH_REF(gates, it, ref)
        {
            ZGATE* candidate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (candidate)
            {
                float distance = GetSquaredDist(pos, g_pSysInterface->m_engine->GeomPtrToRef(candidate));
                if (distance < best)
                {
                    best = distance;
                    gate = candidate;
                }
            }
        }
    }

    if (!gate)
        return false;
    REFTAB* others = gate->GetGates();
    if (!others)
        return false;
    ZGEOM* other = g_pSysInterface->m_engine->GeomRefToPtr(others->GetRefNr(0));
    ZROOM* adjacent = static_cast<ZROOM*>(other->Parent());
    float distance = fast_sqr(best) * 0.01f;
    float factor = distance * 0.5f;
    if (factor > 1.0f)
        return false;
    double adjustment = m_exits[gate->m_soundGraphId].adjustment;
    float value = static_cast<float>((1.0f - factor * factor) * 0.5f * adjustment);
    env = adjacent->m_roomRef;
    blend = value;
    return true;
}

bool ZSoundGraph::TestGraph(unsigned int from, unsigned int to, unsigned int& length,
                            SPath* path, float&, float* pos)
{
    bool result = false;
    unsigned int rooms[4];
    int count = 1;
    int next = 0;
    rooms[0] = from;
    rooms[1] = to;
    length = 0;
    int closest = -1;
    int strongest = -1;
    float best = 0.f;
    float nearest = 1.e38f;
    unsigned int* connections = 0;
    while (count)
    {
        from = rooms[next];
        to = rooms[next + 1];
        if (from == -1U || to == -1U)
        {
            --count;
            continue;
        }
        if (to < from)
        {
            unsigned int temp = from;
            from = to;
            to = temp;
        }
        Room* room = m_rooms + from;
        unsigned int n = room->count;
        connections = GetConnection(room->offset);
        if (!n || to > SoundConnection::Room(connections[n - 1]) ||
            to < SoundConnection::Room(connections[0]))
            return false;
        unsigned int remaining = 0;
        unsigned int i;
        for (i = 0; i < n; ++i)
        {
            unsigned int entry = connections[i];
            if (to == SoundConnection::Room(entry))
            {
                connections += i;
                remaining = n - i;
                break;
            }
        }
        if (!remaining)
            return false;

        path->count = 0;
        best = 0.f;
        strongest = -1;
        for (i = 0; i < remaining; ++i)
        {
            unsigned int connection = connections[i];
            unsigned int index = SoundConnection::Index(connection);
            if (to != SoundConnection::Room(connection))
                break;
            switch (SoundConnection::Type(connection))
            {
            case SoundConnection::Exit:
            {
                SExit* exit = m_exits + index;
                float distance = GetSquaredDist(pos, exit->gate);
                if (distance < nearest)
                {
                    nearest = distance;
                    closest = i;
                }
                next += 2;
                if (best <= exit->adjustment)
                {
                    best = exit->adjustment;
                    strongest = i;
                }
                result = true;
                break;
            }
            case SoundConnection::ExitPair:
            {
                SExitPair* pair = m_pairs + index;
                SExit* first = m_exits + pair->first;
                SExit* second = m_exits + pair->second;
                result = true;
                float distance = GetSquaredDist(pos, first->gate);
                float other = GetSquaredDist(pos, second->gate);
                if (other < distance)
                    distance = other;
                if (distance < nearest)
                {
                    nearest = distance;
                    closest = i;
                }
                next += 2;
                float adjusted = first->adjustment * second->adjustment;
                if (best <= adjusted)
                {
                    best = adjusted;
                    strongest = i;
                }
                break;
            }
            case SoundConnection::ViaRoom:
                break;
            default:
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
        }
        --count;
    }

    if (strongest != -1)
    {
        unsigned int connection = connections[strongest];
        unsigned int index = SoundConnection::Index(connection);
        bool angle = true;
        if (best == 0.f)
        {
            angle = false;
            connection = connections[closest];
            index = SoundConnection::Index(connection);
        }
        switch (SoundConnection::Type(connection))
        {
        case SoundConnection::Exit:
            path->nodes[length].type = SoundFilter::Exit;
            path->nodes[length].index = index;
            path->chainKeys[length] = index;
            ++length;
            if (angle)
            {
                SExit* exit = m_exits + index;
                float cosine = fast_fabs(GetCosAngle(pos, exit->gate));
                path->nodes[length].type = SoundFilter::GateAngle;
                path->nodes[length].index = index;
                path->chainKeys[length] = index;
                path->nodes[length].cosine = cosine;
                ++length;
            }
            break;
        case SoundConnection::ExitPair:
        {
            SExitPair* pair = m_pairs + index;
            path->nodes[length].type = SoundFilter::Exit;
            path->nodes[length].index = pair->first;
            path->chainKeys[length] = index;
            ++length;
            path->nodes[length].type = SoundFilter::Exit;
            path->nodes[length].index = pair->second;
            path->chainKeys[length] = index;
            ++length;
            break;
        }
        }
    }
    return result;
}

inline void ZSoundGraph::CopyChain(SPath* dst, SPath* src)
{
    dst->count = src->count;
    dst->newChain = src->newChain;
    dst->previousChain = src->previousChain;
    for (int i = 0; i < src->count; ++i)
    {
        dst->nodes[i].index = src->nodes[i].index;
        dst->nodes[i].type = src->nodes[i].type;
        dst->nodes[i].cosine = src->nodes[i].cosine;
        dst->chainKeys[i] = src->chainKeys[i];
    }
}

inline int ZSoundGraph::FindChain(SPath* paths, int count, SPath* path)
{
    for (int i = 0; i < count; ++i, ++paths)
    {
        if (path->count == paths->count)
        {
            bool equal = true;
            for (int j = 0; j < path->count; ++j)
            {
                if (path->chainKeys[j] != paths->chainKeys[j])
                {
                    equal = false;
                    break;
                }
            }
            if (equal)
                return i;
        }
    }
    return -1;
}

ZSoundGraphEdit::ZSoundGraphEdit()
{
    m_remapSize = 0;
    m_remap = 0;
}

ZSoundGraphEdit::~ZSoundGraphEdit()
{
    CleanUp();
}

void ZSoundGraphEdit::CleanUp()
{
    ZSoundGraph::CleanUp();
    RefRun it;
    REFTAB* rooms = &m_editRooms;
    if (rooms)
    {
        REH2_FOR_EACH_REF(rooms, it, ref)
        {
            SGRoomEdit* room = reinterpret_cast<SGRoomEdit*>(ref);
            if (room->connections)
            {
                RefRun connection;
                REH2_FOR_EACH_REF(room->connections, connection, item)
                    delete reinterpret_cast<unsigned int*>(item);
            }
            delete room->connections;
            REFTAB* pairs = &room->pairs;
            if (pairs)
            {
                RefRun pair;
                REH2_FOR_EACH_REF(pairs, pair, entry)
                    delete reinterpret_cast<SExitPairEdit*>(entry);
            }
            rooms->RunDelRef(&it);
            delete room;
        }
    }
    REFTAB* exits = &m_editExits;
    if (exits)
    {
        RefRun it;
        REH2_FOR_EACH_REF(exits, it, ref)
        {
            delete reinterpret_cast<SExitEdit*>(ref);
            exits->RunDelRef(&it);
        }
    }
    m_remapSize = 0;
    if (m_remap)
        delete[] m_remap;
    m_remap = 0;
    m_startRoom = 0;
    m_exitCount = 0;
    m_roomCount = 0;
}

bool ZSoundGraphEdit::CalculateGraph()
{
    CleanUp();
    GetRooms();
    GetConnections();
    REFTAB* rooms = &m_editRooms;
    if (rooms)
    {
        RefRun it;
        REH2_FOR_EACH_REF(rooms, it, ref)
        {
            SGRoomEdit* room = reinterpret_cast<SGRoomEdit*>(ref);
            MYSTR name;
            name = room->room->CalcTotalName(true);
            // These calls also survive in the PS2 build, with no consumer.
            static_cast<char*>(name);
            room->pairs.Count();
        }
    }
    BuildGraphTables();
    BuildRemapTable();
    return true;
}

static inline void WriteGraphName(char*& out, MYSTR& name)
{
    strcpy(out, name);
    out += name.Length() + 1;
}

void ZSoundGraphEdit::BuildRemapTable()
{
    m_remapSize = 0;
    REFTAB* rooms = &m_editRooms;
    RefRun roomSizeIt;
    if (rooms)
    {
        REH2_FOR_EACH_REF(rooms, roomSizeIt, ref)
        {
            SGRoomEdit* room = reinterpret_cast<SGRoomEdit*>(ref);
            MYSTR name = room->room->CalcTotalName(false);
            m_remapSize += name.Length() + 1;
        }
    }
    m_remapSize += m_roomCount * sizeof(unsigned int);
    REFTAB* exits = &m_editExits;
    if (exits)
    {
        RefRun it;
        REH2_FOR_EACH_REF(exits, it, ref)
        {
            SExitEdit* exit = reinterpret_cast<SExitEdit*>(ref);
            MYSTR name = g_pSysInterface->m_engine->GeomRefToPtr(exit->exit.gate)->CalcTotalName(false);
            m_remapSize += name.Length() + 1;
            name = g_pSysInterface->m_engine->GeomRefToPtr(exit->exit.other)->CalcTotalName(false);
            m_remapSize += name.Length() + 1 + 2 * sizeof(unsigned int);
        }
    }

    m_remap = new char[m_remapSize];
    char* out = m_remap;
    if (rooms)
    {
        RefRun it;
        REH2_FOR_EACH_REF(rooms, it, ref)
        {
            SGRoomEdit* room = reinterpret_cast<SGRoomEdit*>(ref);
            MYSTR name = room->room->CalcTotalName(false);
            WriteGraphName(out, name);
            *reinterpret_cast<unsigned int*>(out) = room->room->m_soundGraphId;
            out += sizeof(unsigned int);
        }
    }
    if (exits)
    {
        RefRun it;
        REH2_FOR_EACH_REF(exits, it, ref)
        {
            SExitEdit* exit = reinterpret_cast<SExitEdit*>(ref);
            MYSTR name = g_pSysInterface->m_engine->GeomRefToPtr(exit->exit.gate)->CalcTotalName(false);
            WriteGraphName(out, name);
            *reinterpret_cast<unsigned int*>(out) = exit->index;
            out += sizeof(unsigned int);
            name = g_pSysInterface->m_engine->GeomRefToPtr(exit->exit.other)->CalcTotalName(false);
            WriteGraphName(out, name);
            *reinterpret_cast<unsigned int*>(out) = exit->index;
            out += sizeof(unsigned int);
        }
    }
}

void ZSoundGraphEdit::GetRooms()
{
    const ZBaseGeom* geom = g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom;
    unsigned int id = 0;
    for (; geom; g_pSysInterface->m_engine->m_pRoot->RecurGetNextGroup(&geom))
    {
        ZGEOM* obj = geom->m_pExtraGeom;
        if (obj && obj->m_classInfo->Type() == ZROOM::TypeID && obj != g_pSysInterface->m_engine->m_pRoot)
        {
            SGRoomEdit* room = new SGRoomEdit;
            room->connections = new LINKSORTREFTAB(32, 0);
            room->room = static_cast<ZROOM*>(geom->m_pExtraGeom);
            m_editRooms.Add(reinterpret_cast<unsigned int>(room));
            room->room->m_soundGraphId = id;
            GetExits(room);
            ++id;
        }
    }
}

void ZSoundGraphEdit::GetExits(SGRoomEdit* room)
{
    REFTAB* gates = room->room->m_gates;
    if (gates && gates->Count())
    {
        RefRun it;
        REH2_FOR_EACH_REF(gates, it, ref)
        {
            SExitEdit* exit = AddExit(ref);
            if (exit && exit->exit.gate && exit->exit.other)
                room->exits.Add(reinterpret_cast<unsigned int>(exit));
        }
    }
    GetExitPairs(room);
}

static __forceinline void SetExitSide(SExit& exit, int side, unsigned int ref,
                                      float* matrix, float* pos)
{
    ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    gate->GetRootTM(matrix, pos);
    REH2_COPY_ROOT_GATE_QUAD(gate, exit.vertices[side], gate->GetVertices());
    {
        float a[3];
        vsub(a, exit.vertices[side][1], exit.vertices[side][0]);
        {
            float b[3];
            vsub(b, exit.vertices[side][2], exit.vertices[side][0]);
            vcross(exit.normal[side], a, b);
            vnorm(exit.normal[side]);
        }
    }
    vcpy(exit.center[side], pos);
}

SExitEdit* ZSoundGraphEdit::AddExit(unsigned int ref)
{
    SExitEdit* result = 0;
    ZGATE* gate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (!gate->GetGates() || !gate->GetGates()->Count())
        return 0;
    unsigned int other = gate->GetGates()->GetRefNr(0);
    unsigned int count = gate->GetGates()->Count();
    if (count != 1)
    {
        if (!count)
            return 0;
        float size = gate->CalcGateSize();
        float best = 1.e38f;
        unsigned int closest = gate->GetGates()->GetRefNr(0);
        if (gate->GetGates())
        {
            RefRun it;
            REH2_FOR_EACH_REF(gate->GetGates(), it, val)
            {
                ZGATE* candidate = static_cast<ZGATE*>(g_pSysInterface->m_engine->GeomRefToPtr(val));
                if (candidate)
                {
                    float d = fast_fabs(size - candidate->CalcGateSize());
                    if (d < best)
                    {
                        closest = val;
                        best = d;
                    }
                }
            }
        }
        other = closest;
    }

    REFTAB* exits = &m_editExits;
    RefRun it;
    if (exits)
    {
        REH2_FOR_EACH_REF(exits, it, val)
        {
            SExitEdit* src = reinterpret_cast<SExitEdit*>(val);
            if ((src->exit.gate == ref && src->exit.other == other) ||
                (src->exit.gate == other && src->exit.other == ref))
                return src;
        }
    }

    if (other)
    {
        result = new SExitEdit;
        result->exit.gate = ref;
        result->exit.other = other;
        result->exit.adjustment = 1.f;
        m_editExits.Add(reinterpret_cast<unsigned int>(result));
        // Both sides use the same transform workspace.
        float matrix[9], pos[3];
        SetExitSide(result->exit, 0, ref, matrix, pos);
        SetExitSide(result->exit, 1, other, matrix, pos);
        ++m_exitCount;
    }
    return result;
}

void ZSoundGraphEdit::GetExitPairs(SGRoomEdit* room)
{
    REFTAB* exits = &room->exits;
    if (exits)
    {
        RefRun it;
        REH2_FOR_EACH_REF(exits, it, ref)
            AddExitPairs(room, reinterpret_cast<SExitEdit*>(ref));
    }
}

void ZSoundGraphEdit::AddExitPairs(SGRoomEdit* room, SExitEdit* first)
{
    REFTAB* exits = &room->exits;
    if (exits)
    {
        RefRun it;
        REH2_FOR_EACH_REF(exits, it, ref)
        {
            SExitEdit* second = reinterpret_cast<SExitEdit*>(ref);
            if (second != first && !ExitPairExists(room, first, second) && first && second)
            {
                SExitPairEdit* pair = new SExitPairEdit;
                pair->distance = 0;
                pair->first = first;
                pair->second = second;
                room->pairs.Add(reinterpret_cast<unsigned int>(pair));
                float a[3], b[3];
                a[0] = a[1] = a[2] = 0.0f;
                b[0] = b[1] = b[2] = 0.0f;
                float matrix[9];
                mreset(matrix);
                g_pSysInterface->m_engine->GeomRefToPtr(first->exit.gate)->GetRootTM(matrix, a);
                g_pSysInterface->m_engine->GeomRefToPtr(second->exit.gate)->GetRootTM(matrix, b);
                pair->distance = vdist(a, b);
            }
        }
    }
}

bool ZSoundGraphEdit::ExitPairExists(SGRoomEdit* room, SExitEdit* first, SExitEdit* second)
{
    REFTAB* pairs = &room->pairs;
    if (pairs)
    {
        RefRun it;
        REH2_FOR_EACH_REF(pairs, it, ref)
        {
            SExitPairEdit* pair = reinterpret_cast<SExitPairEdit*>(ref);
            if (pair->Matches(first, second))
                return true;
        }
    }
    return false;
}

void ZSoundGraphEdit::GetConnections()
{
    REFTAB* rooms = &m_editRooms;
    if (rooms)
    {
        RefRun it;
        REH2_FOR_EACH_REF(rooms, it, ref)
            GetConnectingRooms(reinterpret_cast<SGRoomEdit*>(ref), 0, 0, 0);
    }
    SortConnections();
}

struct SConnectionEdit
{
    unsigned int type;
    unsigned int room;
    SExitEdit* exit;
    SExitPairEdit* pair;
    SGRoomEdit* via;

    unsigned int Pack() const
    {
        unsigned int packed = SoundConnection::Header(type, room);
        unsigned int value = 0;
        switch (type)
        {
        case SoundConnection::Exit:
            value = exit->index;
            break;
        case SoundConnection::ExitPair:
            value = pair->index;
            break;
        case SoundConnection::ViaRoom:
            value = via->room->m_soundGraphId;
            break;
        }
        packed |= value;
        return packed;
    }

    void AddTo(LINKSORTREFTAB* target, SGRoomEdit* next)
    {
        target->AddSort(reinterpret_cast<unsigned int>(this),
            static_cast<float>(static_cast<int>(next->room->m_soundGraphId)), 0);
    }
};

void ZSoundGraphEdit::SortConnections()
{
    REFTAB* rooms = &m_editRooms;
    if (rooms)
    {
        RefRun it;
        REH2_FOR_EACH_REF(rooms, it, ref)
        {
            SGRoomEdit* room = reinterpret_cast<SGRoomEdit*>(ref);
            unsigned int id = -1;
            LINKREFTAB groups(32, 0);
            LINKSORTREFTAB* group = 0;
            if (room->connections)
            {
                RefRun entry;
                REH2_FOR_EACH_REF(room->connections, entry, value)
                {
                    SConnectionEdit* c = reinterpret_cast<SConnectionEdit*>(value);
                    if (id != c->room)
                    {
                        group = new LINKSORTREFTAB(32, 0);
                        groups.Add(reinterpret_cast<unsigned int>(group));
                        id = c->room;
                    }
                    group->AddSort(value, static_cast<float>(c->type), 0);
                }
            }
            room->connections->Clear();

            RefRun outer;
            REH2_FOR_EACH_REF(&groups, outer, key)
            {
                LINKSORTREFTAB* sorted = reinterpret_cast<LINKSORTREFTAB*>(key);
                if (sorted)
                {
                    RefRun inner;
                    REH2_FOR_EACH_REF(sorted, inner, item)
                        room->connections->Add(item);
                }
                delete sorted;
            }
        }
    }
}

void ZSoundGraphEdit::GetConnectingRooms(SGRoomEdit* room, unsigned int depth, SGRoomEdit* prev, void* data)
{
    if (!depth)
        m_startRoom = room;
    else if (room == m_startRoom || depth == 4)
        return;
    if (room == prev)
        return;
    REFTAB* exits = &room->exits;
    if (exits)
    {
        RefRun it;
        REH2_FOR_EACH_REF(exits, it, ref)
        {
            SExitEdit* exit = reinterpret_cast<SExitEdit*>(ref);
            ZGEOM* a = g_pSysInterface->m_engine->GeomRefToPtr(exit->exit.gate);
            ZGEOM* b = g_pSysInterface->m_engine->GeomRefToPtr(exit->exit.other);
            if (a && b)
            {
                SGRoomEdit* next;
                if (a->Parent() != room->room)
                    next = GetEditRoom(static_cast<ZROOM*>(a->Parent()));
                else
                    next = GetEditRoom(static_cast<ZROOM*>(b->Parent()));
                if (next == prev)
                    continue;
                SConnectionEdit* c = 0;
                if (next->room->m_soundGraphId > m_startRoom->room->m_soundGraphId)
                {
                    c = new SConnectionEdit;
                    c->room = next->room->m_soundGraphId;
                    c->type = -1;
                    c->exit = 0;
                    c->pair = 0;
                    c->via = 0;
                }

                switch (depth)
                {
                case 0:
                    if (c)
                    {
                        c->type = SoundConnection::Exit;
                        c->exit = exit;
                        c->AddTo(m_startRoom->connections, next);
                    }
                    GetConnectingRooms(next, 1, room, exit);
                    break;
                case 1:
                {
                    SExitPairEdit* pair = FindExitPair(room, exit, static_cast<SExitEdit*>(data));
                    if (pair)
                    {
                        if (c)
                        {
                            c->type = SoundConnection::ExitPair;
                            c->pair = pair;
                            c->AddTo(m_startRoom->connections, next);
                        }
                        GetConnectingRooms(next, 2, room, room);
                    }
                    break;
                }
                case 2:
                case 3:
                    if (c)
                    {
                        c->type = SoundConnection::ViaRoom;
                        c->via = static_cast<SGRoomEdit*>(data);
                        c->AddTo(m_startRoom->connections, next);
                    }
                    GetConnectingRooms(next, depth + 1, room, room);
                    break;
                default:
                    if (c)
                        delete c;
                }
            }
        }
    }
}

SExitPairEdit* ZSoundGraphEdit::FindExitPair(SGRoomEdit* room, SExitEdit* first, SExitEdit* second)
{
    REFTAB* pairs = &room->pairs;
    if (pairs)
    {
        RefRun it;
        REH2_FOR_EACH_REF(pairs, it, ref)
        {
            SExitPairEdit* pair = reinterpret_cast<SExitPairEdit*>(ref);
            if (pair->Matches(first, second))
                return pair;
        }
    }
    return 0;
}

SGRoomEdit* ZSoundGraphEdit::GetEditRoom(ZROOM* room)
{
    REFTAB* rooms = &m_editRooms;
    if (rooms)
    {
        RefRun it;
        REH2_FOR_EACH_REF(rooms, it, ref)
        {
            SGRoomEdit* edit = reinterpret_cast<SGRoomEdit*>(ref);
            if (room == edit->room)
                return edit;
        }
    }
    return 0;
}

void ZSoundGraphEdit::BuildGraphTables()
{
    // The iterator guards survive even for embedded REFTAB32 objects.
    if (m_editExits.Count())
    {
        m_exits = new SExit[m_editExits.Count()];
        unsigned int i = 0;
        if (&m_editExits)
        {
            RefRun it;
            REH2_FOR_EACH_REF(&m_editExits, it, ref)
            {
                SExitEdit* src = reinterpret_cast<SExitEdit*>(ref);
                m_exits[i].adjustment = src->exit.adjustment;
                m_exits[i].gate = src->exit.gate;
                m_exits[i].other = src->exit.other;
                vcpy(m_exits[i].vertices[0][0], src->exit.vertices[0][0]);
                vcpy(m_exits[i].vertices[0][1], src->exit.vertices[0][1]);
                vcpy(m_exits[i].vertices[0][2], src->exit.vertices[0][2]);
                vcpy(m_exits[i].vertices[0][3], src->exit.vertices[0][3]);
                vcpy(m_exits[i].vertices[1][0], src->exit.vertices[1][0]);
                vcpy(m_exits[i].vertices[1][1], src->exit.vertices[1][1]);
                vcpy(m_exits[i].vertices[1][2], src->exit.vertices[1][2]);
                vcpy(m_exits[i].vertices[1][3], src->exit.vertices[1][3]);
                vcpy(m_exits[i].center[0], src->exit.center[0]);
                vcpy(m_exits[i].center[1], src->exit.center[1]);
                vcpy(m_exits[i].normal[0], src->exit.normal[0]);
                vcpy(m_exits[i].normal[1], src->exit.normal[1]);
                src->index = i++;
            }
        }
    }

    REFTAB32 pairs;
    RefRun roomIt;
    if (&m_editRooms)
    {
        REH2_FOR_EACH_REF(&m_editRooms, roomIt, ref)
        {
            SGRoomEdit* room = reinterpret_cast<SGRoomEdit*>(ref);
            REFTAB* list = &room->pairs;
            if (list)
            {
                RefRun entry;
                REH2_FOR_EACH_REF(list, entry, val)
                    pairs.Add(val);
            }
            ++m_roomCount;
        }
    }

    if (pairs.Count())
    {
        m_pairs = new SExitPair[pairs.Count()];
        unsigned int i = 0;
        RefRun it;
        REH2_FOR_EACH_REF(&pairs, it, ref)
        {
            SExitPairEdit* src = reinterpret_cast<SExitPairEdit*>(ref);
            m_pairs[i].distance = src->distance;
            m_pairs[i].first = src->first->index;
            m_pairs[i].second = src->second->index;
            src->index = i++;
        }
        m_pairCount = i;
    }

    if (m_editRooms.Count())
    {
        m_rooms = new Room[m_editRooms.Count()];
        unsigned int total = 0;
        unsigned int i = 0;
        RefRun countIt;
        if (&m_editRooms)
        {
            REH2_FOR_EACH_REF(&m_editRooms, countIt, ref)
            {
                SGRoomEdit* room = reinterpret_cast<SGRoomEdit*>(ref);
                m_rooms[i].count = room->connections->Count();
                m_rooms[i].offset = 0;
                total += room->connections->Count();
                ++i;
            }
        }
        if (total)
        {
            m_connections = new unsigned int[total];
            unsigned int index = 0;
            RefRun run;
            REH2_FOR_EACH_REF(&m_editRooms, run, ref)
            {
                SGRoomEdit* room = reinterpret_cast<SGRoomEdit*>(ref);
                m_rooms[room->room->m_soundGraphId].offset = index;
                if (room->connections)
                {
                    RefRun entry;
                    REH2_FOR_EACH_REF(room->connections, entry, val)
                    {
                        SConnectionEdit* c = reinterpret_cast<SConnectionEdit*>(val);
                        m_connections[index++] = c->Pack();
                    }
                }
            }
            m_connectionCount = total;
        }
    }
}

bool ZSoundGraph::TestRooms(unsigned int from, unsigned int to, bool rangeOnly)
{
    if (from == to)
        return true;

    bool result = false;
    unsigned int rooms[4];
    int count = 1;
    int next = 0;
    rooms[0] = from;
    rooms[1] = to;
    // A connection through another room replaces the current test with two.
    while (count)
    {
        unsigned int a = rooms[next];
        unsigned int b = rooms[next + 1];
        if (a == -1U || b == -1U)
        {
            --count;
            continue;
        }
        if (b < a)
        {
            unsigned int temp = a;
            a = b;
            b = temp;
        }
        Room* room = m_rooms + a;
        unsigned int* connections = m_connections + room->offset;
        unsigned int n = room->count;
        if (b > SoundConnection::Room(connections[n - 1]) ||
            b < SoundConnection::Room(connections[0]))
        {
            if (rangeOnly)
                return false;
            break;
        }
        if (rangeOnly)
            return true;

        for (unsigned int i = 0; i < n; ++i)
        {
            unsigned int connection = connections[i];
            unsigned int index = SoundConnection::Index(connection);
            if (b != SoundConnection::Room(connection))
                continue;
            bool open = false;
            switch (SoundConnection::Type(connection))
            {
            case SoundConnection::Exit:
                if (m_exits[index].adjustment != 0.0f)
                    open = true;
                next += 2;
                break;
            case SoundConnection::ExitPair:
            {
                SExitPair* pair = m_pairs + index;
                if (m_exits[pair->first].adjustment != 0.0f && m_exits[pair->second].adjustment != 0.0f)
                    open = true;
                next += 2;
                break;
            }
            case SoundConnection::ViaRoom:
                count = 3;
                next = 0;
                rooms[0] = index;
                rooms[1] = a;
                rooms[2] = index;
                rooms[3] = b;
                break;
            default:
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
            if (open)
                result = true;
            break;
        }
        --count;
    }
    return result;
}

inline ZGATE* ZSoundGraph::GetRoomGate(SExitPair* pair, unsigned int room)
{
    ZGATE* gate = SoundGate(m_exits[pair->first].gate);
    if (SoundRoomId(gate) == room)
        return gate;
    gate = SoundGate(m_exits[pair->first].other);
    if (SoundRoomId(gate) == room)
        return gate;
    gate = SoundGate(m_exits[pair->second].gate);
    if (SoundRoomId(gate) == room)
        return gate;
    gate = SoundGate(m_exits[pair->second].other);
    return SoundRoomId(gate) == room ? gate : 0;
}

inline SExit* ZSoundGraph::GetRoomExit(SExitPair* pair, unsigned int room)
{
    if (SoundRoomId(SoundGate(m_exits[pair->first].gate)) == room ||
        SoundRoomId(SoundGate(m_exits[pair->first].other)) == room)
        return m_exits + pair->first;
    return m_exits + pair->second;
}

inline void __fastcall CreatePlane(float* a, float* b, float* c, float* normal)
{
    float ab[3], ac[3];
    vsub(ab, a, b);
    vsub(ac, a, c);
    vcross(normal, ab, ac);
    // SLUS subtracts the first point after the cross product.
    vsub(normal, a);
    vnorm(normal);
}

inline void __fastcall GetGateNormal(SExit* exit, float* normal)
{
    SoundGate(exit->gate)->GetRootNormal(normal);
}

inline void __fastcall GetGatePos(SExit* exit, float* position)
{
    ZGATE* gate = SoundGate(exit->gate);
    vcpy(position, gate->m_pBaseGeom->Pos());
    float matrix[9];
    gate->GetRootTM(matrix, position);
}

bool ZSoundGraph::TestRooms(float*, float*, unsigned int, unsigned int, unsigned int, float&)
{
    return true;
}
