#ifndef _MSL_LIST_T_H_
#define _MSL_LIST_T_H_

/*
 * MSL C++ <list>: std::list<T, Allocator> over __list_imp and __list_deleter: the value allocator with the size, the node allocator
 * with the end node, whose links are the last and the first element. The object managers' lists take their nodes from a pool: their
 * allocator is PoolAllocator<T, N> (game/a2d_objlist.h).
 */

#include "types.h"
#include "msl/ansi_files.h"
#include "msl/new.h"
#include "msl/stdio.h"
#include "msl/stdlib.h"
#include "game/heap.h"
#include "msl/memory_t.h"

extern "C++" {
namespace std {

struct __list_node_base {
    __list_node_base* prev_;
    __list_node_base* next_;
};

template <class T, class Allocator = allocator<T> >
class __list_deleter {
public:
    struct node : __list_node_base {
        T data_;
    };

    typedef typename Allocator::template rebind<node>::other node_allocator;

    class const_iterator;
    class iterator {
    public:
        iterator() {}
        iterator(__list_node_base* p) : ptr_(p) {}
        iterator(const iterator& o) : ptr_(o.ptr_) {}
        iterator& operator++()
        {
            ptr_ = ptr_->next_;
            return *this;
        }
        iterator& operator--()
        {
            ptr_ = ptr_->prev_;
            return *this;
        }
        T& operator*() const { return ((node*)ptr_)->data_; }
        T* operator->() const { return &((node*)ptr_)->data_; }
        bool operator!=(const iterator& o) const { return ptr_ != o.ptr_; }
        bool operator==(const iterator& o) const { return ptr_ == o.ptr_; }
        node* get() const { return (node*)ptr_; }
        __list_node_base* ptr_;
    };

    class const_iterator {
    public:
        const_iterator(const __list_node_base* p) : ptr_((__list_node_base*)p) {}
        const_iterator& operator++()
        {
            ptr_ = ptr_->next_;
            return *this;
        }
        const T& operator*() const { return ((node*)ptr_)->data_; }
        bool operator!=(const const_iterator& o) const { return ptr_ != o.ptr_; }
        __list_node_base* ptr_;
    };
    __list_deleter();
    __list_deleter(const Allocator& a);
    ~__list_deleter() { erase(begin(), end()); }
    Allocator& alloc() { return alloc_.first(); }
    const Allocator& alloc() const { return alloc_.first(); }
    u32 size() const { return alloc_.second(); }
    node_allocator& node_alloc() { return node_alloc_.first(); }
    __list_node_base& tail()
    {
        return node_alloc_.second();
    }
    const __list_node_base& tail() const { return node_alloc_.second(); }
    u32& size_ref() { return alloc_.second(); }
    iterator begin() { return iterator(tail().next_); }
    iterator end() { return iterator(&tail()); }
    const_iterator begin() const { return const_iterator(tail().next_); }
    const_iterator end() const { return const_iterator(&tail()); }
    void clear() { erase(begin(), end()); }
    iterator insert(iterator pos, const T& v);
    iterator erase(iterator pos);
    iterator erase(iterator first, iterator last);
    /* insert's guard over the new node: the list's node allocator, and the node with the (empty) function that gives it back */
    struct node_deleter {
        node_deleter() {}
        void operator()(node_allocator& a, node* const& p) { a.deallocate(p, 1); }
    };
    struct holder {
        node_allocator& alloc_;
        __compressed_pair<node_deleter, node*> ptr_;
        holder(node_allocator& a, node* p) : alloc_(a), ptr_(node_deleter(), p) {}
        ~holder() { reset(); }
        void reset() { free_node(); }
        void free_node()
        {
            if (ptr_.second())
                deleter()(alloc_, ptr_.second());
        }
        node_deleter& deleter() { return ptr_.first(); }
        node* release()
        {
            node* p = ptr_.second();
            ptr_.second() = 0;
            return p;
        }
    };
    __compressed_pair<Allocator, u32> alloc_;
    __compressed_pair<node_allocator, __list_node_base> node_alloc_;
};

template <class T, class Allocator>
typename __list_deleter<T, Allocator>::iterator __list_deleter<T, Allocator>::erase(iterator first, iterator last)
{
    if (first == last)
        return last;
    __list_node_base* f = first.ptr_;
    __list_node_base* l = last.ptr_->prev_;
    f->prev_->next_ = l->next_;
    l->next_->prev_ = f->prev_;
    while (first != last) {
        alloc().destroy(&*first);
        node* t = (node*)first.ptr_;
        ++first;
        node_alloc().deallocate(t, 1);
        size_ref()--;
    }
    return last;
}

template <class T, class Allocator>
typename __list_deleter<T, Allocator>::iterator __list_deleter<T, Allocator>::erase(iterator pos)
{
    node* t = (node*)pos.ptr_;
    ++pos;
    t->prev_->next_ = t->next_;
    t->next_->prev_ = t->prev_;
    alloc().destroy(&t->data_);
    node_alloc().deallocate(t, 1);
    size_ref()--;
    return pos;
}

template <class T, class Allocator>
__list_deleter<T, Allocator>::__list_deleter() : alloc_(0), node_alloc_(node_allocator(alloc()))
{
    __list_node_base* t = &tail();
    t->next_ = t;
    t->prev_ = t;
}

template <class T, class Allocator>
__list_deleter<T, Allocator>::__list_deleter(const Allocator& a) : alloc_(a, 0), node_alloc_(node_allocator(a))
{
    __list_node_base* t = &tail();
    t->next_ = t;
    t->prev_ = t;
}

template <class T, class Allocator = allocator<T> >
class __list_imp : public __list_deleter<T, Allocator> {
public:
    typedef __list_deleter<T, Allocator> base;
    typedef typename base::node node;
    typedef typename base::iterator iterator;
    typedef typename base::const_iterator const_iterator;
    __list_imp() {}
    __list_imp(const __list_imp& o) : base(o.alloc()) { init(o.begin(), o.end()); }
    ~__list_imp() {}
    template <class It>
    void init(It first, It last);
    void push_back(const T& v) { insert(end(), v); }
};

template <class T, class Allocator>
typename __list_deleter<T, Allocator>::iterator __list_deleter<T, Allocator>::insert(iterator pos, const T& v)
{
    node_allocator& a = node_alloc();
    holder h(a, a.allocate(1));
    alloc().construct(&h.ptr_.second()->data_, v);
    node* n = h.release();
    pos.ptr_->prev_->next_ = n;
    n->prev_ = pos.ptr_->prev_;
    pos.ptr_->prev_ = n;
    n->next_ = pos.ptr_;
    size_ref()++;
    return iterator(n);
}

template <class T, class Allocator>
template <class It>
void __list_imp<T, Allocator>::init(It first, It last)
{
    for (; first != last; ++first)
        push_back(*first);
}

template <class T, class Allocator = allocator<T> >
class list : public __list_imp<T, Allocator> {
public:
    typedef typename __list_imp<T, Allocator>::iterator iterator;
    template <class P>
    void remove_if(P p);
};

template <class T, class Allocator>
template <class P>
void list<T, Allocator>::remove_if(P pred)
{
    iterator e = end();
    for (iterator i = begin(); i != e; ++i) {
        if (pred(*i)) {
            iterator j = i;
            for (++j; j != e; ++j) {
                if (!pred(*j))
                    break;
            }
            i = erase(i, j);
            if (i == e)
                break;
        }
    }
}

}
}

#endif
