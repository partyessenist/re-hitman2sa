#ifndef REH2_ZBASEGEOM_COMMAND_H
#define REH2_ZBASEGEOM_COMMAND_H

#include "zbasegeom.h"
#include "engine/geomsbase/zgeom.h"

inline void ZBaseGeom::SendCommand(unsigned short command, void* data, ZGEOM* sender)
{
    if (ZGEOM* target = m_pExtraGeom)
        target->SendCommand(command, data, sender);
}

inline void ZBaseGeom::SendCommandRecursive(unsigned short command, void* data, ZGEOM* sender)
{
    if (ZGEOM* target = m_pExtraGeom)
        target->SendCommandRecursive(command, data, sender);
}

#endif
