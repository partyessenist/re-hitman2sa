#ifndef REH2_ZSTL_STL_MAP
#define REH2_ZSTL_STL_MAP

#include "engine/zstl/zstl_stl_tree.h"

#pragma pack(push, 1)
namespace zstd
{
    template<class Key, class T, class Compare = less<Key>, class Allocator = member_glacier_allocator>
    class map
    {
        typedef pair<const Key, T> Value;
        typedef _Rb_tree<Key, Value, _Select1st<Value>, Compare, Allocator> Tree;
        Tree tree;
    public:
        typedef typename Tree::iterator iterator;

        map() : tree(Compare(), Allocator()) {}
        void erase(iterator i) { tree.erase(i); }
        iterator insert(iterator hint, const Value& value) { return tree.insert_unique(hint, value); }
        T& operator[](const Key& key)
        {
            iterator i = lower_bound(key);
            if (i == tree.end() || Compare()(key, i->first))
                i = insert(i, Value(key, T()));
            return i->second;
        }

        void clear() { tree.clear(); }
        unsigned int size() const { return tree.size(); }
        iterator begin() { return tree.begin(); }
        iterator end() { return tree.end(); }
        iterator lower_bound(const Key& key) { return tree.lower_bound(key); }
        pair<iterator, bool> insert(const Value& value) { return tree.insert_unique(value); }
        iterator find(const Key& key) { return tree.find(key); }
    };
}

#pragma pack(pop)

#endif
