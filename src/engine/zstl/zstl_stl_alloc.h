#ifndef REH2_ZSTL_STL_ALLOC_H
#define REH2_ZSTL_STL_ALLOC_H

#include "engine/zstdlib/zstl_glacierallocator.h"

namespace zstd
{
    template<class T, class Allocator> class member_alloc : protected Allocator
    {
    public:
        T* allocate(unsigned int count);
        void deallocate(T* data, unsigned int count);
    };

    template<class T, class Allocator>
    T* member_alloc<T, Allocator>::allocate(unsigned int count)
    {
        if (count == 0)
            return 0;
        return static_cast<T*>(Allocator::allocate(count * sizeof(T)));
    }

#ifndef REH2_PPO_LOADER
    template<class T, class Allocator>
    void member_alloc<T, Allocator>::deallocate(T* data, unsigned int count)
    {
        if (count)
            Allocator::deallocate(data, count * sizeof(T));
    }
#endif
}

#endif
