#ifndef REH2_ZPARTICLE_INLINE_H
#define REH2_ZPARTICLE_INLINE_H

#include "zparticle.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"

// Provisional helper names. The controller reference and the zero-based
// template index are separate outputs of ZParticleTemplate::GetController.
static inline ZParticleController* ParticleController(const REF& ref)
{
    return static_cast<ZParticleController*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

#endif
