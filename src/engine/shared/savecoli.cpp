#include "engine/shared/savecoli.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

CSaveColi::CSaveColi()
{
    m_flag = false;
}

// Both streams use the native collision record, followed by the flag.
// The retail suspension no longer calls these methods.
inline bool CSaveColi::Save(ZSaveGame* game)
{
    game->Add(&m_coli, sizeof(m_coli));
    *game << m_flag;
    return true;
}

inline bool CSaveColi::Load(ZLoadGame* game)
{
    game->Get(&m_coli, sizeof(m_coli));
    *game >> m_flag;
    return true;
}

inline void CSaveColi::Load2()
{
}

bool CSaveColi::CheckCollision()
{
    // Both targets compute the line endpoints before the query.
    float start[3], end[3];
    vcpy(start, m_coli.lp);
    vadd(end, m_coli.lp, m_coli.ln);
    m_coli.t = 1.0f;
    return g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &m_coli, GT_StdObjs, GeomCollision::Background | GeomCollision::Coli3, GeomType::StdObj, true, false);
}
