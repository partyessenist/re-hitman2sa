#ifndef REH2_RANDOMVECTOR_INLINE_H
#define REH2_RANDOMVECTOR_INLINE_H

#include "engine/system/sysinterface.h"

// Both callers store each component before sampling the next one.
static inline void RandomComponents(float* values, char* file, int line)
{
    values[0] = g_pSysInterface->FRand1(file, line);
    values[1] = g_pSysInterface->FRand1(file, line);
    values[2] = g_pSysInterface->FRand1(file, line);
}

#endif
