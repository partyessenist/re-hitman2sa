#ifndef REH2_ZSTL_STL_ITERATOR_BASE_H
#define REH2_ZSTL_STL_ITERATOR_BASE_H

namespace zstd
{
    struct forward_iterator_tag {};
    struct random_access_iterator_tag {};

    // The observed random-access specialization uses a character pointer.
    template<class T, class Distance>
    inline void advance(T*& it, Distance count)
    {
        it += count;
    }
}

#endif
