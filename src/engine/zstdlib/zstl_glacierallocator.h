#ifndef REH2_ZSTL_GLACIERALLOCATOR_H
#define REH2_ZSTL_GLACIERALLOCATOR_H

// VC6 has a built-in size_t in C++.
#ifndef _MSC_VER
#include <stddef.h>
#endif

namespace zstd
{
    class member_glacier_allocator
    {
    public:
        void* allocate(size_t n);
        void deallocate(void* p, size_t n);
    };
}

#endif
