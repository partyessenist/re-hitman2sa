#ifndef REH2_ZHITMAN2ACTIONS_INLINE_H
#define REH2_ZHITMAN2ACTIONS_INLINE_H

#include "zhitman2actions.h"
#include "zhitman2_inline.h"
#include "damage.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

inline ZHitmanActionChargeHitPunch::ZHitmanActionChargeHitPunch(unsigned int id, ZHITMAN2* owner,
    AnimHeader* tighten, AnimHeader* swing, AnimHeader* miss)
    : ZHitmanActionChargeHit(id, owner, tighten, swing, miss)
{
}

inline float ZHitmanActionChargeHitPunch::CalcImpactFrame() const
{
    m_owner->m_punching = true;
    return m_impactFraction * 2.0f + 4.0f;
}

inline void ZHitmanActionChargeHitPunch::GetHitFromToSize(float* from, float* to, float* size) const
{
    vset(from, -5.0f, 150.0f, -25.0f);
    vset(to, 0.0f, 140.0f, -90.0f);
    *size = 30.0f;
}

inline int ZHitmanActionChargeHitPunch::GetDamageType() const
{
    return ZHM2Damage::Punch;
}

inline void ZHitmanActionChargeHitPunch::OnReleaseChargeHit() const
{
    m_owner->m_lastPunch = g_pSysInterface->m_frameTime;
}

inline AnimHeader* ZHitmanActionChargeHitPunch::GetChargeHitAnim()
{
    return m_owner->GetChargeHitPunchAnim();
}

inline AnimHeader* ZHitmanActionChargeHitPunch::GetChargeHitMiss()
{
    return m_owner->GetChargeHitPunchAnim();
}

#endif
