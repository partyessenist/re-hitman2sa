#ifndef REH2_DBREAD_INLINE_H
#define REH2_DBREAD_INLINE_H

#include "dbread.h"

// An absent value leaves the cursor for the next field. The destination
// type chooses the signed or unsigned conversion for a Long tag.
template<class T>
static inline void ReadOptionalLong(DBREAD& input, T& value, T fallback)
{
    if (input.GetType() == DataTag::Long)
        value = input;
    else
        value = fallback;
}

static inline void ReadOptionalFloat(DBREAD& input, float& value, float fallback)
{
    if (input.GetType() == DataTag::Float)
        value = input;
    else
        value = fallback;
}

#endif
