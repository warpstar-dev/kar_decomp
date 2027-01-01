#ifndef _MSL_ALGORITHM_T_H_
#define _MSL_ALGORITHM_T_H_

/*
 * MSL C++ <algorithm>: std::sort with and without a compare, and what it calls. The function names are MSL's own (sort, iter_swap, swap, __sort132,
 * __selection_sort and min_element in the symbols of other programs built with it).
 */

#include "types.h"
#include "msl/functional_t.h"

extern "C++" {
namespace std {

template <class Iterator>
struct iterator_traits;
template <class T>
struct iterator_traits<T*> {
    typedef T value_type;
};

template <class T>
inline void swap(T& a, T& b)
{
    T tmp = a;
    a = b;
    b = tmp;
}

template <class ForwardIterator1, class ForwardIterator2>
inline void iter_swap(ForwardIterator1 a, ForwardIterator2 b)
{
    swap(*a, *b);
}

template <class ForwardIterator, class Compare>
inline ForwardIterator min_element(ForwardIterator first, ForwardIterator last, Compare comp)
{
    ForwardIterator i;
    ForwardIterator result = first;
    if (first != last) {
        for (i = first + 1; i != last; ++i) {
            if (comp(*i, *result)) {
                result = i;
            }
        }
    }
    return result;
}

/* up to 20 elements */
template <class BidirectionalIterator, class Compare>
void __selection_sort(BidirectionalIterator first, BidirectionalIterator last, Compare comp)
{
    if (first == last) {
        return;
    }
    BidirectionalIterator end = last - 1;
    for (; first < end; ++first) {
        BidirectionalIterator i = min_element(first, last, comp);
        if (i != first) {
            iter_swap(i, first);
        }
    }
}

/* puts the least of three at a, the greatest at b and the one between them at c */
template <class RandomAccessIterator, class Compare>
void __sort132(RandomAccessIterator a, RandomAccessIterator b, RandomAccessIterator c, Compare comp)
{
    bool ac = !comp(*c, *a);
    bool cb = !comp(*b, *c);
    if (ac && cb) {
        return;
    }
    if (!ac && !cb) {
        iter_swap(a, b);
        return;
    }
    if (comp(*b, *a)) {
        iter_swap(a, b);
    }
    if (ac) {
        iter_swap(b, c);
    } else {
        iter_swap(a, c);
    }
}

/* quicksort: the pivot is the median of three elements whose places move by -4..4 from call to call */
template <class RandomAccessIterator, class Compare>
void sort(RandomAccessIterator first, RandomAccessIterator last, Compare comp)
{
    for (;;) {
        s32 len = last - first;
        RandomAccessIterator m1;
        RandomAccessIterator m2;
        s32 len3;
        RandomAccessIterator j;
        RandomAccessIterator i;
        RandomAccessIterator pivot;

        if (len <= 1) {
            return;
        }
        if (len <= 20) {
            __selection_sort(first, last, comp);
            return;
        }
        static s32 offset = -4;
        m1 = first + (len / 4 + offset % 5);
        if (++offset >= 5) {
            offset = -4;
        }
        len3 = len * 3;
        m2 = first + (len3 / 4 + offset % 5);
        if (++offset >= 5) {
            offset = -4;
        }
        pivot = last - 1;
        __sort132(m1, m2, pivot, comp);
        i = first;
        j = pivot;
        while (comp(*i, *pivot)) {
            i++;
        }
        while (i != --j && !comp(*j, *pivot)) {
        }
        if (i < j) {
            iter_swap(i, j);
            i++;
            for (;;) {
                while (comp(*i, *pivot)) {
                    i++;
                }
                while (!comp(*--j, *pivot)) {
                }
                if (i >= j) {
                    break;
                }
                iter_swap(i, j);
                i++;
            }
        }
        if (i == first) {
            iter_swap(i, pivot);
            i++;
            pivot = last;
            if (!comp(*first, *--pivot)) {
                while (i != last && !comp(*first, *i)) {
                    i++;
                }
                if (i < pivot) {
                    iter_swap(i, pivot);
                }
            }
            if (i < pivot) {
                for (;;) {
                    while (!comp(*first, *i)) {
                        i++;
                    }
                    while (comp(*first, *--pivot)) {
                    }
                    if (i >= pivot) {
                        break;
                    }
                    iter_swap(i, pivot);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            sort(first, i, comp);
            first = i;
        } else {
            sort(i, last, comp);
            last = i;
        }
    }
}

/* the same without a compare: by operator<, the two passes through __partition_const_ref */
template <class ForwardIterator>
inline ForwardIterator min_element(ForwardIterator first, ForwardIterator last)
{
    ForwardIterator i;
    ForwardIterator result = first;
    if (first != last) {
        for (i = first + 1; i != last; ++i) {
            if (*i < *result) {
                result = i;
            }
        }
    }
    return result;
}

template <class RandomAccessIterator>
void __sort132(RandomAccessIterator a, RandomAccessIterator b, RandomAccessIterator c)
{
    bool ac = !(*c < *a);
    bool cb = !(*b < *c);
    if (ac && cb) {
        return;
    }
    if (!ac && !cb) {
        iter_swap(a, b);
        return;
    }
    if (*b < *a) {
        iter_swap(a, b);
    }
    if (ac) {
        iter_swap(b, c);
    } else {
        iter_swap(a, c);
    }
}

template <class BidirectionalIterator, class Predicate>
inline BidirectionalIterator __unguarded_partition(BidirectionalIterator first, BidirectionalIterator last, const Predicate& pred)
{
    while (true) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first >= last) {
            return first;
        }
        iter_swap(first, last);
        ++first;
    }
}

template <class BidirectionalIterator, class Predicate>
BidirectionalIterator __partition_const_ref(BidirectionalIterator first, BidirectionalIterator last, const Predicate& pred)
{
    if (first == last) {
        return first;
    }
    bool fl = pred(*first);
    BidirectionalIterator lm1 = last - 1;
    bool ll = !pred(*lm1);
    if (fl && ll) {
        return __unguarded_partition(first + 1, lm1, pred);
    }
    if (ll) {
        if (first == lm1) {
            return first;
        }
        do {
            --lm1;
            if (first == lm1) {
                break;
            }
        } while (!pred(*lm1));
        if (first == lm1) {
            return first;
        }
    } else if (fl) {
        ++first;
        while (first != lm1 + 1 && pred(*first)) {
            ++first;
        }
        if (first == lm1 + 1) {
            return first;
        }
    }
    iter_swap(first, lm1);
    return __unguarded_partition(first + 1, lm1, pred);
}

template <class BidirectionalIterator>
void __selection_sort(BidirectionalIterator first, BidirectionalIterator last)
{
    if (first == last) {
        return;
    }
    BidirectionalIterator end = last - 1;
    for (; first < end; ++first) {
        BidirectionalIterator i = min_element(first, last);
        if (i != first) {
            iter_swap(i, first);
        }
    }
}

template <class RandomAccessIterator>
void sort(RandomAccessIterator first, RandomAccessIterator last)
{
    typedef less<typename iterator_traits<RandomAccessIterator>::value_type> value_less;
    for (;;) {
        s32 len = last - first;
        RandomAccessIterator m1;
        RandomAccessIterator m2;
        RandomAccessIterator i;
        RandomAccessIterator pivot;
        s32 len3;

        if (len <= 1) {
            return;
        }
        if (len <= 20) {
            __selection_sort(first, last);
            return;
        }
        static s32 offset = -4;
        m1 = first + (len / 4 + offset % 5);
        if (++offset >= 5) {
            offset = -4;
        }
        len3 = len * 3;
        m2 = first + (len3 / 4 + offset % 5);
        if (++offset >= 5) {
            offset = -4;
        }
        pivot = last - 1;
        __sort132(m1, m2, pivot);
        i = __partition_const_ref(first, pivot, __binder2nd_const_ref<value_less>(value_less(), *pivot));
        if (i == first) {
            iter_swap(i, pivot);
            first = __partition_const_ref(i + 1, last, unary_negate<__binder1st_const_ref<value_less> >(__binder1st_const_ref<value_less>(value_less(), *first)));
        } else if (i - first < last - i) {
            sort(first, i);
            first = i;
        } else {
            sort(i, last);
            last = i;
        }
    }
}
}
}

#endif
