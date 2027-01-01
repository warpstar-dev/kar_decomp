#ifndef _MSL_VECTOR_T_H_
#define _MSL_VECTOR_T_H_

/*
 * MSL C++ <vector>: std::__vector_pod<T>, the vector of plain words. Every vector whose elements are pointers, integers or floats
 * goes through __vector_pod<u32>; its insert, reserve and init stand once each, in the first file that uses them.
 */

#include "types.h"
#include "msl/ansi_files.h"
#include "msl/new.h"
#include "msl/stdio.h"
#include "msl/stdlib.h"
#include "msl/string.h"
#include "msl/memory_t.h"
#include "game/heap.h"

extern "C++" {
namespace std {

struct forward_iterator_tag {      /* <iterator>: init takes it by value */
    u8 dummy;
    forward_iterator_tag() {}
};

template <class T>
struct __vector_pod {
    u32 cap;
    u32 size;
    T* data;

    __vector_pod() : cap(0), size(0), data(0) {}
    __vector_pod(const __vector_pod& o);
    /* what a pointer vector's copy ctor runs: its instance comes behind the first use of insert and reserve */
    void copy_from(const __vector_pod& o)
    {
        forward_iterator_tag tag;
        init<const T*>(o.data, o.data + o.size, tag);
    }
    template <class It> void init(It first, It last, forward_iterator_tag);
    void reserve(u32 n);
    void insert(T* pos, u32 n, const T& x);

    static T* allocate(u32 n)
    {
        T* p = (T*)::operator new(n * sizeof(T));
        if (p == NULL) {
            fprintf(&__files[2], "Memory allocation failure");
            abort();
        }
        return p;
    }
    static void assign(const T* first, const T* last, T* d)
    {
        while (first < last) {
            *d++ = *first++;
        }
    }
    /* reserve's copy of the old block */
    void move_from(T* old)
    {
        T* d = data;
        T* s = old;
        T* end = old + size;
        for (; s < end; s++, d++) {
            *d = *s;
        }
    }
    static void fill_n(T* p, u32 n, const T* x)
    {
        for (; n != 0; n--, p++) {
            *p = *x;
        }
    }
    static void copy(T* first, T* last, T* d)
    {
        for (; first < last; first++, d++) {
            *d = *first;
        }
    }
    static void copy(T* first, T* d, const T* last)
    {
        for (; first < last; first++, d++) {
            *d = *first;
        }
    }
};

template <class T>
__vector_pod<T>::__vector_pod(const __vector_pod& o) : cap(0), size(0), data(0)
{
    init(o.data, o.data + o.size, forward_iterator_tag());
}

template <class T>
template <class It>
void __vector_pod<T>::init(It first, It last, forward_iterator_tag)
{
    u32 n = last - first;
    cap = n;
    size = n;
    if (size > 0x3FFFFFFF) {
        fprintf(&__files[2], "vector length error\n");
        abort();
    }
    if (size != 0) {
        data = allocate(size);
        assign(first, last, data);
    }
}

template <class T>
void __vector_pod<T>::insert(T* pos, u32 n, const T& x)
{
    if (n == 0) {
        return;
    }
    if (n > 0x3FFFFFFF || size > 0x3FFFFFFF - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        abort();
    }
    T* old;
    u32 newsize = size + n;
    if (newsize <= cap) {
        T* d;
        T* end = data + size;
        const T* xp = &x;
        u32 tail = end - pos;
        if (end - (tail - n) <= xp && xp < end) {
            xp += n;    /* x lies in the part that moves */
        }
        if (tail != 0) {
            d = end + n;
            while (end > pos) {
                *--d = *--end;
            }
        }
        fill_n(pos, n, xp);
        size += n;
    } else {
        old = data;
        s32 idx = pos - old;
        u32 newcap = cap != 0 ? cap : 1;
        while (newsize > newcap) {
            if (newcap < 0x1FFFFFFF) {
                newcap *= 2;
            } else {
                newcap = 0x3FFFFFFF;
            }
        }
        data = allocate(newcap);
        fill_n(data + idx, n, &x);
        if (old != NULL) {
            copy(old, old + idx, data);
            copy(old + idx, data + idx + n, (const T*)(old + size));
            ::operator delete(old);
        }
        size = newsize;
        cap = newcap;
    }
}

template <>
inline void __vector_pod<u16>::move_from(u16* old)
{
    u16* end = old + size;
    memcpy(data, old, (end - old) * sizeof(u16));
}

/* half words: in game/a2d_stickinput.cpp, it moves them with memmove and memcpy */
template <>
void __vector_pod<u16>::insert(u16* pos, u32 n, const u16& x);

template <class T>
void __vector_pod<T>::reserve(u32 n)
{
    if (n > cap) {
        if (n > 0xFFFFFFFF / sizeof(T)) {
            fprintf(&__files[2], "vector::reserve length error\n");
            abort();
        }
        T* old = data;
        data = allocate(n);
        if (old != NULL) {
            move_from(old);
            ::operator delete(old);
        }
        cap = n;
    }
}

}

struct VecTag {      /* the iterator tag the range members take by value */
    u8 dummy;
    VecTag() {}
};

/* the elements: the members that move them */
template <class T>
struct __vector_data {
    u32 cap, size;
    T* data;
    u32 grown(u32 n) const { return this->size + n; }
    T* begin() { return this->data; }
    T* end() { return this->data + this->size; }
    T& operator[](u32 i) { return this->data[i]; }
    const T& operator[](u32 i) const { return this->data[i]; }
    void reserve(u32 n);
    void insert(T* pos, u32 n, const T& x);
    T* erase(T* first, T* last);
    void resize(u32 n);
    void push_back(const T& v) { insert(end(), 1, v); }
    void construct(T* p, const T& x) { new (p) T(x); }
    template <class It> void init(It first, It last, VecTag);
    void allocate(const u32& n)
    {
        T* p = (T*)::operator new(n * sizeof(T));
        if (p == NULL) {
            fprintf(&__files[2], "Memory allocation failure");
            abort();
        }
        this->data = p;
        this->cap = n;
    }
    void swap(__vector_data& o)
    {
        if (this != &o) {
            u32 c = this->cap;
            this->cap = o.cap;
            o.cap = c;
            T* d = this->data;
            this->data = o.data;
            o.data = d;
            u32 z = this->size;
            this->size = o.size;
            o.size = z;
        }
    }
    static T* copy_down(T* first, T* last, T* result)
    {
        while (last > first)
            *--result = *--last;
        return result;
    }
    static void copy_up(T* first, T* last, T* result)
    {
        for (; first < last; first++, result++) {
            *result = *first;
        }
    }
    static void destroy(T* first, T* last)
    {
        for (; first < last; first++) {
            first->~T();
        }
    }
    static void copy_backward(T* first, T* last, T* result) { copy_down(first, last, result); }
    static void fill_n(T* first, u32 n, const T* v)
    {
        for (; n != 0; n--) {
            *first = *v;
            first++;
        }
    }
};

/* the vector's memory: __vector_deleter destroys it (Pod: elements without a dtor); Vector is the game's std::vector */
template <class T>
struct __vector_elements : __vector_data<T> {
    __vector_elements()
    {
        this->cap = 0;
        this->size = 0;
        this->data = 0;
    }
    void clear();
};
template <class T, bool Pod>
struct __vector_deleter : __vector_elements<T> {
    void dealloc(T* p) { ::operator delete(p); }
    static const u32& min_(const u32& a, const u32& b) { return a < b ? a : b; }
    template <class It> void assign(It first, It last, VecTag);
    template <class It> void assign(It first, It last) { assign(first, last, VecTag()); }
    ~__vector_deleter();
};

template <class T, bool Pod>
__vector_deleter<T, Pod>::~__vector_deleter()
{
    this->clear();
    if (this->data)
        dealloc(this->data);
}

template <class T>
void __vector_elements<T>::clear()
{
    T* b = this->data;
    T* p = b + this->size;
    while (p > b) {
        p--;
#ifdef VECTOR_DIRECT_DTOR /* game/a2d_colldobjdesc.cpp: its instance of clear comes one round earlier than through destroy */
        p->~T();
#else
        std::allocator<T>().destroy(p);
#endif
    }
    this->size = 0;
}

/* the range init a copy runs */
template <class T>
template <class It>
void __vector_data<T>::init(It first, It last, VecTag)
{
    u32 n = last - first;
    if (this->size > 0xFFFFFFFF / sizeof(T)) {
        fprintf(&__files[2], "vector length error\n");
        abort();
    }
    if (n != 0) {
        this->allocate(n);
        for (T* d = this->data; first != last; first++, d++) {
            construct(d, *first);
            this->size++;
        }
    }
}

/* the elements over the live ones, the rest copy-constructed; a new block when the old one is too small */
template <class T, bool Pod>
template <class It>
void __vector_deleter<T, Pod>::assign(It first, It last, VecTag)
{
    u32 n = last - first;
    if (n <= this->cap) {
        const u32& m = min_(this->size, n);
        T* b = this->begin();
        T* p = b;
        T* e = b + m;
        for (; p < e; ++p, ++first)
            *p = *first;
        if (n < this->size) {
            for (T* q = this->end(); p < q; p++)
                p->~T();
            this->size = n;
        } else if (this->size < n) {
            for (; first != last; ++first, ++p) {
                this->construct(p, *first);
                this->size++;
            }
        }
    } else {
        if (n > 0xFFFFFFFF / sizeof(T)) {
            fprintf(&__files[2], "vector::assign length error\n");
            abort();
        }
        this->clear();
        if (this->data) {
            dealloc(this->data);
            this->data = 0;
            this->cap = 0;
        }
        this->allocate(n);
        for (T* p = this->data; first != last; ++first, ++p) {
            this->construct(p, *first);
            this->size++;
        }
    }
}

template <class T>
struct __vector_deleter<T, true> {
    u32 cap, size;
    T* data;
    __vector_deleter() : cap(0), size(0), data(0) {}
    T*& block() { return data; }
    ~__vector_deleter()
    {
        if (block())
            ::operator delete(block());
    }
};

template <class T, bool Pod>
struct __vector_imp : __vector_deleter<T, Pod> {
    __vector_imp() {}
    __vector_imp(const __vector_imp& o) { this->init(o.data, o.data + o.size, VecTag()); }
};

template <class T>
struct __vector_imp<T*, true> : __vector_deleter<T*, true> {
    __vector_imp() {}
    __vector_imp(const __vector_imp& o);
};

template <class T>
__vector_imp<T*, true>::__vector_imp(const __vector_imp& o)
{
    ((std::__vector_pod<u32>*)this)->copy_from((const std::__vector_pod<u32>&)o);
}

template <class T>
struct Vector : __vector_imp<T, false> {
    Vector() {}
    Vector(const Vector& o) : __vector_imp<T, false>(o) {}
    Vector& operator=(const Vector& o)
    {
        if (this != &o) {
            const T* const& first = o.data;
            this->template assign<const T*>(first, first + o.size, VecTag());
        }
        return *this;
    }
};

/* game/a2d_colljobj.cpp's instances of insert and reserve copy their elements in place: construct is first used, and written out, by init there */
#ifdef VECTOR_COPY_IN_PLACE
#define VECTOR_CONSTRUCT(v, p, x) new (p) T(x)
#else
#define VECTOR_CONSTRUCT(v, p, x) (v).construct(p, x)
#endif
template <class T>
void __vector_data<T>::insert(T* pos, u32 n, const T& x)
{
    if (n != 0) {
        if (n > 0xFFFFFFFF / sizeof(T) || this->size > 0xFFFFFFFF / sizeof(T) - n) {
            fprintf(&__files[2], "vector::insert length error\n");
            abort();
        }
        u32 need = this->grown(n);
        if (need <= this->cap) {
            u32 after;
            const T* xp = &x;
            T* end = this->end();
            after = end - pos;
            if (n > after) {
                T* d = end;
                while (n > after) {
                    VECTOR_CONSTRUCT(*this, d, x);
                    d++;
                    n--;
                    this->size++;
                }
                for (T* s = pos; s < end; s++, d++) {
                    VECTOR_CONSTRUCT(*this, d, *s);
                    this->size++;
                }
            } else {
                u32 off = n;
                T* s;
                T* d = end;
                s = end - off;
                for (; s < end; s++, d++) {
                    VECTOR_CONSTRUCT(*this, d, *s);
                    this->size++;
                }
                if (end - (after - n) <= &x && &x < end)
                    xp += off;
                copy_backward(pos, pos + (after - n), end);
            }
            fill_n(pos, n, xp);
        } else {
            __vector_deleter<T, false> tmp;
            const u32& c0 = this->cap;
            u32 cap = c0 != 0 ? c0 : 1;
            while (need > cap) {
                if (cap < 0x7FFFFFFF / sizeof(T))
                    cap <<= 1;
                else
                    cap = 0xFFFFFFFF / sizeof(T);
            }
            tmp.allocate(cap);
            T* d = tmp.data;
            T* end = this->end();
            T* s = this->data;
            for (; s < pos; s++, d++) {
                VECTOR_CONSTRUCT(tmp, d, *s);
                tmp.size++;
            }
            while (n != 0) {
                VECTOR_CONSTRUCT(tmp, d, x);
                d++;
                n--;
                tmp.size++;
            }
            for (; s < end; s++, d++) {
                VECTOR_CONSTRUCT(tmp, d, *s);
                tmp.size++;
            }
            tmp.swap(*this);
        }
    }
}

/* takes first .. last out, the elements behind them move down */
template <class T>
T* __vector_data<T>::erase(T* first, T* last)
{
    if (first == last) {
        return first;
    }
    T* end = this->end();
    s32 n = end - last;
    if (n != 0) {
        copy_up(last, end, first);
    }
    destroy(first + n, end);
    this->size -= last - first;
    return first;
}

/* n elements: new ones are T(), the rest dropped */
template <class T>
void __vector_data<T>::resize(u32 n)
{
    if (n > this->size) {
        insert(this->end(), n - this->size, T());
    } else if (n < this->size) {
        erase(this->data + n, this->data + this->size);
    }
}

template <class T>
void __vector_data<T>::reserve(u32 n)
{
    if (n > this->cap) {
        if (n > 0xFFFFFFFF / sizeof(T)) {
            fprintf(&__files[2], "vector::reserve length error\n");
            abort();
        }
        Vector<T> tmp;
        tmp.allocate(n);
        T* dst = tmp.begin();
        T* src = this->begin();
        T* end = this->end();
        for (; src < end; src++, dst++) {
            VECTOR_CONSTRUCT(tmp, dst, *src);
            tmp.size++;
        }
        tmp.swap(*this);
    }
}

/* the vector of half words: the pod vector's reserve */
template <>
struct Vector<u16> : __vector_imp<u16, true> {
    Vector() {}
    void reserve(u32 n) { ((std::__vector_pod<u16>&)*this).reserve(n); }
    void push_back(const u16& e) { ((std::__vector_pod<u16>&)*this).insert(this->data + this->size, 1, e); }
};

/* the word vector itself */
template <>
struct Vector<u32> : __vector_imp<u32, true> {
    Vector() {}
    std::__vector_pod<u32>& pod() { return (std::__vector_pod<u32>&)*this; }
    void reserve(u32 n) { pod().reserve(n); }
    void push_back(const u32& e) { pod().insert(this->data + this->size, 1, e); }
    u32& operator[](u32 i) { return this->data[i]; }
    u32& back() { return this->data[this->size - 1]; }
};

/* the vector of floats: the word vector's insert and reserve */
template <>
struct Vector<f32> : __vector_imp<f32, true> {
    Vector() {}
    std::__vector_pod<u32>& pod() { return (std::__vector_pod<u32>&)*this; }
    void reserve(u32 n) { pod().reserve(n); }
    void push_back(const f32& e) { pod().insert((u32*)(this->data + this->size), 1, (const u32&)e); }
};

/* a vector of pointers: the word vector's insert and reserve */
template <class T>
struct Vector<T*> : __vector_imp<T*, true> {
    Vector() {}
    Vector(const Vector& o) : __vector_imp<T*, true>(o) {}
    std::__vector_pod<u32>& pod() { return (std::__vector_pod<u32>&)*this; }
    void reserve(u32 n) { pod().reserve(n); }
    void push_back(T* const& e) { pod().insert((u32*)(this->data + this->size), 1, (const u32&)e); }
    T** begin() { return this->data; }
    T** end() { return this->data + this->size; }
    T*& operator[](u32 i) { return this->data[i]; }
    u32 count() const { return this->size; }
};
}

#endif
