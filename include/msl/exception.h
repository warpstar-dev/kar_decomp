#ifndef _MSL_EXCEPTION_
#define _MSL_EXCEPTION_

#include "game/heap.h"

namespace std {
/* operator delete is the game's own: the main heap's free */
class exception {
public:
    virtual ~exception() {}
    virtual const char* what() const { return "exception"; }
};

class bad_exception : public exception {
public:
    virtual ~bad_exception() {}
    virtual const char* what() const { return "bad_exception"; }
};

void terminate();
void unexpected();
}

#endif
