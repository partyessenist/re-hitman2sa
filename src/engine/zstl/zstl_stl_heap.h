#ifndef REH2_ZSTL_STL_HEAP_H
#define REH2_ZSTL_STL_HEAP_H

namespace zstd
{
    template<class Iterator, class Distance, class T, class Compare>
    inline void __push_heap(Iterator first, Distance hole, Distance top, T value, Compare comp)
    {
        Distance parent = (hole - 1) / 2;
        while (hole > top && comp(first[parent], value))
        {
            first[hole] = first[parent];
            hole = parent;
            parent = (hole - 1) / 2;
        }
        first[hole] = value;
    }

    template<class Iterator, class Compare>
    inline void __fastcall push_heap(Iterator first, Iterator last, Compare comp)
    {
        __push_heap(first, int(last - first - 1), 0, *(last - 1), comp);
    }

    template<class Iterator, class Distance, class T, class Compare>
    inline void __adjust_heap(Iterator first, Distance hole, Distance length, T value, Compare comp)
    {
        Distance top = hole;
        Distance child = 2 * hole + 2;
        while (child < length)
        {
            if (comp(first[child], first[child - 1]))
                --child;
            first[hole] = first[child];
            hole = child;
            child = 2 * child + 2;
        }
        if (child == length)
        {
            first[hole] = first[child - 1];
            hole = child - 1;
        }
        __push_heap(first, hole, top, value, comp);
    }

    template<class Iterator, class T, class Compare>
    inline void __pop_heap(Iterator first, Iterator last, Iterator result, T value, Compare comp)
    {
        *result = *first;
        __adjust_heap(first, 0, last - first, value, comp);
    }

    template<class Iterator, class T, class Compare>
    inline void __pop_heap_aux(Iterator first, Iterator last, T*, Compare comp)
    {
        __pop_heap(first, last - 1, last - 1, *(last - 1), comp);
    }

    template<class Iterator, class Compare>
    inline void pop_heap(Iterator first, Iterator last, Compare comp)
    {
        __pop_heap_aux(first, last, first, comp);
    }
}

#endif
