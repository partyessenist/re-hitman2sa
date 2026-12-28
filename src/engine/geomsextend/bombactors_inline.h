#ifndef REH2_BOMB_ACTORS_INLINE_H
#define REH2_BOMB_ACTORS_INLINE_H

#include "engine/geomsextend/zplayer.h"
#include "engine/geomsbase/zlist_inline.h"

// The debug command activates ragdolls even when the actor still reports a state.
static inline void BombActorsAtPoint(float* point, bool checkState, char* file, int line)
{
    float origin[3], position[3];
    ZLIST* list = FindNamedList("TrackLinkObjects");
    if (list && list->m_refs)
    {
        RefRun it;
        list->m_refs->RunInitNxtRef(&it);
        for (unsigned int ref = list->m_refs->RunNxtRef(&it); it._RunPtr; ref = list->m_refs->RunNxtRef(&it))
        {
            ZActor* actor = static_cast<ZActor*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (actor->IsDerivedFrom(ZActor::TypeID) && !actor->IsDerivedFrom(ZPlayer::TypeID))
            {
                float delta[3];
                vset(position, 0.0f, 0.0f, 0.0f);
                vcpy(origin, point);
                origin[1] -= 50.0f;
                actor->GetRootPoint(position);
                vsub(delta, position, origin);
                float distance = vlen(delta);
                if (distance > 400.0f)
                    continue;
                if (distance < 20.0f)
                    distance = 20.0f;
                if (actor->GetActorState())
                {
                    char* event = "Msg_InstantDeath";
                    actor->SendCommand(actor, g_pSysInterface->m_engine->RegisterZMsg("ScriptEvent", 0,
                        file, line), &event);
                }
                if ((!checkState || !actor->GetActorState()) && actor->ActivateRagdoll(true, true, false))
                    actor->HitRagdoll(origin, delta, 360.0f / distance + 2.0f);
            }
        }
    }
}

#endif
