#ifndef _MSL_FUNCTIONAL_T_H_
#define _MSL_FUNCTIONAL_T_H_

/* MSL C++ <functional>: what std::sort without a compare takes from it. */

extern "C++" {
namespace std {

template <class Arg1, class Arg2, class Result>
struct binary_function {
    typedef Arg1 first_argument_type;
    typedef Arg2 second_argument_type;
    typedef Result result_type;
};

template <class T>
struct less : binary_function<T, T, bool> {
    bool operator()(const T& a, const T& b) const { return a < b; }
};

/* binders that keep a reference to the value: sort binds the pivot where it lies */
template <class Operation>
struct __binder1st_const_ref {
    typedef typename Operation::second_argument_type argument_type;
    Operation op;
    const typename Operation::first_argument_type& value;
    __binder1st_const_ref(const Operation& o, const typename Operation::first_argument_type& v) : op(o), value(v) {}
    bool operator()(const argument_type& x) const { return op(value, x); }
};
template <class Operation>
struct __binder2nd_const_ref {
    typedef typename Operation::first_argument_type argument_type;
    Operation op;
    const typename Operation::second_argument_type& value;
    __binder2nd_const_ref(const Operation& o, const typename Operation::second_argument_type& v) : op(o), value(v) {}
    bool operator()(const argument_type& x) const { return op(x, value); }
};
template <class Predicate>
struct unary_negate {
    Predicate pred;
    explicit unary_negate(const Predicate& p) : pred(p) {}
    bool operator()(const typename Predicate::argument_type& x) const { return !pred(x); }
};
}
}

#endif
