#ifndef REH2_ZSTL_STL_ALGO_H
#define REH2_ZSTL_STL_ALGO_H

#include "zstl_stl_function.h"
#include "zstl_stl_iterator_base.h"

// Search algorithms used by strings.
namespace zstd
{
    template<class Traits> struct _Eq_traits
    {
        bool operator()(const char& a, const char& b) const { return Traits::eq(a, b); }
    };

    template<class Iterator, class Set, class Predicate>
    Iterator __fastcall search(Iterator first, Iterator last, Set start, Set end, Predicate eq)
    {
        if (first == last || start == end)
            return first;
        Set next = start;
        if (++next == end)
        {
            while (first != last && !eq(*first, *start))
                ++first;
            return first;
        }
        for (; first != last; ++first)
        {
            while (first != last && !eq(*first, *start))
                ++first;
            if (first == last)
                return last;
            // Both the EE and VC6 versions test the candidate again.
            while (first != last && !eq(*first, *start))
                ++first;
            if (first == last)
                return last;
            Iterator current = first;
            Set match = next;
            if (++current == last)
                return last;
            while (eq(*current, *match))
            {
                if (++match == end)
                    return first;
                if (++current == last)
                    return last;
            }
        }
        return first;
    }

    template<class Iterator, class Set, class Predicate>
    Iterator find_first_of(Iterator first, Iterator last, Set start, Set end, Predicate eq)
    {
        for (; first != last; ++first)
            for (Set i = start; i != end; ++i)
                if (eq(*first, *i))
                    return first;
        return last;
    }

    template<class Iterator, class Set, class Predicate>
    Iterator __find_end(Iterator first, Iterator last, Set start, Set end,
                        forward_iterator_tag, forward_iterator_tag, Predicate eq)
    {
        if (start == end)
            return last;
        else
        {
            Iterator result = last;
            while (true)
            {
                Iterator current = zstd::search(first, last, start, end, eq);
                if (current == last)
                    return result;
                else
                {
                    result = current;
                    first = current;
                    ++first;
                }
            }
        }
    }

    template<class Iterator, class Set, class Predicate>
    Iterator find_end(Iterator first, Iterator last, Set start, Set end, Predicate eq)
    {
        return zstd::__find_end(first, last, start, end,
                                forward_iterator_tag(), forward_iterator_tag(), eq);
    }

    template<class Iterator, class Predicate>
    Iterator find_if(Iterator first, Iterator last, Predicate pred)
    {
        while (first != last && !pred(*first))
            ++first;
        return first;
    }

    template<class Traits> struct _Not_within_traits
    {
        _Not_within_traits(const char* a, const char* b) : first(a), last(b) {}
        bool operator()(char c) const
        {
            return zstd::find_if(first, last, binder1st<_Eq_traits<Traits> >(_Eq_traits<Traits>(), c)) == last;
        }
        const char* first;
        const char* last;
    };
}

#include "zstl_stl_algobase.h"

#endif
