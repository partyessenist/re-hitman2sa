#ifndef REH2_ZGATE_INLINE_H
#define REH2_ZGATE_INLINE_H

#include "zgate.h"

// The pathfinder re-reads the quad array after each virtual call.
// Keep the four destinations as expressions.
#define REH2_GATE_ROOT_POINTS(gate, points) \
    do { \
        (gate)->GetRootPoint((points)[0]); \
        (gate)->GetRootPoint((points)[1]); \
        (gate)->GetRootPoint((points)[2]); \
        (gate)->GetRootPoint((points)[3]); \
    } while (0)

// The sound graph calls GetVertices separately for each corner.
// The pathfinder and gate linker pass a previously queried pointer.
#define REH2_COPY_ROOT_GATE_QUAD(gate, points, source) \
    do { \
        vcpy((points)[0], (source)); \
        vcpy((points)[1], (source) + 3); \
        vcpy((points)[2], (source) + 6); \
        vcpy((points)[3], (source) + 9); \
        REH2_GATE_ROOT_POINTS(gate, points); \
    } while (0)

#endif
