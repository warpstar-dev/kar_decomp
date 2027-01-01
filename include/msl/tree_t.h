#ifndef _MSL_TREE_T_H_
#define _MSL_TREE_T_H_

/*
 * MSL C++ <tree> and <map>: std::__tree<T, Compare>, the class std::map keeps its nodes in, and std::map itself.
 * Three compressed pairs hold the value allocator and the size, the node allocator and the anchor (its left_ is the root, its
 * address the end node), the compare and the leftmost node. The links are node_base's, so the members cast them to node.
 * operator[] of a value type without a ctor takes its default from a zeroed object of the file (SheetTexMgr's map).
 * A file's instances come out class template by class template in the order of the definitions, <map> in front of <list>.
 */

#include "types.h"
#include "msl/ansi_files.h"
#include "msl/new.h"
#include "msl/stdio.h"
#include "msl/stdlib.h"
#include "game/heap.h"
#include "msl/memory_t.h"
#include "msl/tree_base.h"
#include "msl/utility.h"

extern "C++" {
namespace std {

inline void __red_black_tree_increment(__red_black_tree_node_base*& x) { __red_black_tree<1>::increment(x); }

template <class T, class Compare>
class __tree {
public:
    struct node : __red_black_tree_node_base {
        T data_;
    };

    class iterator {
    public:
        iterator(__red_black_tree_node_base* p) : ptr_((node*)p) {}
        iterator(const iterator& o) : ptr_(o.ptr_) {}
        T& operator*() const { return ptr_->data_; }
        T* operator->() const { return &ptr_->data_; }
        iterator& operator++()
        {
            __red_black_tree_increment((__red_black_tree_node_base*&)ptr_);
            return *this;
        }
        bool operator!=(const iterator& o) const { return ptr_ != o.ptr_; }
        bool operator==(const iterator& o) const { return ptr_ == o.ptr_; }
        node* ptr_;
    };
    __tree(const Compare& comp, const allocator<T>& a);
    iterator begin() { return iterator(leftmost()); }
    iterator end() { return iterator(end_node()); }
    u32 size() { return alloc_.second(); }
    ~__tree()
    {
        if (root() != 0)
            destroy(root());
    }
    allocator<T>& value_alloc() { return alloc_.first(); }
    allocator<node>& node_alloc() { return node_alloc_.first(); }
    node*& root() { return node_alloc_.second(); }
    node* end_node() { return (node*)&root(); }
    node*& leftmost() { return comp_.second(); }
    void destroy(node* x);
    template <class V, class K>
    T& find_or_insert(const K& key);
    node* insert_node_at(node* parent, bool left, bool leftmost_, const T& v);
    template <class K>
    iterator find(const K& key);
    __compressed_pair<allocator<T>, u32> alloc_;
    __compressed_pair<allocator<node>, node*> node_alloc_;
    __compressed_pair<Compare, node*> comp_;
};

template <class T, class Compare>
__tree<T, Compare>::__tree(const Compare& comp, const allocator<T>& a) : alloc_(a, 0),
                                                                         node_alloc_(allocator<node>(), 0),
                                                                         comp_(comp, (node*)&root())
{
}

template <class T, class Compare>
void __tree<T, Compare>::destroy(node* x)
{
    if (x->left_ != 0)
        destroy((node*)x->left_);
    if (x->right_ != 0)
        destroy((node*)x->right_);
    value_alloc().destroy(&x->data_);
    node_alloc().deallocate(x, 1);
}

template <class T, class Compare>
template <class V, class K>
T& __tree<T, Compare>::find_or_insert(const K& key)
{
    node* j = 0;
    node* y = end_node();
    node* x = root();
    bool left = true;
    bool lm = true;
    while (x != 0) {
        y = x;
        if (comp_.first()(key, x->data_.first)) {
            x = (node*)x->left_;
            left = true;
        } else {
            j = x;
            x = (node*)x->right_;
            left = false;
            lm = false;
        }
    }
    if (j == 0 || comp_.first()(j->data_.first, key))
        return insert_node_at(y, left, lm, T(key, V()))->data_;
    return j->data_;
}

template <class T, class Compare>
typename __tree<T, Compare>::node* __tree<T, Compare>::insert_node_at(node* parent, bool left, bool lm, const T& v)
{
    if (alloc_.second() > 0xFFFFFFFE) {
        fprintf(&__files[2], "tree::insert length error\n");
        abort();
    }
    node* n = node_alloc().allocate(1);
    value_alloc().construct(&n->data_, v);
    n->right_ = 0;
    n->left_ = 0;
    n->parent_ = (u32)parent | (n->parent_ & 1);
    if (left)
        parent->left_ = n;
    else
        parent->right_ = n;
    alloc_.second()++;
    __red_black_tree<1>::balance_insert((__red_black_tree<1>::node_base*)n, (__red_black_tree<1>::node_base*)root());
    if (lm)
        leftmost() = n;
    return n;
}

template <class T, class Compare>
template <class K>
typename __tree<T, Compare>::iterator __tree<T, Compare>::find(const K& key)
{
    node* x = root();
    node* y = end_node();
    while (x != 0) {
        if (!comp_.first()(x->data_.first, key)) {
            y = x;
            x = (node*)x->left_;
        } else
            x = (node*)x->right_;
    }
    if (y == end_node() || comp_.first()(key, y->data_.first))
        return iterator(end_node());
    return iterator(y);
}

template <class K, class V, class Compare>
class map {
public:
    typedef pair<const K, V> value_type;
    typedef __tree<value_type, Compare> tree;
    typedef typename tree::iterator iterator;
    map() : tree_(Compare(), allocator<value_type>()) {}
    explicit map(Compare comp) : tree_(Compare(comp), allocator<value_type>()) {}
    V& operator[](const K& key) { return tree_.find_or_insert<V>(key).second; }
    iterator find(const K& key) { return tree_.find(key); }
    iterator begin() { return tree_.begin(); }
    iterator end() { return tree_.end(); }
    u32 size() { return tree_.size(); }
    tree tree_;
};

}
}

#endif
