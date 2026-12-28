#ifndef REH2_ZSTL_UNINITIALIZED_H
#define REH2_ZSTL_UNINITIALIZED_H

#include "engine/zstl/zstl_stl_algobase.h"
#include "engine/zstl/zstl_stl_construct.h"

namespace zstd
{
    template<class Iterator, class Output>
    Output __fastcall __uninitialized_copy_aux(Iterator first, Iterator last, Output dest, __false_type)
    {
        Output current = dest;
        for (; first != last; ++first, ++current)
            construct(current, *first);
        return current;
    }

    // The recovered vector instantiations contain pointers, including
    // PState and NativeMethodData_t at SLUS 0x171620 and 0x2045e0.
    template<class Iterator, class Output>
    Output** uninitialized_copy(Iterator first, Iterator last, Output** dest)
    {
        return __uninitialized_copy_aux(first, last, dest, __false_type());
    }

    // The true-tag character copy at SLUS 0x358590 calls __copy.
    // The VC6 inlining depth exposes copy directly for this overload.
    template<class Iterator> char* uninitialized_copy(Iterator first, Iterator last, char* dest)
    {
        return copy(first, last, dest);
    }

    template<class Iterator, class Size, class Value>
    Iterator __fastcall __uninitialized_fill_n_aux(Iterator first, Size n, const Value& value, __false_type)
    {
        Iterator dest = first;
        for (; n > 0; --n, ++dest)
            construct(dest, value);
        return dest;
    }

    template<class Iterator, class Size, class Value>
    Iterator uninitialized_fill_n(Iterator first, Size n, const Value& value)
    {
        return __uninitialized_fill_n_aux(first, n, value, __false_type());
    }
}

#endif
