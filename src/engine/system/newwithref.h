#ifndef REH2_NEW_WITH_REF_H
#define REH2_NEW_WITH_REF_H

#include "engine/system/sysmemnew.h"

// Provisional name. The caller publishes this allocation before
// constructing the object in place.
template<class T>
inline T* AllocateWithRef()
{
    return static_cast<T*>(g_pSysMem->NewWithRef(sizeof(T)));
}

#endif
