#define REH2_INLINE_TIME_CONVERSION
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsextend/zactor.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include <stdlib.h>

#pragma pack(push, 1)
struct SActorPosInfo
{
    float position[3];
    ZActor* actor;
    bool moved;
};

class CActorCollision : public CBaseEvent<ZLIST>
{
public:
    CActorCollision();
    virtual ~CActorCollision();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void Init(ZLIST*, DBREAD&);
    virtual void Init2();
    void InitArrays();
    virtual void End();
    virtual bool IsValidMove(ZLNKOBJ*, const float*, const float*) const;
    virtual void FrameUpdate();
    bool CheckAndHandleCollision(SActorPosInfo&, SActorPosInfo&);

    SActorPosInfo* m_actors;
    int* m_indices;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_ActorCollision_ClassInfo(
    "ZLIST_ActorCollision", sizeof(CActorCollision), 0, "ActorCollision", "ZLIST",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CActorCollision>::AllocOne);

CActorCollision::CActorCollision()
{
    m_actors = 0;
    m_indices = 0;
}

CActorCollision::~CActorCollision()
{
    delete[] m_actors;
    delete[] m_indices;
}

bool CActorCollision::Save(ZSaveGame* game)
{
    return ZEventBase::Save(game);
}

bool CActorCollision::Load(ZLoadGame* game)
{
    return ZEventBase::Load(game);
}

void CActorCollision::Load2()
{
    InitArrays();
}

void CActorCollision::Init(ZLIST*, DBREAD&)
{
}

void CActorCollision::Init2()
{
    InitArrays();
}

void CActorCollision::InitArrays()
{
    m_actors = new SActorPosInfo[m_geom->m_refs->Count()];
    m_indices = new int[m_geom->m_refs->Count()];
}

void CActorCollision::End()
{
}

bool CActorCollision::IsValidMove(ZLNKOBJ*, const float* from, const float* to) const
{
    if (vdist2(from, to) < 400.0f)
        return true;
    return false;
}

int __cdecl CompareXPos(const void* a, const void* b)
{
    if (static_cast<const float*>(a)[0] - static_cast<const float*>(b)[0] > 0.0f)
        return 1;
    return -1;
}

void CActorCollision::FrameUpdate()
{
    int count = 0;
    REFTAB* list = m_geom->m_refs;
    if (list)
    {
        RefRun iter;
        list->RunInitNxtRef(&iter);
        for (unsigned int ref = m_geom->m_refs->RunNxtRef(&iter); iter._RunPtr;
             ref = m_geom->m_refs->RunNxtRef(&iter))
        {
            ZActor* actor = (ZActor*)g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (actor && actor->IsDerivedFrom(ZActor::TypeID) && !actor->IsDead() &&
                !actor->GetCutSequence() && (actor->m_pBaseGeom->Control() & BaseGeomControl::InDrawSet))
            {
                SActorPosInfo& info = m_actors[count++];
                info.actor = actor;
                info.moved = false;
                vset(info.position, 0.0f, 0.0f, 0.0f);
                float matrix[9];
                actor->GetRootTM(matrix, info.position);
            }
        }
    }

    qsort(m_actors, count, sizeof(SActorPosInfo), CompareXPos);
    // Queue both members of each colliding pair. A queued actor is
    // excluded from scans until its changed X position has been sorted.
    int top = 0;
    for (int i = 0; i < count; ++i)
    {
        SActorPosInfo& current = m_actors[i];
        if (current.moved)
            continue;
        float limit = current.position[0] + 50.0f;
        for (int j = i + 1; j < count; ++j)
        {
            SActorPosInfo& next = m_actors[j];
            if (next.moved)
                continue;
            if (next.position[0] > limit)
                break;
            if (CheckAndHandleCollision(current, next))
            {
                m_indices[top++] = i;
                m_indices[top++] = j;
                break;
            }
        }
    }

    int pass = 0;
    while (top)
    {
        // Windows permits passes 0 through 12 inclusive.
        if (pass++ > 12)
            break;
        int idx = m_indices[--top];
        float x = m_actors[idx].position[0];
        for (i = idx + 1; i < count; ++i)
        {
            SActorPosInfo& right = m_actors[i];
            if (right.moved)
                continue;
            if (right.position[0] >= x)
                break;
            SActorPosInfo swapRight = right;
            right = m_actors[idx];
            m_actors[idx] = swapRight;
            idx = i;
        }
        for (i = idx - 1; i >= 0; --i)
        {
            SActorPosInfo& left = m_actors[i];
            if (left.moved)
                continue;
            if (left.position[0] <= x)
                break;
            SActorPosInfo swapLeft = left;
            left = m_actors[idx];
            m_actors[idx] = swapLeft;
            idx = i;
        }

        bool hit = false;
        float boundary = x + 50.0f;
        m_actors[idx].moved = false;
        for (i = idx + 1; i < count; ++i)
        {
            SActorPosInfo& a = m_actors[idx];
            SActorPosInfo& b = m_actors[i];
            if (b.moved)
                continue;
            if (b.position[0] >= boundary)
                break;
            if (CheckAndHandleCollision(a, b))
            {
                m_indices[top++] = idx;
                m_indices[top++] = i;
                hit = true;
                break;
            }
        }
        if (hit)
            continue;
        boundary = x - 50.0f;
        for (i = idx - 1; i >= 0; --i)
        {
            SActorPosInfo& c = m_actors[idx];
            SActorPosInfo& d = m_actors[i];
            if (d.moved)
                continue;
            if (d.position[0] <= boundary)
                break;
            if (CheckAndHandleCollision(c, d))
            {
                m_indices[top++] = idx;
                m_indices[top++] = i;
                break;
            }
        }
    }
}

bool CActorCollision::CheckAndHandleCollision(SActorPosInfo& first, SActorPosInfo& second)
{
    float delta[3];
    vsub(delta, second.position, first.position);
    if (fast_fabs(delta[1]) > 200.0f)
        return false;
    delta[1] = 0.0f;
    // The Windows threshold is the rounded value of 49.9 squared.
    if (vlen2(delta) > 2490.01f)
        return false;

    float center[3];
    vpul(center, first.position, second.position, 0.5f);
    ZActor* actors[2] = {first.actor, second.actor};
    SActorPosInfo* infos[2] = {&first, &second};
    for (int i = 0; i < 2; ++i)
    {
        ZActor* actor = actors[i];
        float matrix[9], position[3], direction[3];
        actor->GetRootTM(matrix, position);
        vsub(direction, position, center);
        direction[1] = 0.0f;
        if (vlen2(direction) == 0.0f)
        {
            vset(direction,
                 g_pSysInterface->FRand1("Z:\\code\\engine\\eventsbase\\actorcollision.cpp", 275),
                 0.0f,
                 g_pSysInterface->FRand1("Z:\\code\\engine\\eventsbase\\actorcollision.cpp", 275));
            if (vlen2(direction) == 0.0f)
                vset(direction, 1.0f, 0.0f, 0.0f);
        }

        float distance = vnorm(direction);
        if (distance > 25.0f)
            continue;
        float push = 25.0f - distance;
        float moved[3], forward[3];
        vaddscalar(moved, position, direction, push);
        vcpy(forward, matrix);
        if (vdot(forward, direction) > 0.0f)
        {
            float cross[3];
            vcross(cross, direction, forward);
            if (cross[1] > 0.0f)
                vaddscalar(moved, matrix + 6, -push * 0.3);
            else
                vaddscalar(moved, matrix + 6, push * 0.3);
        }
        actor->SetRootTM(matrix, moved);
        vcpy(infos[i]->position, moved);
    }
    first.moved = true;
    second.moved = true;
    return true;
}
