#ifndef _MSL_TREE_BASE_H_
#define _MSL_TREE_BASE_H_

/*
 * MSL C++ <tree>: __red_black_tree<N>::node_base, the links every std::map / std::set node of the game starts
 * with (member names from MSL's tree: left_ comes from its `anchor` base, then right_ and parent_). parent_ is the
 * parent node's address with the colour in bit 0 (1 = red); the tree's end node is the anchor whose left_ is the
 * root. The node types add their value after these 0xC bytes (each map's own node<T>).
 * The tree's out-of-line members stand once, in the first file that uses the tree.
 */

#include "types.h"

extern "C++" {
template <int N>
struct __red_black_tree {
    struct node_base {
        node_base* left_;
        node_base* right_;
        u32 parent_;
        node_base* parent() const { return (node_base*)(parent_ & ~1); }
        bool is_red() const { return (parent_ & 1) == 1; }
        void set_red() { parent_ |= 1; }
        void set_black() { parent_ &= ~1; }
    };
    static void rotate_right(node_base* x, node_base*& root);
    static void rotate_left(node_base* x, node_base*& root);
    static void balance_insert(node_base* x, node_base* root);
    static void increment(node_base*& x);
};

template <int N>
void __red_black_tree<N>::balance_insert(node_base* x, node_base* root)
{
    x->set_red();
    while (x != root && x->parent()->is_red()) {
        node_base* g = x->parent()->parent();
        if (x->parent() == g->left_) {
            node_base* y = g->right_;
            if (y != NULL && y->is_red()) {
                x->parent()->set_black();
                y->set_black();
                x = x->parent()->parent();
                x->set_red();
            } else {
                if (x == x->parent()->right_) {
                    x = x->parent();
                    rotate_left(x, root);
                }
                x->parent()->set_black();
                x->parent()->parent()->set_red();
                rotate_right(x->parent()->parent(), root);
            }
        } else {
            node_base* y = x->parent()->parent()->left_;
            if (y != NULL && y->is_red()) {
                x->parent()->set_black();
                y->set_black();
                x = x->parent()->parent();
                x->set_red();
            } else {
                if (x == x->parent()->left_) {
                    x = x->parent();
                    rotate_right(x, root);
                }
                x->parent()->set_black();
                x->parent()->parent()->set_red();
                rotate_left(x->parent()->parent(), root);
            }
        }
    }
    root->set_black();
}

/* the iterators' operator++: the next node in order */
template <int N>
void __red_black_tree<N>::increment(node_base*& x)
{
    node_base* n = x->right_;
    if (n != NULL) {
        while (n->left_ != NULL) {
            n = n->left_;
        }
        x = n;
        return;
    }
    while (x != x->parent()->left_) {
        x = x->parent();
    }
    x = x->parent();
}

template <int N>
void __red_black_tree<N>::rotate_left(node_base* x, node_base*& root)
{
    node_base* y = x->right_;
    node_base* p;
    if (root == x) {
        root = y;
    }
    x->right_ = y->left_;
    if (y->left_ != NULL) {
        y->left_->parent_ = (u32)x | (y->left_->parent_ & 1);
    }
    y->parent_ = (x->parent_ & ~1) | (y->parent_ & 1);
    p = (node_base*)(x->parent_ & ~1);
    if (x == p->left_) {
        p->left_ = y;
    } else {
        p->right_ = y;
    }
    y->left_ = x;
    x->parent_ = (u32)y | (x->parent_ & 1);
}

template <int N>
void __red_black_tree<N>::rotate_right(node_base* x, node_base*& root)
{
    node_base* y = x->left_;
    node_base* p;
    if (root == x) {
        root = y;
    }
    x->left_ = y->right_;
    if (y->right_ != NULL) {
        y->right_->parent_ = (u32)x | (y->right_->parent_ & 1);
    }
    y->parent_ = (x->parent_ & ~1) | (y->parent_ & 1);
    p = (node_base*)(x->parent_ & ~1);
    if (x == p->left_) {
        p->left_ = y;
    } else {
        p->right_ = y;
    }
    y->right_ = x;
    x->parent_ = (u32)y | (x->parent_ & 1);
}
}
typedef __red_black_tree<1>::node_base __red_black_tree_node_base;

#endif
