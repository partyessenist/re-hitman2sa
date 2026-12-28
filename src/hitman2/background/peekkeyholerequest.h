#ifndef REH2_PEEKKEYHOLEREQUEST_H
#define REH2_PEEKKEYHOLEREQUEST_H

#include "engine/ref.h"
#include "engine/zstdlib/zmath_types.h"
#include <stddef.h>

struct SPeekKeyHoleRequest
{
    REF viewerRef;  // Zero queries availability without computing a transform.
    REF doorRef;
    V3 position;
    M33 matrix;
    bool unavailable;
};

#endif
