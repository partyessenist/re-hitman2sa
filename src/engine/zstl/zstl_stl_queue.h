#ifndef REH2_ZSTL_STL_QUEUE_H
#define REH2_ZSTL_STL_QUEUE_H

#include "engine/zstl/zstl_stl_heap.h"

namespace zstd
{
    // The Windows PStateQueue at +0x76e ends at the first animation pointer (+0x77b).
#pragma pack(push, 1)
    template<class T, class Sequence, class Compare>
    class priority_queue
    {
    public:
        bool empty() const { return c.begin() == c.end(); }
        const T& top() const { return *c.begin(); }

        void push(const T& value)
        {
            c.push_back(value);
            zstd::push_heap(c.begin(), c.end(), comp);
        }

        void pop()
        {
            zstd::pop_heap(c.begin(), c.end(), comp);
            c.pop_back();
        }

    protected:
        Sequence c;
        Compare comp;
    };
#pragma pack(pop)
}

#endif
