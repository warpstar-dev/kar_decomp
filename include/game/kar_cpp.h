#ifndef _GAME_KAR_CPP_H_
#define _GAME_KAR_CPP_H_

/*
 * Shared C++ idioms of the KAR game code (a2d / scene / gauge classes,
 * 0x80280000-0x803B0000). Include AFTER "types.h" and `#pragma cplusplus on`.
 * See docs/phase2-tooling.md, "C++ shared headers", for which target shapes
 * each piece reproduces and on which units it was proven.
 *
 *   KarObj               polymorphic base: virtual dtor in vtable slot 0x8
 *   kar::auto_ptr<T>     MSL-style auto_ptr whose assignment from a temporary
 *                        (`m = kar::auto_ptr<T>(p)`) gives the target's
 *                        three stack copies + re-read after the delete
 *   KAR_DYNCAST(T,p,to,from)  __dynamic_cast(p, 0, &to, &from, 0)
 *   WidgetPart           a2d tree part: vtable +0x10 registers it under a parent, +0x14 detaches it
 *   kar::for_each / kar::mem_fun / kar::mem_fun_ref / kar::bind2nd   MSL <algorithm>/<functional>: the managers' "call
 *                        this member on every element" loops over their pointer / element arrays
 */

extern "C" void* __dynamic_cast(void* ptr, s32 vfoffset, void* desttype, void* srctype, s32 isref);

#define KAR_DYNCAST(T, p, to, from) ((T)__dynamic_cast((void*)(p), 0, (void*)&(to), (void*)&(from), 0))

/* Any object that is deleted through a pointer: `delete p` becomes
 * `if (p) p->vtbl[2](p, 1)` (lwz r12,0(r3); li r4,1; lwz r12,0x8(r12)). */
class KarObj {
public:
    virtual ~KarObj();
};

/* Any a2d tree part (FL_Tree<Widget> and the Widget/WidgetSheet/MenuItem classes over it): the third
 * virtual (vtable +0x10) registers the part under a parent, `part->Set(parent)`
 * (lwz r12,0(r3); lwz r12,0x10(r12); mtctr; bctrl); the fourth (+0x14) detaches it from its parent's
 * child list (FL_Tree<Widget>::Detach), what the inline FL_Tree dtor calls after storing the
 * FL_Tree<Widget> vtable. A call-through view: it is never constructed. */
class WidgetPart {
public:
    virtual void d0();
    virtual void d1();
    virtual void Set(void* parent);
    virtual void* Detach();
};

namespace kar {

template <class T>
struct auto_ptr_ref {
    T* p;
};

/* Proven shape (WidgetClearCheckFlags::WidgetClearCheckFlags, __ct__6Race2DFP8RaceInfo):
 *   m = kar::auto_ptr<T>(newExpr);
 * target:
 *   stw p,TMP(r1); lwz old,m; li r0,0; stw r0,TMP(r1); cmplw old,p;
 *   stw p,REF(r1); stw p,ARG(r1); beq; [if old: delete old]; lwz r0,ARG(r1);
 *   stw r0,m; [if TMP: delete TMP]
 * The POD auto_ptr_ref conversion operator is what creates the REF/ARG slots. */
template <class T>
class auto_ptr {
public:
    explicit auto_ptr(T* p = 0) : ptr(p) {}
    auto_ptr(auto_ptr_ref<T> r) : ptr(r.p) {}
    ~auto_ptr() { delete ptr; }
    auto_ptr& operator=(auto_ptr& a)
    {
        reset(a.release());
        return *this;
    }
    auto_ptr& operator=(auto_ptr_ref<T> r)
    {
        reset(r.p);
        return *this;
    }
    typedef auto_ptr_ref<T> ref_type;
    /* a template as in MSL's <memory>: an auto_ptr<Derived> temporary goes into an auto_ptr<Base> */
    template <class Y> operator auto_ptr_ref<Y>()
    {
        auto_ptr_ref<Y> r;
        r.p = release();
        return r;
    }
    T* release()
    {
        T* t = ptr;
        ptr = 0;
        return t;
    }
    void reset(T* p)
    {
        if (ptr != p) {
            delete ptr;
            ptr = p;
        }
    }
    T* get() const { return ptr; }
    T* operator->() const { return ptr; }
    T& operator*() const { return *ptr; }
    T* ptr;
};

/* `m = kar::auto_ptr<T>(p)` spelled out for ctors whose register colours depend on how many temps get coalesced into r3
 * (GameModeCountDown::GameModeCountDown, GameEffect::GameEffect). kar::auto_ptr costs two such temps per assignment
 * (the old pointer and the temporary's pointer, one per `delete`); assign() holds both in the one local `o` (where
 * `#pragma opt_lifetimes off` is set). It gives the instructions and stack slots of the plain assignment; do not mix it
 * with the plain form in one function (the slot order changes). auto_ptr_tmp is the temporary without its `delete ptr`
 * (the empty dtor keeps it in memory); deleting_dtor is `delete p` without the null test (KarObj vtable +0x8, r4 =
 * 1). */
struct deleting_dtor { virtual void destroy(s32 del); };

template <class T>
struct auto_ptr_tmp {
    T* ptr;
    typedef auto_ptr_ref<T> ref_type;
    explicit auto_ptr_tmp(T* p) : ptr(p) {}
    operator auto_ptr_ref<T>() { ref_type r; r.p = release(); return r; }
    T* release() { T* t = ptr; ptr = 0; return t; }
    ~auto_ptr_tmp() {}
};

template <class T>
inline void assign(auto_ptr<T>& m, T* p)
{
    T* o;
    auto_ptr_tmp<T> t(p);
    auto_ptr_ref<T> a = (auto_ptr_ref<T>)t;
    o = m.ptr;
    if (o != a.p) {
        delete o;
        m.ptr = a.p;
    }
    if ((o = t.ptr) != 0) {
        ((deleting_dtor*)o)->destroy(1);
    }
}

/* MSL <functional> mem_fun / mem_fun_ref and <algorithm> for_each, as the a2d managers use them: `for_each(data, data +
 * count, mem_fun(&E::f))` over an E* array; the member pointer is a .data constant (lbl_ PMF), the loop and the call
 * through it are inlined (per-file MemFun/MF + for_each copies). */
template <class S, class T>
class mem_fun_t {
public:
    explicit mem_fun_t(S (T::*p)()) : f(p) {}
    S operator()(T* p) const { return (p->*f)(); }
    S (T::*f)();
};

template <class S, class T>
inline mem_fun_t<S, T> mem_fun(S (T::*f)()) { return mem_fun_t<S, T>(f); }

/* the same over an element array (`for_each(data, data + n, mem_fun_ref(&E::f))`: JObjNodeVector_DebugDraw, CollDObjDesc_DrawTris) */
template <class S, class T>
class mem_fun_ref_t {
public:
    explicit mem_fun_ref_t(S (T::*p)()) : f(p) {}
    S operator()(T& r) const { return (r.*f)(); }
    S (T::*f)();
};

template <class S, class T>
inline mem_fun_ref_t<S, T> mem_fun_ref(S (T::*f)()) { return mem_fun_ref_t<S, T>(f); }

template <class S, class T>
class const_mem_fun_ref_t {
public:
    explicit const_mem_fun_ref_t(S (T::*p)() const) : f(p) {}
    S operator()(const T& r) const { return (r.*f)(); }
    S (T::*f)() const;
};

template <class S, class T>
inline const_mem_fun_ref_t<S, T> mem_fun_ref(S (T::*f)() const) { return const_mem_fun_ref_t<S, T>(f); }

/* the one-argument member and <functional> bind2nd that fixes its argument (`for_each(data, data + n,
 * bind2nd(mem_fun(&E::f), x))`: MagmaPlateContainer::SetRate) */
template <class S, class T, class A>
class mem_fun1_t {
public:
    explicit mem_fun1_t(S (T::*p)(A)) : f(p) {}
    S operator()(T* p, A x) const { return (p->*f)(x); }
    S (T::*f)(A);
};

template <class S, class T, class A>
inline mem_fun1_t<S, T, A> mem_fun(S (T::*f)(A)) { return mem_fun1_t<S, T, A>(f); }

template <class S, class T, class A>
class binder2nd {
public:
    binder2nd(const mem_fun1_t<S, T, A>& o, const A& v) : op(o), value(v) {}
    S operator()(T* p) const { return op(p, value); }
    mem_fun1_t<S, T, A> op;
    A value;
};

template <class S, class T, class A>
inline binder2nd<S, T, A> bind2nd(const mem_fun1_t<S, T, A>& o, const A& v) { return binder2nd<S, T, A>(o, v); }

/* MSL <functional> less: the compare of std::sort<f32*> and its partition passes */
template <class T>
struct less {
    bool operator()(const T& a, const T& b) const { return a < b; }
};

template <class InputIterator, class Function>
inline Function for_each(InputIterator first, InputIterator last, Function f)
{
    for (; first != last; ++first) {
        f(*first);
    }
    return f;
}

} /* namespace kar */

/* An auto_ptr<KarObj> member as the a2d folder ctors build it: POD (`ptr = 0` or __construct_array with the shared
 * out-of-line ctor), assigned from a kar::auto_ptr temporary (the item folder's rows, WidgetClearCheckFlags' rows). */
struct ItemPtr {
    KarObj* ptr;
    ItemPtr& operator=(kar::auto_ptr_ref<KarObj> r) { reset(r.p); return *this; }
    void reset(KarObj* p) { if (ptr != p) { delete ptr; ptr = p; } }
    KarObj* get() const { return ptr; }
};

#endif
