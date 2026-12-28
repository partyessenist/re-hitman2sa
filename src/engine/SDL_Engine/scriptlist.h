#ifndef REH2_SCRIPTLIST_H
#define REH2_SCRIPTLIST_H

#include "engine/zstl/list"

namespace SDL
{
    // Provisional wrapper. Only the sentinel at offset zero is established.
    template<class T> class List : public zstd::list<T, zstd::member_glacier_allocator> {};
}

#endif
