#ifndef REH2_ZSTL_STL_VECTOR
#define REH2_ZSTL_STL_VECTOR

#include "engine/zstl/zstl_stl_algobase.h"
#include "engine/zstl/zstl_stl_alloc.h"
#include "engine/zstl/zstl_stl_uninitialized.h"

namespace zstd
{
    template<class T, class Allocator> class _Vector_base : protected member_alloc<T, Allocator>
    {
    protected:
        T* _M_allocate(unsigned int count) { return allocate(count); }
        _Vector_base(const Allocator&) : start(0), finish(0), endOfStorage(0) {}
        _Vector_base(unsigned int n, const Allocator&) : start(0), finish(0), endOfStorage(0)
        {
            start = allocate(n);
            finish = start;
            endOfStorage = start + n;
        }
        ~_Vector_base() { deallocate(start, endOfStorage - start); }

        T* start;
        T* finish;
        T* endOfStorage;
    };

    // Pointer vectors shared by the script method list and actor state queues.
    template<class T, class Allocator = member_glacier_allocator>
    class vector : protected _Vector_base<T, Allocator>
    {
    public:
        vector() : _Vector_base<T, Allocator>(Allocator()) {}
        vector(const vector& source) : _Vector_base<T, Allocator>(source.size(), Allocator())
        {
            finish = uninitialized_copy(source.begin(), source.end(), start);
        }
        ~vector() { destroy(start, finish); }
        T* begin() const { return start; }
        T* end() const { return finish; }
        unsigned int size() const { return end() - begin(); }
        T& operator[](unsigned int i) { return start[i]; }

        void resize(unsigned int count) { resize(count, T()); }
        void resize(unsigned int count, const T& value)
        {
            if (count < size())
                erase(begin() + count, end());
            else
                _M_fill_insert(end(), count - size(), value);
        }

        void reserve(unsigned int count)
        {
            if (count > endOfStorage - start)
            {
                unsigned int old = size();
                T* buffer = _M_allocate_and_copy(count, start, finish);
                destroy(start, finish);
                T* first = start;
                unsigned int capacity = endOfStorage - first;
                deallocate(first, capacity);
                start = buffer;
                finish = buffer + old;
                endOfStorage = buffer + count;
            }
        }

        void push_back(const T& value)
        {
            if (finish != endOfStorage)
            {
                construct(finish, value);
                ++finish;
            }
            else
                _M_insert_aux(finish, value);
        }

        void pop_back()
        {
            --finish;
            _Destroy(finish);
        }

        T* erase(T* pos)
        {
            if (pos + 1 != finish)
                zstd::__copy(pos + 1, finish, pos, random_access_iterator_tag(), (int*)0);
            --finish;
            _Destroy(finish);
            return pos;
        }

        T* erase(T* first, T* last)
        {
            T* dest = zstd::copy(last, finish, first);
            destroy(dest, finish);
            finish -= last - first;
            return first;
        }
        void clear() { erase(begin(), end()); }

    private:
        T* _M_allocate_and_copy(unsigned int count, const T* first, const T* last)
        {
            T* result = allocate(count);
            uninitialized_copy(first, last, result);
            return result;
        }

        void _M_fill_insert(T* pos, unsigned int count, const T& value)
        {
            if (count != 0)
            {
                if (static_cast<unsigned int>(endOfStorage - finish) >= count)
                {
                    T copy = value;
                    const unsigned int after = finish - pos;
                    T* oldFinish = finish;
                    if (after > count)
                    {
                        uninitialized_copy(finish - count, finish, finish);
                        finish += count;
                        zstd::__copy_backward(pos, oldFinish - count, oldFinish,
                                              random_access_iterator_tag(), (int*)0);
                        zstd::fill(pos, pos + count, copy);
                    }
                    else
                    {
                        uninitialized_fill_n(finish, count - after, copy);
                        finish += count - after;
                        uninitialized_copy(pos, oldFinish, finish);
                        finish += after;
                        zstd::fill(pos, oldFinish, copy);
                    }
                }
                else
                {
                    const unsigned int old = size();
                    const unsigned int capacity = old + (zstd::max)(old, count);
                    T* buffer = allocate(capacity);
                    T* dest = uninitialized_copy(start, pos, buffer);
                    dest = uninitialized_fill_n(dest, count, value);
                    dest = uninitialized_copy(pos, finish, dest);
                    destroy(start, finish);
                    deallocate(start, endOfStorage - start);
                    start = buffer;
                    finish = dest;
                    endOfStorage = buffer + capacity;
                }
            }
        }

        void _M_insert_aux(T* pos, const T& value)
        {
            if (finish != endOfStorage)
            {
                construct(finish, *(finish - 1));
                ++finish;
                T tmp = value;
                zstd::__copy_backward(pos, finish - 2, finish - 1,
                                      random_access_iterator_tag(), (int*)0);
                *pos = tmp;
            }
            else
            {
                const unsigned int old = size();
                const unsigned int count = old ? old * 2 : 1;
                T* buffer = _M_allocate(count);
                T* dest = uninitialized_copy(start, pos, buffer);
                construct(dest, value);
                ++dest;
                dest = uninitialized_copy(pos, finish, dest);
                destroy(begin(), end());
                T* first = begin();
                unsigned int capacity = endOfStorage - first;
                deallocate(first, capacity);
                start = buffer;
                finish = dest;
                endOfStorage = buffer + count;
            }
        }
    };
}

#endif
