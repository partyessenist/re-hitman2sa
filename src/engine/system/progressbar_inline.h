#ifndef REH2_PROGRESSBAR_INLINE_H
#define REH2_PROGRESSBAR_INLINE_H

#include "engine/system/sysinterface.h"

// Provisional helper for the shared menu, mission and startup rectangle.
inline void SetDefaultProgressBarRect()
{
    g_pSysInterface->SetProgressBarRect(0.1f, 0.221f, 0.8f, 0.004f);
}

#endif
