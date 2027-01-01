#ifndef _GAME_A2D_JOINTPAIRS_H_
#define _GAME_A2D_JOINTPAIRS_H_

/*
 * Lbl80313A84 (placeholder name: its ctor at 0x80313A84): the (joint desc, JObj) pair
 * list of a model, an MSL vector<pair<HSD_Joint*, HSD_JObj*> > {cap, size, data} (12 bytes).
 *   ctor   game/a2d_course.cpp (the Course file): an empty vector, then the joint walk Add__11Lbl80313A84FP9HSD_JointP8HSD_JObj that follows
 *          HSD_Joint child / next beside HSD_JObj child / next
 *   dtor   __dt__56__vector_deleter<Q23std28pair<P9HSD_Joint,P8HSD_JObj>,0>Fv (same file): ~vector, and frees the object when flag > 0
 *   users  `new`ed on the main heap (forward allocation) from a model FL_JObj's joint desc and FL_JObj_FindJoint(model,
 *          0), scanned by joint name, then deleted: Course (a2d_course.cpp), Route_FindRouteModel, __ct__8CollJObjFP9HSD_JointP8HSD_JObjPQ28CollJObj3Key, BG0000_Btree's ctor
 *          (a2d_bg0000.cpp), EffectDesert's ctor (a2d_bg1000) and Lbl8033C7D8's ctor (a2d_bg4000.cpp).
 * C++ only; include after "types.h".
 */

#include "msl/utility.h"
#include "msl/vector_t.h"

struct HSD_Joint;
struct HSD_JObj;


struct Lbl80313A84 : Vector<std::pair<struct HSD_Joint*, struct HSD_JObj*> > {
    typedef std::pair<struct HSD_Joint*, struct HSD_JObj*> Pair;
    Lbl80313A84(struct HSD_Joint* joint, struct HSD_JObj* jobj) { Add(joint, jobj); }
    /* the walk follows HSD_Joint child / next beside HSD_JObj child / next */
    void Add(struct HSD_Joint* joint, struct HSD_JObj* jobj)
    {
        PushBack(Pair(joint, jobj));
        if (joint->child != NULL) {
            Add(joint->child, jobj->child);
        }
        if (joint->next != NULL) {
            Add(joint->next, jobj->next);
        }
    }
    void PushBack(const Pair& v) { push_back(v); }
};

#endif
