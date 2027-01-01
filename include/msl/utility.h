#ifndef _MSL_UTILITY_H_
#define _MSL_UTILITY_H_

/* MSL C++ <utility>: std::pair (the members and the two-argument ctor; a2d_course.cpp's vector of joint / JObj pairs
 * emits the ctor as __ct__Q23std28pair<P9HSD_Joint,P8HSD_JObj>FRCP9HSD_JointRCP8HSD_JObj). */

namespace std {

template <class T1, class T2>
struct pair {
    T1 first;
    T2 second;
    pair(const T1& x, const T2& y) : first(x), second(y) {}
};

}

#endif
