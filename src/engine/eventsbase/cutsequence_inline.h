#ifndef REH2_CUTSEQUENCE_INLINE_H
#define REH2_CUTSEQUENCE_INLINE_H

#include "engine/enginedata/scenegeom_inline.h"
#include "engine/system/actions.h"

static inline void SetCutSequenceActionOwnership(bool exclusive)
{
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("DropCutSequence", exclusive);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("DropCutSequence2", exclusive);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("DropCutSequence3", exclusive);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("OverrideMap", exclusive);
}

static inline void AdjustHitmanDisabled(int delta)
{
    int disabled = ReadSceneCom("HitmanDisabled");
    disabled += delta;
    g_pSysInterface->m_engine->GetSceneCom()->SetVal("HitmanDisabled", disabled, CCOM_TYPE_INT32);
}

#endif
