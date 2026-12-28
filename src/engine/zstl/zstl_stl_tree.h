#ifndef REH2_ZSTL_TREE_H
#define REH2_ZSTL_TREE_H

#include "engine/zstl/zstl_stl_algobase.h"
#include "engine/zstl/zstl_stl_alloc.h"
#include "engine/zstl/zstl_stl_construct.h"
#include "engine/zstl/zstl_stl_pair.h"

#pragma pack(push, 1)
namespace zstd
{
    template<class Key> struct less
    {
        __forceinline bool operator()(const Key& a, const Key& b) const { return a < b; }
    };

    // VC6 packs three pointers immediately after the color.
    struct _Rb_tree_node_base
    {
        // Black is true and the header is red.
        bool color;
        _Rb_tree_node_base* parent;
        _Rb_tree_node_base* left;
        _Rb_tree_node_base* right;
    };

    template<class Value> struct _Rb_tree_node : _Rb_tree_node_base
    {
        Value value;
    };

    inline void __fastcall _Rb_tree_rotate_left(_Rb_tree_node_base* node, _Rb_tree_node_base*& root)
    {
        _Rb_tree_node_base* pivot = node->right;
        node->right = pivot->left;
        if (pivot->left)
            pivot->left->parent = node;
        pivot->parent = node->parent;
        if (node == root)
            root = pivot;
        else if (node == node->parent->left)
            node->parent->left = pivot;
        else
            node->parent->right = pivot;
        pivot->left = node;
        node->parent = pivot;
    }

    inline void __fastcall _Rb_tree_rotate_right(_Rb_tree_node_base* node, _Rb_tree_node_base*& root)
    {
        _Rb_tree_node_base* pivot = node->left;
        node->left = pivot->right;
        if (pivot->right)
            pivot->right->parent = node;
        pivot->parent = node->parent;
        if (node == root)
            root = pivot;
        else if (node == node->parent->right)
            node->parent->right = pivot;
        else
            node->parent->left = pivot;
        pivot->right = node;
        node->parent = pivot;
    }

    inline void __fastcall _Rb_tree_rebalance(_Rb_tree_node_base* node, _Rb_tree_node_base*& root)
    {
        node->color = false;
        while (node != root && !node->parent->color)
        {
            if (node->parent == node->parent->parent->left)
            {
                _Rb_tree_node_base* uncle = node->parent->parent->right;
                if (uncle && !uncle->color)
                {
                    node->parent->color = true;
                    uncle->color = true;
                    node->parent->parent->color = false;
                    node = node->parent->parent;
                }
                else
                {
                    if (node == node->parent->right)
                    {
                        node = node->parent;
                        _Rb_tree_rotate_left(node, root);
                    }
                    node->parent->color = true;
                    node->parent->parent->color = false;
                    _Rb_tree_rotate_right(node->parent->parent, root);
                }
            }
            else
            {
                _Rb_tree_node_base* uncle = node->parent->parent->left;
                if (uncle && !uncle->color)
                {
                    node->parent->color = true;
                    uncle->color = true;
                    node->parent->parent->color = false;
                    node = node->parent->parent;
                }
                else
                {
                    if (node == node->parent->left)
                    {
                        node = node->parent;
                        _Rb_tree_rotate_right(node, root);
                    }
                    node->parent->color = true;
                    node->parent->parent->color = false;
                    _Rb_tree_rotate_left(node->parent->parent, root);
                }
            }
        }
        root->color = true;
    }

    inline _Rb_tree_node_base* __fastcall _Rb_tree_rebalance_for_erase(
        _Rb_tree_node_base* target, _Rb_tree_node_base*& root,
        _Rb_tree_node_base*& leftmost, _Rb_tree_node_base*& rightmost)
    {
        _Rb_tree_node_base* removed = target;
        _Rb_tree_node_base* child;
        _Rb_tree_node_base* parent;

        if (!removed->left)
            child = removed->right;
        else if (!removed->right)
            child = removed->left;
        else
        {
            removed = removed->right;
            while (removed->left)
                removed = removed->left;
            child = removed->right;
        }

        if (removed != target)
        {
            // Relink the successor so iterators to it remain valid.
            target->left->parent = removed;
            removed->left = target->left;
            if (removed != target->right)
            {
                parent = removed->parent;
                if (child)
                    child->parent = removed->parent;
                removed->parent->left = child;
                removed->right = target->right;
                target->right->parent = removed;
            }
            else
                parent = removed;
            if (root == target)
                root = removed;
            else if (target->parent->left == target)
                target->parent->left = removed;
            else
                target->parent->right = removed;
            removed->parent = target->parent;
            swap(removed->color, target->color);
            removed = target;
        }
        else
        {
            parent = removed->parent;
            if (child)
                child->parent = removed->parent;
            if (root == target)
                root = child;
            else if (target->parent->left == target)
                target->parent->left = child;
            else
                target->parent->right = child;
            if (leftmost == target)
            {
                if (!target->right)
                    leftmost = target->parent;
                else
                {
                    _Rb_tree_node_base* first = child;
                    while (first->left)
                        first = first->left;
                    leftmost = first;
                }
            }
            if (rightmost == target)
            {
                if (!target->left)
                    rightmost = target->parent;
                else
                {
                    _Rb_tree_node_base* last = child;
                    while (last->right)
                        last = last->right;
                    rightmost = last;
                }
            }
        }

        if (removed->color != false)
        {
            while (child != root && (!child || child->color == true))
            {
                if (child == parent->left)
                {
                    _Rb_tree_node_base* sibling = parent->right;
                    if (sibling->color == false)
                    {
                        sibling->color = true;
                        parent->color = false;
                        _Rb_tree_rotate_left(parent, root);
                        sibling = parent->right;
                    }
                    if ((!sibling->left || sibling->left->color == true) &&
                        (!sibling->right || sibling->right->color == true))
                    {
                        sibling->color = false;
                        child = parent;
                        parent = parent->parent;
                    }
                    else
                    {
                        if (!sibling->right || sibling->right->color == true)
                        {
                            if (sibling->left)
                                sibling->left->color = true;
                            sibling->color = false;
                            _Rb_tree_rotate_right(sibling, root);
                            sibling = parent->right;
                        }
                        sibling->color = parent->color;
                        parent->color = true;
                        if (sibling->right)
                            sibling->right->color = true;
                        _Rb_tree_rotate_left(parent, root);
                        break;
                    }
                }
                else
                {
                    _Rb_tree_node_base* sibling = parent->left;
                    if (sibling->color == false)
                    {
                        sibling->color = true;
                        parent->color = false;
                        _Rb_tree_rotate_right(parent, root);
                        sibling = parent->left;
                    }
                    if ((!sibling->right || sibling->right->color == true) &&
                        (!sibling->left || sibling->left->color == true))
                    {
                        sibling->color = false;
                        child = parent;
                        parent = parent->parent;
                    }
                    else
                    {
                        if (!sibling->left || sibling->left->color == true)
                        {
                            if (sibling->right)
                                sibling->right->color = true;
                            sibling->color = false;
                            _Rb_tree_rotate_left(sibling, root);
                            sibling = parent->left;
                        }
                        sibling->color = parent->color;
                        parent->color = true;
                        if (sibling->left)
                            sibling->left->color = true;
                        _Rb_tree_rotate_right(parent, root);
                        break;
                    }
                }
            }
            if (child)
                child->color = true;
        }
        return removed;
    }

    struct _Rb_tree_base_iterator
    {
        _Rb_tree_node_base* node;

        // Some callers emit the entire walk. Others share the out-of-line
        // increment with the type registry.
#ifdef REH2_TREE_EXTERNAL_INCREMENT
        void _M_increment();
#else
#ifdef REH2_TREE_INLINE_INCREMENT
        __forceinline
#endif
        void _M_increment()
        {
            if (node->right)
            {
                node = node->right;
                while (node->left)
                    node = node->left;
            }
            else
            {
                _Rb_tree_node_base* parent = node->parent;
                while (node == parent->right)
                {
                    node = parent;
                    parent = parent->parent;
                }
                if (node->right != parent)
                    node = parent;
            }
        }
#endif

        void _M_decrement();

        bool operator==(const _Rb_tree_base_iterator& other) const { return node == other.node; }
        bool operator!=(const _Rb_tree_base_iterator& other) const { return node != other.node; }
    };

    inline void _Rb_tree_base_iterator::_M_decrement()
    {
        if (!node->color && node->parent->parent == node)
            node = node->right;
        else if (node->left)
        {
            _Rb_tree_node_base* child = node->left;
            while (child->right)
                child = child->right;
            node = child;
        }
        else
        {
            _Rb_tree_node_base* parent = node->parent;
            while (node == parent->left)
            {
                node = parent;
                parent = parent->parent;
            }
            node = parent;
        }
    }

    template<class Value, class Ref, class Ptr> struct _Rb_tree_iterator : _Rb_tree_base_iterator
    {
        _Rb_tree_iterator() {}
        _Rb_tree_iterator(const _Rb_tree_iterator& it) { node = it.node; }
        _Rb_tree_iterator(_Rb_tree_node_base* n) { node = n; }
        Ref operator*() const { return static_cast<_Rb_tree_node<Value>*>(node)->value; }
        _Rb_tree_iterator& operator--()
        {
            _M_decrement();
            return *this;
        }

        Ptr operator->() const { return &static_cast<_Rb_tree_node<Value>*>(node)->value; }

        _Rb_tree_iterator& operator++()
        {
            _M_increment();
            return *this;
        }

#ifdef REH2_TREE_INLINE_INCREMENT
        __forceinline
#endif
        _Rb_tree_iterator operator++(int)
        {
            _Rb_tree_iterator old = *this;
            _M_increment();
            return old;
        }
    };

    template<class Pair> struct _Select1st
    {
        const typename Pair::first_type& operator()(const Pair& p) const { return p.first; }
    };

    template<class Value, class Allocator> class _Rb_tree_base
        : protected member_alloc<_Rb_tree_node<Value>, Allocator>
    {
    protected:
        typedef _Rb_tree_node<Value> Node;
        Node* header;

        _Rb_tree_base(const Allocator&) : header(0) { header = allocate(1); }
        ~_Rb_tree_base() { deallocate(header, 1); }
        void _M_put_node(Node* n) { deallocate(n, 1); }
    };

    template<class Key, class Value, class KeyOfValue, class Compare, class Allocator>
    class _Rb_tree : protected _Rb_tree_base<Value, Allocator>
    {
        unsigned int count;
        Compare compare;

        Node* _M_lower_bound(Node* node, Node* best, const Key& key)
        {
            while (node)
            {
                if (!compare(KeyOfValue()(node->value), key))
                {
                    best = node;
                    node = static_cast<Node*>(node->left);
                }
                else
                    node = static_cast<Node*>(node->right);
            }
            return best;
        }

        void _M_empty_initialize()
        {
            header->color = false;
            header->parent = 0;
            header->left = header;
            header->right = header;
        }

        // The registry destructor calls typed deallocate for each node,
        // but the standalone map destructors inline it.
        void destroy_node(Node* n)
        {
            _Destroy(&n->value);
#ifdef REH2_TREE_TYPED_RELEASE
            _M_put_node(n);
#else
            deallocate(n, 1);
#endif
        }

        void _M_erase(Node* n)
        {
            while (n)
            {
                _M_erase(static_cast<Node*>(n->right));
                Node* left = static_cast<Node*>(n->left);
                destroy_node(n);
                n = left;
            }
        }

    public:
        typedef _Rb_tree_iterator<Value, Value&, Value*> iterator;

    private:
        Node* _M_get_node() { return allocate(1); }
        _Rb_tree_node_base*& _M_leftmost() { return header->left; }
        _Rb_tree_node_base*& _M_rightmost() { return header->right; }
        _Rb_tree_node_base*& _M_root() { return header->parent; }
        static Value* _S_value(Node* n) { return &n->value; }

        iterator _M_insert(_Rb_tree_node_base* child, _Rb_tree_node_base* parent, const Value& value)
        {
            Node* n;
            if (parent == header || child || compare(KeyOfValue()(value), KeyOfValue()(static_cast<Node*>(parent)->value)))
            {
                n = _M_create_node(value);
                parent->left = n;
                if (parent == header)
                {
                    _M_root() = n;
                    _M_rightmost() = n;
                }
                else if (parent == _M_leftmost())
                    _M_leftmost() = n;
            }
            else
            {
                n = _M_create_node(value);
                parent->right = n;
                if (parent == _M_rightmost())
                    _M_rightmost() = n;
            }
            n->parent = parent;
            n->left = 0;
            n->right = 0;
            _Rb_tree_rebalance(n, _M_root());
            ++count;
            return iterator(n);
        }

    public:
        iterator insert_unique(iterator hint, const Value& value)
        {
            const iterator& position = hint;
            if (position == begin())
            {
                if (size() > 0 && compare(KeyOfValue()(value), KeyOfValue()(*position)))
                    return _M_insert(position.node, position.node, value);
                return insert_unique(value).first;
            }
            else if (position == end())
            {
                if (compare(KeyOfValue()(static_cast<Node*>(_M_rightmost())->value), KeyOfValue()(value)))
                    return _M_insert(0, _M_rightmost(), value);
                return insert_unique(value).first;
            }
            else
            {
                iterator before(position.node);
                --before;
                if (compare(KeyOfValue()(*before), KeyOfValue()(value)) &&
                    compare(KeyOfValue()(value), KeyOfValue()(*position)))
                {
                    if (!before.node->right)
                        return _M_insert(0, before.node, value);
                    return _M_insert(position.node, position.node, value);
                }
                return insert_unique(value).first;
            }
        }

        pair<iterator, bool> insert_unique(const Value& value)
        {
            Node* parent = header;
            Node* node = static_cast<Node*>(_M_root());
            bool before = true;
            while (node)
            {
                parent = node;
                before = compare(KeyOfValue()(value), KeyOfValue()(node->value));
                node = static_cast<Node*>(before ? node->left : node->right);
            }
            iterator i(parent);
            if (before)
            {
                if (i == begin())
                    return pair<iterator, bool>(_M_insert(node, parent, value), true);
                --i;
            }
            if (compare(KeyOfValue()(*i), KeyOfValue()(value)))
                return pair<iterator, bool>(_M_insert(node, parent, value), true);
            return pair<iterator, bool>(i, false);
        }

    private:
        Node* _M_create_node(const Value& value)
        {
            Node* n = _M_get_node();
            construct(_S_value(n), value);
            return n;
        }

    public:
        _Rb_tree(const Compare& c, const Allocator& a)
            : _Rb_tree_base<Value, Allocator>(a), count(0), compare(c)
        {
            _M_empty_initialize();
        }
        ~_Rb_tree() { clear(); }

        void erase(iterator position)
        {
            Node* removed = static_cast<Node*>(_Rb_tree_rebalance_for_erase(
                position.node, _M_root(), _M_leftmost(), _M_rightmost()));
            destroy_node(removed);
            --count;
        }

        void clear()
        {
            if (count)
            {
                _M_erase(static_cast<Node*>(header->parent));
                header->left = header;
                header->parent = 0;
                header->right = header;
                count = 0;
            }
        }
        unsigned int size() const { return count; }
        iterator begin() { return iterator(header->left); }
#ifdef REH2_TYPE_REGISTRATION
        __forceinline
#endif
        iterator end() { return iterator(header); }
        iterator lower_bound(const Key& key);
        iterator find(const Key& key);
    };

    template<class Key, class Value, class KeyOfValue, class Compare, class Allocator>
    inline typename _Rb_tree<Key, Value, KeyOfValue, Compare, Allocator>::iterator
    _Rb_tree<Key, Value, KeyOfValue, Compare, Allocator>::lower_bound(const Key& key)
    {
        return iterator(_M_lower_bound(static_cast<Node*>(header->parent), header, key));
    }

    template<class Key, class Value, class KeyOfValue, class Compare, class Allocator>
    inline typename _Rb_tree<Key, Value, KeyOfValue, Compare, Allocator>::iterator
    _Rb_tree<Key, Value, KeyOfValue, Compare, Allocator>::find(const Key& key)
    {
        // All seven lookups in the image, type and event maps call one shared find.
        Node* node = static_cast<Node*>(header->parent);
        Node* best = header;
        best = _M_lower_bound(node, best, key);
        iterator i(best);
        return (i == end() || compare(key, i->first)) ? end() : i;
    }
}
#pragma pack(pop)

#endif
