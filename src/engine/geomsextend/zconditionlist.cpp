#define REH2_CONVPTR_OUT_OF_LINE
#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\zconditionlist.cpp"

#include "engine/system/actionmapdefinition.h"
#include "engine/geomsbase/zgeomfriend.h"
#include "zconditionlist.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/pathfinder/enemypathfinder_inline.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/zstring.h"
#include "engine/SDL_Shared/serialize.h"
#include "engine/system/sysmemnew.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zmath_inline.h"
#include <stdlib.h>
#include <string.h>
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/zhelper.h"
#include "engine/geomsbase/geomorigin.h"
#include "zconditionlist_inline.h"

__declspec(dllexport) ZGEOMCLASSINFO ZConditionList_ClassInfo("ZConditionList", sizeof(ZConditionList), "ZLIST", 0x80000c8, 0, 0,
    ZGEOMAllocator<ZConditionList>::AllocOne);

SInputActionDefinition ZActionMapActionsZCNDLIST[] = {
    {"Next", ActionActivation::Tap, "K_N", "0", 0, 0, 0},
    {"Prev", ActionActivation::Tap, "K_H", "0", 0, 0, 0},
    {"RECALC", ActionActivation::Tap, "K_R", "0", 0, 0, 0},
    {"DBG_NEXT", ActionActivation::Tap, "K_J", "0", 0, 0, 0},
    {"FOLLOWTARGET", ActionActivation::Tap, "K_U", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(ZCNDLIST, false)

ZConditionList::ZConditionList(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLIST(info, name, base),
      m_initial(new DynamicStack_t<SCornerWeights*>(100)), m_weights(m_initial),
      m_unknown_0052(0)
{
    m_pathFinder = 0;
    vset(m_position, 0.0f, 0.0f, 0.0f);
    m_points = 0;
    m_ranked = 0;
    m_cornerIndex = 0;
    m_recalcPhase = RecalcIdle;
    m_autoStep = 0;
    m_followTarget = false;
    m_unknown_0062 = -1;
}

ZConditionList::~ZConditionList()
{
    if (m_points)
        delete[] m_points;
    if (m_ranked)
        delete[] m_ranked;
    g_pSysInterface->m_actions->RemoveActionMap("ZCNDLIST");
    while (m_weights->getNumStacked())
        delete m_weights->pop();
    delete m_initial;
}

void ZConditionList::ClassInit()
{
    ZLIST::ClassInit();
    Initialize();
    m_cornerScan = false;
    m_lastSearch = TIMETYPE();
    m_cachedIndex = 0;
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapZCNDLISTInstance, "ZCNDLIST", 0);
}

void ZConditionList::ClassInit2()
{
    ZLIST::ClassInit2();
    m_pathFinder = EnemyPathFinder();
}

unsigned int ZConditionList::GetAttackCorner(unsigned int first, unsigned int second, float* target)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(first);
    g_pSysInterface->m_engine->GeomRefToPtr(second);
    if (!geom)
        return 0;

    float position[3], origin[3];
    vcpy(position, target);
    OriginInRoot(origin, geom);
    int index = FindClosestIdx(position);
    if (index >= 0)
    {
        m_cornerIndex = index;
        SCornerWeights* weights = (*m_weights)[index];
        REF ref = ReadSceneCom("HitmanGround");
        ZGEOM* hitman = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        float matrix[9], hitmanPosition[3];
        if (hitman)
            hitman->GetRootTM(matrix, hitmanPosition);
        float now = float(g_pSysInterface->m_frameTime.secs);
        now *= 1.0f / 1024.0f;
        unsigned int corner = weights->getBestCorner(matrix, origin, position, second, now, 10.0f);
        ZGEOM* current = g_pSysInterface->m_engine->GeomRefToPtr(weights->reference);
        if (current)
        {
            float point[3];
            OriginInRoot(point, current);
        }
        return corner;
    }
    return 0;
}

// Another level of inlining here changes the code in two callers.
static inline float DistanceToLocation(ZGEOM* target, float* point, const float* origin)
{
    vset(point, 0.0f, 0.0f, 0.0f);
    target->GetRootPoint(point);
    vsub(point, origin);
    return vlen(point);
}

unsigned int ZConditionList::GetNearestAttackCorner(unsigned int first, unsigned int second)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(first);
    ZGEOM* other = g_pSysInterface->m_engine->GeomRefToPtr(second);
    if (!geom)
        return 0;
    if (!other)
        return 0;
    unsigned int result = 0;
    float origin[3], point[3];
    float best = 10000000.0f;
    OriginInRoot(origin, geom);
    if (m_refs)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_refs, it, entry)
        {
            ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(*entry);
            if (target)
            {
                float distance = DistanceToLocation(target, point, origin);
                if (best > distance)
                {
                    result = *entry;
                    best = distance;
                }
            }
        }
    }
    return result;
}

static inline unsigned int NamedLocation(ZConditionList* list, const char* name, bool wildcard)
{
    if (list->m_refs)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(list->m_refs, it, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(*ref);
            if (!geom)
                continue;
            ZGeomFriend info(geom);
            const char* location = info.m_pName;
            if (!(wildcard ? striwcmp(location, name) : stricmp(location, name)))
                return *ref;
        }
    }
    return 0;
}

unsigned int ZConditionList::GetNamedLocation(const char* name)
{
    return NamedLocation(this, name, false);
}

unsigned int ZConditionList::GetBestNamedLocation(const char* name)
{
    return NamedLocation(this, name, true);
}

int* ZConditionList::GetMaxDistLocation(unsigned int ref, bool nearest)
{
    static int result[2];
    result[0] = 0;
    result[1] = 0;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    result[0] = m_refs->GetRefNr(0);
    if (geom)
    {
        float origin[3], point[3];
        OriginInRoot(origin, geom);
        float best = nearest ? 1.0e38f : -1.0e38f;
        if (m_refs)
        {
            RefRun it;
            REH2_FOR_EACH_REF_PTR(m_refs, it, entry)
            {
                ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(*entry);
                if (target)
                {
                    float distance = DistanceToLocation(target, point, origin);
                    if (nearest ? distance < best : distance > best)
                    {
                        best = distance;
                        result[0] = *entry;
                    }
                }
            }
        }
    }
    return result;
}

unsigned int ZConditionList::GetTrailOnLocation(unsigned int ref)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    unsigned int result = 0;
    if (geom)
    {
        float origin[3], point[3];
        OriginInRoot(origin, geom);
        float best = 1.0e38f;
        if (m_refs)
        {
            RefRun it;
            REH2_FOR_EACH_REF_PTR(m_refs, it, entry)
            {
                ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(*entry);
                if (target)
                {
                    float distance = DistanceToLocation(target, point, origin);
                    float angle = fast_fabs(geom->GetAngleToObject(*entry));
                    if (angle < 135.0f && distance > 350.0f && distance < 2000.0f && distance < best)
                    {
                        result = *entry;
                        best = distance;
                    }
                }
            }
        }
    }
    return result;
}

unsigned int ZConditionList::GetRndLocation(unsigned int previous)
{
    int count = m_refs->Count();
    int index = g_pSysInterface->Rand(REH2_SOURCE_FILE, 399) % count;
    if ((unsigned int)index == previous)
        index = (index + 1) % count;
    return m_refs->GetRefNr(index);
}

inline unsigned int ZConditionList::SequenceAfter(unsigned int previous, bool reverse)
{
    bool found = false;
    m_refs->Count(); // Retained virtual call on both platforms.
    if (m_refs)
    {
        RefRun it;
        if (reverse)
            m_refs->RunInitPrevRef(&it);
        else
            m_refs->RunInitNxtRef(&it);
        REF* ref = reverse ? m_refs->RunPrevRefPtr(&it) : m_refs->RunNxtRefPtr(&it);
        while (ref)
        {
            if (found)
                return *ref;
            if (*ref == previous)
                found = true;
            ref = reverse ? m_refs->RunPrevRefPtr(&it) : m_refs->RunNxtRefPtr(&it);
        }
    }
    return m_refs->GetRefNr(0);
}

unsigned int ZConditionList::GetSeqLocation(unsigned int previous)
{
    return SequenceAfter(previous, false);
}

unsigned int ZConditionList::GetSeqLocationRev(unsigned int previous)
{
    return SequenceAfter(previous, true);
}

int ZConditionList::FindTreeSize()
{
    int count = 0;
    if (m_refs)
    {
        RefRun it;
        REH2_FOR_EACH_REF(m_refs, it, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            const ZBaseGeom* current = geom->m_pBaseGeom;
            while (current)
            {
                ++count;
                geom->RecurGetNext(&current);
            }
        }
    }
    return count;
}

struct SConditionElementBase
{
    float distance2;
    int uses;
    ZHELPER* label;
    // Inferred from the Fire and Attack fields in DisplayDebug.
    float fireQuality;
    float attackQuality;
    TIMETYPE lastUsed;
    int unknown_0018;
    REF owner;
    TIMETYPE assigned;
};

struct SConditionEntry
{
    REF ref;
    SConditionElementBase data;
};

// Shared by the corner inspection and recalculation commands.
static unsigned int lHlp[ZConditionList::SCornerWeights::CornerCount] = {0};
static unsigned int lHlpCur = 0;
static ZHELPER* pTextHelp[ZConditionList::SCornerWeights::CornerCount] = {0};

static inline void RemoveCornerLine(int i)
{
    if (lHlp[i])
    {
        g_pSysInterface->m_engine->m_pRoot->RemoveLine(lHlp[i]);
        lHlp[i] = 0;
        delete pTextHelp[i];
        pTextHelp[i] = 0;
    }
}

// Provisional explanation for two name conversions and 512 bytes of
// stack space in both builds. Nearby diagnostics use 512-byte strings.
// The reference executes no formatter here.
static inline void FormatCornerNames(char* text, const char* candidate, const char* current,
                                     const char* format = 0)
{
    if (format)
        g_pSysInterface->BeforeFormat()->SPrintF(text, format, candidate, current);
}

void ZConditionList::PreCalcCornerWeights()
{
    float position[3], point[3];
    char text[512];
    if (m_cornerWeightMode != UseCornerWeights)
        return;
    while (m_weights->getNumStacked())
        delete m_weights->pop();
    if (!m_refs)
        return;
    RefRun it;
    REH2_FOR_EACH_REF(m_refs, it, ref)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        const ZBaseGeom* current = geom->m_pBaseGeom;
        for (; current; geom->RecurGetNext(&current))
        {
            if (!current || current->IsDerivedFrom(ZGROUP::TypeID))
                continue;
            SCornerWeights* weights = new SCornerWeights;
            m_weights->push(weights);
            weights->reference = g_pSysInterface->m_engine->GeomPtrToRef((ZBaseGeom*)current);
            float matrix[9];
            OriginInRoot(position, current);
            current->GetRootTM(matrix, position);
            if (!m_refs)
                continue;
            RefRun others;
            REH2_FOR_EACH_REF(m_refs, others, other)
            {
                ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(other);
                const ZBaseGeom* candidate = target->m_pBaseGeom;
                for (; candidate; target->RecurGetNext(&candidate))
                {
                    if (stristr(candidate->Name(), "omni") || candidate->IsDerivedFrom(ZGROUP::TypeID)
                            || candidate == current)
                        continue;
                    float local[3], delta[3];
                    OriginInLocal(local, candidate, current);
                    OriginInRoot(point, candidate);
                    vsub(delta, point, position);
                    FormatCornerNames(text, candidate->CalcTotalName(true), current->CalcTotalName(true));
                }
            }
        }
    }
}

void ZConditionList::CalcQualityForCurrent()
{
    static unsigned int cnt = 0;
    if (m_recalcPhase == RecalcIdle)
        return;
    unsigned int previous = cnt;
    if (g_pSysInterface->m_actions->CheckAction("DBG_NEXT", 0) || m_autoStep)
        ++cnt;
    if (cnt == previous)
        return;
    if (cnt == m_weights->getNumStacked())
    {
        m_autoStep = 0;
        m_recalcPhase = RecalcIdle;
        cnt = 0;
        g_pSysInterface->m_engine->m_pRoot->RemoveLine(lHlpCur);
        lHlpCur = 0;
        return;
    }

    SCornerWeights* weights = (*m_weights)[m_cornerIndex];
    unsigned int ref = weights->reference;
    ZBaseGeom* current = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    float position[3], matrix[9];
    OriginInRoot(position, current);
    current->GetRootTM(matrix, position);
    if (m_recalcPhase == RecalcBegin)
    {
        for (int i = 0; i < SCornerWeights::CornerCount; ++i)
        {
            weights->corners[i].weight = 0.0f;
            RemoveCornerLine(i);
        }
        cnt = 0;
        m_recalcPhase = RecalcRunning;
    }
    unsigned int other = (*m_weights)[cnt]->reference;
    if (other == ref)
        return;
    ZBaseGeom* target = g_pSysInterface->m_engine->GeomRefToBasePtr(other);
    if (!target || stristr(target->Name(), "omni") || target->IsDerivedFrom(ZGROUP::TypeID) || target == current)
        return;
    float point[3];
    {
        float local[3];
        OriginInLocal(local, target, current);
    }
    OriginInRoot(point, target);
    if (lHlpCur)
        g_pSysInterface->m_engine->m_pRoot->RemoveLine(lHlpCur);
    lHlpCur = g_pSysInterface->m_engine->m_pRoot->AddLine(position, point, 0x99ee22);
}

float ZConditionList::CalcCornerWeight(ZBaseGeom* geom, float* origin, float* target, float)
{
    float delta[3], local[3], forward[3];
    vsub(delta, origin, target);
    vcpy(local, target);
    vset(forward, 0.0f, 0.0f, -1.0f);
    geom->GetLocalPoint(local);
    vnorm(local);
    float facing = vdot(local, forward);
    if (facing > -0.4f)
        facing += 0.5f;
    if (facing < -0.5f)
        facing -= 0.2f;
    if (facing > 1.0f)
        facing = 1.0f;
    COLI test;
    vcpy(test.lp, origin);
    test.lp[1] += 150.0f;
    vcpy(local, target);
    local[1] += 150.0f;
    vsub(test.ln, local, test.lp);
    float visibility = 1.0f;
    if (!g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &test, GT_StdObjs, GeomCollision::Background, -1, true, false))
        visibility = 333.5f;
    if (facing < -1.0f)
        facing = -1.0f;
    float penalty = 0.0f;
    if (fast_fabs(delta[1]) > 220.0f)
        penalty = -2.0f;
    float score;
    if (stristr("Attack", geom->Name()))
        score = CalcDistanceQuality(vlen(delta), 30.0f, 200.0f, 1000.0f);
    else
        score = CalcDistanceQuality(vlen(delta), 200.0f, 500.0f, 1000.0f);
    if (penalty < 0.0f)
        return penalty;
    return visibility * facing * score;
}

float ZConditionList::CalcDistanceQuality(float distance, float minimum, float optimum, float maximum)
{
    if (distance < minimum)
        return 0.0f;
    if (distance > maximum)
        return maximum / distance * 0.05f;
    if (distance < optimum)
        return (distance - minimum) / (optimum - minimum);
    return (maximum - distance) / ((maximum - optimum) * 0.5f) + 0.1f;
}

int ZConditionList::FindClosestIdx(float* position)
{
    if (g_pSysInterface->m_frameTime.secs - m_lastSearch.secs < TIMETYPE(1).secs)
        return m_cachedIndex;
    DynamicStackIterator_t<SCornerWeights*> iter(*m_weights);
    int index = 0;
    float best = 1.0e10f;
    int visible = -1;
    int nearest = -1;
    float closest = 1.0e13f;
    for (; !iter.atEnd(); iter++, ++index)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(iter.value()->reference);
        if (geom)
        {
            float point[3], delta[3];
            OriginInRoot(point, geom);
            vsub(delta, position, point);
            float distance = vlen(delta);
            if (distance < closest)
            {
                closest = distance;
                nearest = index;
            }
            if (fast_fabs(delta[1]) < 150.0f && distance < 1000.0f)
            {
                COLI test;
                vcpy(test.lp, position);
                vsub(test.ln, point, position);
                if (!g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                    &test, GT_StdObjs, GeomCollision::Background, -1, true, false)
                    && distance < best)
                {
                    best = distance;
                    visible = index;
                }
            }
        }
    }
    m_lastSearch = g_pSysInterface->m_frameTime;
    if (visible >= 0)
        return m_cachedIndex = visible;
    return m_cachedIndex = nearest;
}

int ZConditionList::ClassCommand(unsigned short command, void* data)
{
    if (command == REH2_REGISTER_MESSAGE("MSG_EDITORCALCTABLE", 849))
    {
        PreCalcCornerWeights();
        SerialInfo_t serial;
        toDisk(serial);
        *static_cast<char**>(data) = serial.getBulk();
    }
    else
        ZLIST::ClassCommand(command, data);
    return 0;
}

void ZConditionList::toDisk(SerialInfo_t& serial)
{
    // The three fields take 12 bytes. The owned buffer keeps one end byte.
    unsigned int bytes = 13;
    for (unsigned int i = 0; i < m_weights->getNumStacked(); ++i)
        bytes += (*m_weights)[i]->serialSize();
    serial.allocBulk(bytes);
    serial.saveuint32(bytes);
    serial.savefloat(0.5f);
    serial.saveuint32(m_weights->getNumStacked());
    for (int j = m_weights->getNumStacked() - 1; j >= 0; --j)
        (*m_weights)[j]->toSerial(serial);
}

void ZConditionList::fromDisk(SerialInfo_t& serial)
{
    serial.rewind(0);
    unsigned int bytes;
    float version;
    unsigned int count;
    serial.loaduint32(bytes);
    serial.loadfloat(version);
    serial.loaduint32(count);
    while (m_weights->getNumStacked())
        delete m_weights->pop();
    m_weights->resetStorage(count + 1);
    for (unsigned int i = 0; i < count; ++i)
    {
        SCornerWeights* weights = new SCornerWeights;
        weights->fromSerial(serial);
        m_weights->push(weights);
    }
}

void ZConditionList::UpdateDebugShowIdx()
{
    if (m_cornerWeightMode != UseCornerWeights)
        return;
    if (m_recalcPhase == RecalcIdle)
    {
        if (m_followTarget)
        {
            REF ref = ReadSceneCom("HitmanGround");
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (!geom)
                return;
            float position[3];
            OriginInRoot(position, geom);
            m_cornerIndex = FindClosestIdx(position);
        }
        if (g_pSysInterface->m_actions->CheckAction("Next", 0))
        {
            ++m_cornerIndex;
            if (m_cornerIndex > m_weights->getNumStacked() - 1)
                m_cornerIndex = m_weights->getNumStacked() - 1;
        }
        if (g_pSysInterface->m_actions->CheckAction("Prev", 0))
        {
            --m_cornerIndex;
            if (m_cornerIndex < 0)
                m_cornerIndex = 0;
        }
    }
    if (g_pSysInterface->m_actions->CheckAction("RECALC", 0))
    {
        if (m_recalcPhase != RecalcIdle)
            m_autoStep = 1;
        else
            m_recalcPhase = RecalcBegin;
    }
    if (g_pSysInterface->m_actions->CheckAction("FOLLOWTARGET", 0))
        m_followTarget = !m_followTarget;
}

void ZConditionList::DebugShowPreCalcWeights()
{
    if (m_cornerWeightMode != UseCornerWeights || m_recalcPhase != RecalcIdle)
        return;
    unsigned int colors[SCornerWeights::CornerCount] = {
        0xff0000, 0x00ff00, 0x0000ff, 0xffffff,
        0x0ff000, 0x000ff0, 0xf0000f, 0x66aaee,
        0xfff000, 0x0f00f0, 0x000fff, 0xaa66ee
    };
    SCornerWeights* weights = (*m_weights)[m_cornerIndex];
    if (!weights)
        return;
    ZGEOM* current = g_pSysInterface->m_engine->GeomRefToPtr(weights->reference);
    if (!current)
        return;
    float matrix[9], position[3], hitmanMatrix[9], hitmanPosition[3];
    current->GetRootTM(matrix, position);
    REF ref = ReadSceneCom("HitmanGround");
    ZGEOM* hitman = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    // Both builds leave hitmanMatrix uninitialized when HitmanGround is absent.
    if (hitman)
        hitman->GetRootTM(hitmanMatrix, hitmanPosition);

    float point[3];
    for (int i = 0; i < SCornerWeights::CornerCount; ++i)
    {
        RemoveCornerLine(i);
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(weights->corners[i].reference);
        if (!geom)
            continue;
        float direction[3];
        OriginInRoot(point, geom);
        vsub(direction, point, position);
        vnorm(direction);
        char text[512];
        if (vdot(hitmanMatrix, direction) < 0.0f)
        {
            lHlp[i] = g_pSysInterface->m_engine->m_pRoot->AddLine(position, point, 0xffffff);
            g_pSysInterface->BeforeFormat()->SPrintF(text, "   %5.3f", 1.0f / weights->corners[i].weight);
        }
        else
        {
            lHlp[i] = g_pSysInterface->m_engine->m_pRoot->AddLine(position, point, colors[i]);
            g_pSysInterface->BeforeFormat()->SPrintF(text, "   %5.3f", weights->corners[i].weight);
        }
        pTextHelp[i] = g_pSysInterface->m_engine->m_pRoot->AddText(
            point, text, 0xaaaaaa, "ZTEXT");
    }
}

void ZConditionList::ClassFrameUpdate()
{
    ZLIST::ClassFrameUpdate();
}

void ZConditionList::EnableCornerScan(bool enable)
{
    m_cornerScan = enable;
}

int __cdecl CompareSafePoints(const void* first, const void* second)
{
    const ZConditionList::SafePoint* a = *static_cast<ZConditionList::SafePoint* const*>(first);
    const ZConditionList::SafePoint* b = *static_cast<ZConditionList::SafePoint* const*>(second);
    float difference = a->score - b->score;
    if (difference < 0.0f)
        return -1;
    if (difference > 0.0f)
        return 1;
    return 0;
}

void ZConditionList::FreeSafePoint(unsigned int owner)
{
    for (int i = 0; i < m_pointCount; ++i)
        if (m_points[i].owner == owner)
        {
            m_points[i].owner = 0;
            m_points[i].occupied = TIMETYPE();
            return;
        }
}

void ZConditionList::BlockSafePoint(int index, unsigned int owner)
{
    m_points[index].owner = owner;
    m_points[index].occupied = g_pSysInterface->m_frameTime + 1000000.0f;
}

void ZConditionList::OccupySafePoint(int index, unsigned int owner)
{
    m_points[index].owner = owner;
    m_points[index].occupied = g_pSysInterface->m_frameTime;
}

bool ZConditionList::IsSafePointOccupied(int index)
{
    // The PS2 name is counterintuitive. Both builds return true for an
    // unowned point or an expired timestamp. The callers test for zero.
    return !m_points[index].owner ||
        m_points[index].occupied.secs < g_pSysInterface->m_frameTime.secs - TIMETYPE::FromSeconds(20.0f).secs;
}

inline unsigned int ZConditionList::ReserveBestPoint(unsigned int owner)
{
    qsort(m_ranked, m_pointCount, sizeof(SafePoint*), CompareSafePoints);
    OccupySafePoint(m_ranked[m_pointCount - 1] - m_points, owner);
    return m_ranked[m_pointCount - 1]->reference;
}

// Both selectors form this difference. The help score only uses
// the distance from the owner.
static inline void PointDirection(unsigned int owner, unsigned int target,
                                  float* origin, float* destination, float* direction)
{
    ZGEOM* first = g_pSysInterface->m_engine->GeomRefToPtr(owner);
    origin[0] = origin[1] = origin[2] = 0.0f;
    first->GetRootPoint(origin);
    ZGEOM* second = g_pSysInterface->m_engine->GeomRefToPtr(target);
    destination[0] = destination[1] = destination[2] = 0.0f;
    second->GetRootPoint(destination);
    vsub(direction, destination, origin);
}

inline unsigned int ZConditionList::ReservePointAt(int index, unsigned int owner)
{
    OccupySafePoint(index, owner);
    return m_points[index].reference;
}

static inline int RandomPointIndex(int count, int line)
{
    return (int)(g_pSysInterface->FRand(REH2_SOURCE_FILE, line) * count);
}

unsigned int ZConditionList::GetBestSafePoint(unsigned int owner, unsigned int target)
{
    if (target)
        return GetBestSafePointV2(owner, target);
    int count = m_pointCount;
    int index = RandomPointIndex(count, 1211);
    for (int i = 0; i < count; ++i)
    {
        if (!IsSafePointOccupied(index))
            return ReservePointAt(index, owner);
        index = (index + 1) % count;
    }
    return 0;
}

unsigned int ZConditionList::GetBestSafePointV2(unsigned int owner, unsigned int target)
{
    if (!m_pointCount)
        return 0;
    float origin[3], destination[3], direction[3], point[3], delta[3];
    float fromOrigin[3];
    PointDirection(owner, target, origin, destination, direction);
    for (int i = 0; i < m_pointCount; ++i)
    {
        m_points[i].score = -1.0e38f;
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_points[i].reference);
        if (!geom)
            continue;
        if (m_points[i].owner)
        {
            if (m_points[i].occupied.secs >= g_pSysInterface->m_frameTime.secs - TIMETYPE::FromSeconds(20.0f).secs &&
                m_points[i].owner != owner)
                continue;
            if (m_points[i].owner == owner)
            {
                m_points[i].score = -1.0e38f;
                m_points[i].owner = 0;
                continue;
            }
            m_points[i].owner = 0;
        }
        point[0] = point[1] = point[2] = 0.0f;
        geom->GetRootPoint(point);
        vsub(delta, point, destination);
        vsub(fromOrigin, point, origin); // Retained by the inline vector helper.
        if (vdot(delta, direction) > 0.0)
            m_points[i].score = -1.0f / (vlen2(delta) + 1.0f);
        else if (vlen2(delta) < 300.0f)
            m_points[i].score = -1.0e38f;
        else
            m_points[i].score = vlen2(delta);
    }
    return ReserveBestPoint(owner);
}

unsigned int ZConditionList::GetBestHelpPoint(unsigned int owner, unsigned int target)
{
    if (target)
        return GetBestHelpPointV2(owner, target);
    int count = m_pointCount;
    int index = RandomPointIndex(count, 1437);
    for (int i = 0; i < count; ++i)
    {
        if (!IsSafePointOccupied(index))
            return ReservePointAt(index, owner);
        index = (index + 1) % count;
    }
    return 0;
}

unsigned int ZConditionList::GetBestHelpPointV2(unsigned int owner, unsigned int target)
{
    if (!m_pointCount)
        return 0;
    float origin[3], destination[3], direction[3], point[3], delta[3];
    PointDirection(owner, target, origin, destination, direction);
    for (int i = 0; i < m_pointCount; ++i)
    {
        m_points[i].score = -1.0e38f;
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_points[i].reference);
        if (!geom)
            continue;
        if (m_points[i].owner &&
            m_points[i].occupied.secs < g_pSysInterface->m_frameTime.secs - TIMETYPE::FromSeconds(20.0f).secs)
            m_points[i].owner = 0;
        if (m_points[i].owner &&
            m_points[i].occupied.secs > g_pSysInterface->m_frameTime.secs - TIMETYPE::FromSeconds(5.0f).secs)
        {
            m_points[i].score = -1.0e38f;
            continue;
        }
        point[0] = point[1] = point[2] = 0.0f;
        geom->GetRootPoint(point);
        vsub(delta, point, origin);
        m_points[i].score = 1.0f / (1.0f + vlen2(delta));
    }
    return ReserveBestPoint(owner);
}

int* ZConditionList::ListCalcBestMove(unsigned int first, unsigned int second)
{
    static int result[2];
    int index = 0;
    result[0] = CalcBestMove(&index, first, second);
    result[1] = index;
    return result;
}

void ZConditionList::CopyDataBlock(DBLK* block)
{
    RefRun it;
    if (!m_refs)
        m_refs = new REFTAB(64, sizeof(SConditionElementBase) / sizeof(REF));
    ZLIST::CopyDataBlock(block);
    if (block->GetType() == DataTag::Long)
    {
        int value;
        block->Get(&value, 1);
        m_cornerWeightMode = value;
        if (block->GetType() == DataTag::Data)
        {
            void* data;
            int size = block->Get(&data);
            if (size > 0)
            {
                SerialInfo_t serial;
                data = static_cast<char*>(data) - 4;
                serial.setBulk(static_cast<char*>(data), *static_cast<int*>(data));
                fromDisk(serial);
            }
        }
    }

    if (m_refs)
    {
        m_refs->RunInitNxtRef(&it);
        SConditionEntry* entry;
        while ((entry = (SConditionEntry*)m_refs->RunNxtRefPtr(&it)) != 0)
            memset(&entry->data, 0, sizeof(entry->data));
    }

    m_pointCount = m_refs->Count();
    if (m_pointCount)
    {
        m_points = new SafePoint[m_pointCount];
        m_ranked = new SafePoint*[m_pointCount];
        if (m_refs)
        {
            RefRun points;
            int i = 0;
            REH2_FOR_EACH_REF(m_refs, points, ref)
            {
                m_points[i].reference = ref;
                m_points[i].owner = 0;
                m_points[i].occupied = TIMETYPE();
                m_ranked[i] = &m_points[i];
                ++i;
            }
        }
    }
    block->NextBlock();
}

int ZConditionList::CalcBestMove(int* status, unsigned int currentRef, unsigned int owner)
{
    ZGEOM* actor = g_pSysInterface->m_engine->GeomRefToPtr(owner);
    if (!actor)
        return 0;
    float origin[3];
    OriginInRoot(origin, actor);
    *status = 0;
    SelectInit();
    ZGEOM* best = 0;
    ZGEOM* current = g_pSysInterface->m_engine->GeomRefToPtr(currentRef);
    SConditionElementBase* bestData;
    REFTAB32 possible;
    AddPossible(&possible, owner, origin);
    RefRun it;
    REH2_FOR_EACH_REF(&possible, it, ref)
    {
        SConditionEntry* entry = (SConditionEntry*)ref;
        SConditionElementBase* data = &entry->data;
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(entry->ref);
        if (!best)
        {
            best = geom;
            bestData = data;
        }
        else if (SelectCompare(origin, current, best, bestData, geom, data))
        {
            best = geom;
            bestData = data;
        }
    }
    if (!best)
        return 0;
    SelectEnd(status, owner, current, &possible, origin, best, bestData);
    return g_pSysInterface->m_engine->GeomPtrToRef(best);
}

void ZConditionList::Initialize()
{
}

void ZConditionList::DisplayDebug()
{
    if (!m_refs)
        return;
    RefRun it;
    m_refs->RunInitNxtRef(&it);
    SConditionEntry* entry;
    while ((entry = (SConditionEntry*)m_refs->RunNxtRefPtr(&it)) != 0)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(entry->ref);
        char text[512];
        if (!entry->data.fireQuality && !entry->data.attackQuality)
            strcpy(text, "0");
        else
            g_pSysInterface->BeforeFormat()->SPrintF(text, "Fire %.2f Attack %.2f",
                entry->data.fireQuality, entry->data.attackQuality);
        if (entry->data.owner)
        {
            ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(entry->data.owner);
            if (owner)
                g_pSysInterface->BeforeFormat()->SPrintF(text, "Lock %s", objectName(owner->Parent()));
            else
                g_pSysInterface->BeforeFormat()->SPrintF(text, "Lock by zero ptr");
        }
        float position[3];
        OriginInRoot(position, geom);
        if (!entry->data.label)
            entry->data.label = g_pSysInterface->m_engine->m_pRoot->AddText(
                position, text, 0xffffff, "ZTEXT");
        else
            entry->data.label->ModifyText(position, text, 0xffffff);
    }
}

void ZConditionList::AddPossible(REFTAB* possible, unsigned int owner, const float* origin)
{
    if (!m_refs)
        return;
    RefRun it;
    m_refs->RunInitNxtRef(&it);
    SConditionEntry* entry;
    while ((entry = (SConditionEntry*)m_refs->RunNxtRefPtr(&it)) != 0)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(entry->ref);
        if (!geom)
            continue;
        SConditionElementBase* data = &entry->data;
        data->attackQuality = 0.0f;
        if (data->lastUsed.secs && data->lastUsed.secs + TIMETYPE(4).secs < g_pSysInterface->m_frameTime.secs)
        {
            data->lastUsed = TIMETYPE(0x1fffff);
            data->uses = 0;
        }
        float point[3];
        OriginInRoot(point, geom);
        float distance2 = vdist2(origin, point);
        if (distance2 < 4000000.0f)
        {
            data->lastUsed = g_pSysInterface->m_frameTime;
            data->distance2 = distance2;
            possible->Add((unsigned int)entry);
            CalcAttackQuality(owner, origin, geom, data);
        }
    }
}

void ZConditionList::SelectInit()
{
}

void ZConditionList::SelectEnd(int* status, unsigned int owner, ZGEOM* current, REFTAB* possible,
    const float* origin, ZGEOM* best, SConditionElementBase* data)
{
    if (current != best)
    {
        ++data->uses;
        data->lastUsed = g_pSysInterface->m_frameTime;
        int uses = data->uses;
        float position[3];
        OriginInRoot(position, best);
        if (possible)
        {
            RefRun it;
            REH2_FOR_EACH_REF(possible, it, ref)
            {
                SConditionEntry* entry = (SConditionEntry*)ref;
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(entry->ref);
                float point[3];
                OriginInRoot(point, geom);
                if (vdist2(position, point) < 90000.0f)
                {
                    entry->data.uses = uses;
                    entry->data.lastUsed = g_pSysInterface->m_frameTime;
                }
                if (entry->data.owner == owner)
                {
                    entry->data.assigned = TIMETYPE(0x1fffff);
                    entry->data.owner = 0;
                }
            }
        }
    }
    data->owner = owner;
    data->assigned = g_pSysInterface->m_frameTime;
    if (data->attackQuality)
        *status = 1;
    else if (vdist2(origin, m_position) < 1000000.0f)
        *status = 2;
}

float ZConditionList::CalcCrossHitmanQuality(const float* origin, ZGEOM* geom)
{
    float point[3], toPoint[3], toActor[3];
    OriginInRoot(point, geom);
    vsub(toPoint, point, m_position);
    vsub(toActor, origin, m_position);
    vnorm(toPoint);
    vnorm(toActor);
    float quality = vdot(toPoint, toActor);
    if (quality < 0.0f)
        quality = 0.0f;
    return quality;
}

float ZConditionList::CalcAttackQuality(unsigned int owner, const float* origin, ZGEOM* geom,
    SConditionElementBase* data)
{
    float result = 0.0f;
    if ((!data->owner || data->owner == owner) && data->fireQuality)
    {
        float distance = fast_sqr(data->distance2);
        float quality = CalcDistanceQuality(distance, 0.0f, 0.0f, 2000.0f);
        quality *= data->fireQuality * CalcCrossHitmanQuality(origin, geom);
        if (distance > 200.0f)
            result = quality;
        else if (quality)
        {
            float position[3];
            OriginInRoot(position, geom);
            if (vdist(origin, position) < distance + 200.0f)
                result = quality;
        }
    }
    data->attackQuality = result;
    return result;
}

bool ZConditionList::SelectCompare(const float*, ZGEOM* current, ZGEOM* best,
    SConditionElementBase* bestData, ZGEOM* candidate, SConditionElementBase* data)
{
    float bestQuality = bestData->attackQuality;
    float quality = data->attackQuality;
    if (quality != bestQuality)
    {
        if (quality > bestQuality)
            return true;
        return false;
    }
    if (current == best)
        return false;
    if (current == candidate)
        return true;
    if (bestData->uses != data->uses)
    {
        if (bestData->uses > data->uses)
            return true;
    }
    else if (data->distance2 < bestData->distance2)
        return true;
    return false;
}

bool ZConditionList::Save(ZSaveGame* save)
{
    ZLIST::Save(save);
    save->Add(m_cornerWeightMode);
    SerialInfo_t serial;
    toDisk(serial);
    save->Add(serial.getBulkSize());
    save->Add(serial.getBulk(), serial.getBulkSize());
    *save << m_cornerIndex << m_recalcPhase << m_autoStep << m_followTarget;
    *save << m_cornerScan << m_lastSearch << m_cachedIndex;
    *save << m_position << m_unknown_0052;
    *save << m_pointCount << m_unknown_0062;
    for (int i = 0; i < m_pointCount; ++i)
    {
        *save << m_points[i].owner;
        *save << m_points[i].occupied;
    }
    return true;
}

bool ZConditionList::Load(ZLoadGame* load)
{
    ZLIST::Load(load);
    unsigned int value;
    *load >> value;
    m_cornerWeightMode = value;
    *load >> value;
    SerialInfo_t serial;
    serial.allocBulk(value);
    load->Get(serial.getBulk(), value);
    fromDisk(serial);
    *load >> m_cornerIndex >> m_recalcPhase >> m_autoStep >> m_followTarget;
    *load >> m_cornerScan >> m_lastSearch >> m_cachedIndex;
    *load >> m_position >> m_unknown_0052;
    *load >> m_pointCount >> m_unknown_0062;
    for (int i = 0; i < m_pointCount; ++i)
    {
        *load >> m_points[i].owner;
        *load >> m_points[i].occupied;
    }
    return true;
}

void ZConditionList::Load2()
{
    ZLIST::Load2();
    m_pathFinder = EnemyPathFinder();
}
