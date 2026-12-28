#ifndef REH2_ZSTL_STL_ALGOBASE_H
#define REH2_ZSTL_STL_ALGOBASE_H

#include "zstl_stl_iterator_base.h"

namespace zstd
{
    template<class T> inline void swap(T& x, T& y)
    {
        T saved = x;
        x = y;
        y = saved;
    }

    template<class T> inline const T& (__fastcall min)(const T& a, const T& b)
    {
#ifdef REH2_STRING_INLINE_COMPARE
        // Only the first signed-length minimum remains a call in initStackData.
        const bool less = b < a;
        if (less)
            return b;
        return a;
#else
        return b < a ? b : a;
#endif
    }

    template<class T> inline const T& (max)(const T& a, const T& b)
    {
        return a < b ? b : a;
    }

    template<class Iterator, class Output, class Distance>
    Output __fastcall __copy_backward(Iterator first, Iterator last, Output result,
                                      random_access_iterator_tag, Distance*)
    {
        for (Distance n = last - first; n > 0; --n)
            *--result = *--last;
        return result;
    }

    template<class Iterator, class Value>
    void fill(Iterator first, Iterator last, const Value& value)
    {
        for (; first != last; ++first)
            *first = value;
    }

    template<class Iterator, class Output, class Distance>
    Output __fastcall __copy(Iterator first, Iterator last, Output result,
                             random_access_iterator_tag, Distance*)
    {
        for (Distance n = last - first; n > 0; --n)
        {
            *result = *first;
            ++first;
            ++result;
        }
        return result;
    }

    template<class T> inline random_access_iterator_tag iterator_category(const T*)
    {
        return random_access_iterator_tag();
    }

    template<class T> inline int* distance_type(const T*)
    {
        return 0;
    }

    template<class Iterator, class Output>
    Output __fastcall copy(Iterator first, Iterator last, Output result)
    {
#ifdef REH2_TYPE_REGISTRATION
        // At depth three VC6 must resolve the pointer tags before calling __copy.
        return __copy(first, last, result, random_access_iterator_tag(), (int*)0);
#else
        return __copy(first, last, result, iterator_category(first), distance_type(first));
#endif
    }
}

#endif
