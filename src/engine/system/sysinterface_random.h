#ifndef REH2_SYSINTERFACE_RANDOM_H
#define REH2_SYSINTERFACE_RANDOM_H

#include "engine/system/sysinterface.h"

// Both FRand contributions dispatch Rand through the receiver's table.
static inline float RandFraction(ZSysInterface* system, char* file, int line)
{
    return system->Rand(file, line) * (1.0f / 32767.0f);
}

#endif
