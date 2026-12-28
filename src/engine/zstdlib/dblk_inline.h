#ifndef REH2_DBLK_INLINE_H
#define REH2_DBLK_INLINE_H

#include "dblk.h"

// The same tag feeds both signed and unsigned DBLK::Get overloads.
// Leave the destination and cursor alone when this input is absent.
template<class T>
inline void ReadOptionalSoundRef(DBLK* block, T& sound)
{
    if (block->GetType() == DataTag::SndRef)
        block->Get(&sound, 1);
}

#endif
