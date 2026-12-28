#ifndef REH2_ROTATE_H
#define REH2_ROTATE_H

#include <stdlib.h>

// Provisional Windows helper. VC6 emits the specialization at the end
// of both callers' units, following the font allocator in zttfont.obj.
template<class T>
T __fastcall RotateLeft(T value, unsigned int count)
{
    return _rotl(value, count & 31);
}

#endif
