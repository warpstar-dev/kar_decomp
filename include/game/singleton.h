#ifndef _GAME_SINGLETON_H_
#define _GAME_SINGLETON_H_

/*
 * Singleton<T>: the base at offset 0 of every a2d manager (RTTI "Singleton<Quake>", "Singleton<RomFont>", ...;
 * see game/a2d_base.h). Its inline ctor, expanded first by every T ctor, stores the Singleton<T> vtable and then
 * points the per-T static instance word at the object (one .sbss word per T).
 */

#include "types.h"

/* the base of Singleton<T>: private (the RTTI lists no base) and without data. Its inline ctor gives every T ctor the second copy
 * of `this` the target has; one class level less loses it. The name is ours. */
class SingletonBase {
public:
    SingletonBase() {}
    ~SingletonBase() {}
};

template <class T>
class Singleton : private SingletonBase {
public:
    Singleton() { instance = this; }
    virtual ~Singleton() { instance = 0; }
    static Singleton<T>* instance;
};

/* the instance as a T; as a template its cast's records follow the constants of the function that uses it */
template <class T>
inline T* getInstance() { return dynamic_cast<T*>(Singleton<T>::instance); }

#endif
