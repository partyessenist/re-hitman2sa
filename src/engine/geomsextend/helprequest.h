#ifndef REH2_HELPREQUEST_H
#define REH2_HELPREQUEST_H

#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/zmath_types.h"

// Shared HelpRequest payload. The event translator consumes the same seven words.
struct HelpRequest
{
    V3 position;
    int type;
    REF target;
    const char* name;
    REF source;

    // The controller and both broadcasts start with cleared points.
    static void GetEndpoints(float* from, float* to, const ZGEOM* source, const ZGEOM* recipient)
    {
        source->GetRootPoint(from);
        from[1] += 170.0f;
        recipient->GetRootPoint(to);
        to[1] += 170.0f;
    }
};

#endif
