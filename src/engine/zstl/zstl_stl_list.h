#ifndef REH2_ZSTL_STL_LIST
#define REH2_ZSTL_STL_LIST

#include "engine/zstdlib/zstl_glacierallocator.h"
#include <new>
#include "engine/zstl/zstl_stl_construct.h"

namespace zstd
{
    template<class T> struct _List_node
    {
        _List_node* next;
        _List_node* prev;
        T data;
    };

    template<class T, class Ref, class Ptr> struct _List_iterator
    {
        _List_node<T>* node;

        _List_iterator(_List_node<T>* p) : node(p) {}
        _List_iterator(const _List_iterator& other) : node(other.node) {}
        Ref operator*() const { return node->data; }
        _List_iterator& operator++() { node = node->next; return *this; }
        bool operator!=(const _List_iterator& it) const { return node != it.node; }
    };

    template<class T, class Allocator> class list : protected Allocator
    {
    public:
        typedef _List_iterator<T, T&, T*> iterator;

        iterator begin() { return head->next; }
        iterator end() { return head; }
        void push_front(const T& value);

        iterator insert(iterator pos, const T& value);

    private:
        _List_node<T>* _M_create_node(const T& value)
        {
            _List_node<T>* node = static_cast<_List_node<T>*>(allocate(sizeof(_List_node<T>)));
            construct(&node->data, value);
            return node;
        }

        _List_node<T>* head;
    };

#ifndef REH2_PPO_LOADER
    template<class T, class Allocator>
    typename list<T, Allocator>::iterator list<T, Allocator>::insert(iterator pos, const T& value)
    {
        _List_node<T>* node = _M_create_node(value);
        node->next = pos.node;
        node->prev = pos.node->prev;
        pos.node->prev->next = node;
        pos.node->prev = node;
        return node;
    }
#endif

    template<class T, class Allocator> void list<T, Allocator>::push_front(const T& value)
    {
        insert(begin(), value);
    }
}

#endif
