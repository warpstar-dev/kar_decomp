#ifndef _GAME_A2D_KIRBYJOINTANIM_H_
#define _GAME_A2D_KIRBYJOINTANIM_H_

/*
 * The name -> animation map the KirbyJointAnims share (a2d_kirbyjointanim.cpp; the pointer KirbyJointAnim_SharedMap, counted by
 * KirbyJointAnim_Count): the first KirbyJointAnim builds it, the last one's dtor frees it. A std::map ordered by strcmp, like
 * SheetTexMgr::Map (game/a2d_sheettexmgr.h).
 */

#include "types.h"
#include "msl/string.h"
#include "msl/tree_t.h"

struct ArcHdr;          /* game/fl_dvd.h */

/* the mapped value: the three HSD_JObjAddAnimAll joints FL_FindModelAnims finds for the name (KirbyJointAnim_Update adds
 * ajoint to the model) */
struct KirbyJointAnimMapValue {
    struct HSD_AnimJoint* ajoint;
    struct HSD_MatAnimJoint* mjoint;
    struct HSD_ShapeAnimJoint* sjoint;
    KirbyJointAnimMapValue() {}
    KirbyJointAnimMapValue(const KirbyJointAnimMapValue& o) : ajoint(o.ajoint), mjoint(o.mjoint), sjoint(o.sjoint) {}
};

/* orders the names by strcmp */
struct KirbyJointAnimMapCompare {
    u8 v;
    KirbyJointAnimMapCompare() {}
    bool operator()(const char* a, const char* b) const { return strcmp(a, b) < 0; }
};

struct KirbyJointAnimMap : std::map<const char*, KirbyJointAnimMapValue, KirbyJointAnimMapCompare> {
    KirbyJointAnimMap(ArcHdr* archive);   /* fills it from the archive's animations */
};
extern "C" {
extern KirbyJointAnimMap* KirbyJointAnim_SharedMap;
extern u32 KirbyJointAnim_Count;    /* the KirbyJointAnims alive */
}

#endif
