#ifndef REH2_ZHITMAN2_INLINE_H
#define REH2_ZHITMAN2_INLINE_H

#include "hitman2/characters/zhitman2.h"

inline ZItemWeapon* ZHITMAN2::GetDualWeapon() const
{
    return m_dualWeapon;
}

// Shared inlined store pair. The helper name and boundary are inferred.
inline void ZHITMAN2::InvalidateAmmoCount()
{
    m_spareAmmoDirty = true;
    m_spareRounds = 0;
}

// SLUS 0x15cf40. The earlier Windows PunchAttack contains only the
// cycling selector. Retail still serializes its counter.
inline AnimHeader* ZHITMAN2::GetChargeHitPunchAnim()
{
    if ((m_hm2Movement & HM2Crouch) || (m_flags & MoveRun))
        return m_UbPunchFistA;
    return m_punchSequence++ % 5 ? m_PunchFist : m_PunchFistDeep;
}

#endif
