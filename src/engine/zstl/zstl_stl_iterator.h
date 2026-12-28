#ifndef REH2_ZSTL_STL_ITERATOR_H
#define REH2_ZSTL_STL_ITERATOR_H

namespace zstd
{
    template<class Iterator, class T, class Reference, class Distance>
    class reverse_iterator
    {
    public:
        typedef T value_type;
        typedef Reference reference;
        typedef Distance difference_type;

        explicit reverse_iterator(Iterator it) : current(it) {}
        Iterator base() const { return current; }
        Reference operator*() const
        {
            Iterator it = current;
            return *--it;
        }
        reverse_iterator& operator++() { --current; return *this; }
        bool operator!=(const reverse_iterator& other) const { return current != other.current; }

    private:
        Iterator current;
    };
}

#endif
