/* FL_JObj (game/fl_jobj.h): a model description with its joint tree; joint search by name, anims */
#include "types.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/fl_jobj.h"
#include "game/a2d_kirby.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/shapeanim.h"
#include "game/a2d_base.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbairride.h"

FL_JObj::FL_JObj(void* d) : desc((DynamicModelDesc*)d) { jobj = HSD_JObjLoadJoint(desc->joint); }

/* flags & 2 loads the joint tree through FL_LoadJointIndirect instead of HSD_JObjLoadJoint */
FL_JObj::FL_JObj(void* d, u32 flags) : desc((DynamicModelDesc*)d)
{
    if (flags & 2) {
        jobj = FL_LoadJointIndirect(desc->joint);
    } else {
        jobj = HSD_JObjLoadJoint(desc->joint);
    }
}

/* The joint's name sits in the word before the HSD_Joint. Every level of the recursions below inlines this
 * getter except the deepest one, which calls its out-of-line copy: the weak FL_Joint_GetName, which the linker
 * keeps from a2d_game_lib.cpp (this file's copy is dropped). */
extern "C" inline char* FL_Joint_GetName(HSD_Joint* joint)
{
    char* name;
    if ((name = *(char**)((u8*)joint - 4)) != NULL) {
        return name;
    }
    return "";
}

/* the first joint of the tree whose name matches (-inline auto unrolls the recursion) */
HSD_JObj* FL_JObj_FindByName(HSD_Joint* n, HSD_JObj* j, const char* name)
{
    HSD_JObj* r;
    if (FL_GlobMatch(name, FL_Joint_GetName(n))) {
        return j;
    }
    if (n->child != NULL) {
        r = FL_JObj_FindByName(n->child, j->child, name);
        if (r != NULL) {
            return r;
        }
    }
    if (n->next != NULL) {
        r = FL_JObj_FindByName(n->next, j->next, name);
        if (r != NULL) {
            return r;
        }
    }
    return 0;
}

HSD_JObj* FL_JObj_FindJoint(const FL_JObj* self, const char* name)
{
    if (name != NULL) {
        return FL_JObj_FindByName(self->desc->joint, self->jobj, name);
    }
    return self->jobj;
}

void FL_JObj_AddAnimByName(FL_JObj* self, const char* name, u8 req) {
    HSD_AnimJoint* a;
    HSD_MatAnimJoint* b;
    HSD_ShapeAnimJoint* c;
    FL_FindModelAnims(self->desc, name, &a, &b, &c);
    HSD_JObjAddAnimAll(self->jobj, a, b, c);
    if (req) {
        HSD_JObjReqAnimAll(self->jobj, 0.0f);
    }
}

/* the i-th entry of each of the set's anim lists */
static inline void getModelAnims(const DynamicModelDesc* desc, s32 i, HSD_AnimJoint** ajoint, HSD_MatAnimJoint** mjoint, HSD_ShapeAnimJoint** sjoint)
{
    *ajoint = desc->anims ? desc->anims[i] : 0;
    *mjoint = desc->matanims ? desc->matanims[i] : 0;
    *sjoint = desc->shapeanims ? desc->shapeanims[i] : 0;
}
void FL_JObj_AddAnimByIndex(FL_JObj* self, s32 index, u8 req) {
    HSD_AnimJoint* a;
    HSD_MatAnimJoint* b;
    HSD_ShapeAnimJoint* c;
    getModelAnims(self->desc, index, &a, &b, &c);
    HSD_JObjAddAnimAll(self->jobj, a, b, c);
    if (req) {
        HSD_JObjReqAnimAll(self->jobj, 0.0f);
    }
}

/* draws the tree in the three HSD_JObjDispAll passes */
void FL_JObj::disp() {
    HSD_JObjDispAll(jobj, 0, 1, 0);
    HSD_JObjDispAll(jobj, 0, 4, 0);
    HSD_JObjDispAll(jobj, 0, 2, 0);
}

/* the joint of fl that matches `pattern`, with the subtrees of the anim set named `anim` */
FL_JObjAnimSubTreeFind::FL_JObjAnimSubTreeFind(const FL_JObj* fl, char* pattern, char* anim)
    : name(pattern), jobj(0), joint(0), ajoint(0), mjoint(0), sjoint(0)
{
    HSD_AnimJoint* aj;
    HSD_MatAnimJoint* maj;
    HSD_ShapeAnimJoint* saj;
    FL_FindModelAnims(fl->desc, anim, &aj, &maj, &saj);
    FL_JObjAnimSubTreeFind_Search(this, FL_JObj_FindJoint(fl, 0), fl->desc->joint, aj, maj, saj);
}

/* the joint of fl that matches `pattern`, with the subtrees of the idx-th anim set */
FL_JObjAnimSubTreeFind::FL_JObjAnimSubTreeFind(const FL_JObj* fl, char* pattern, s32 idx)
    : name(pattern), jobj(0), joint(0), ajoint(0), mjoint(0), sjoint(0)
{
    DynamicModelDesc* desc = fl->desc;
    HSD_AnimJoint* aj;
    HSD_MatAnimJoint* maj;
    HSD_ShapeAnimJoint* saj;
    getModelAnims(desc, idx, &aj, &maj, &saj);
    FL_JObjAnimSubTreeFind_Search(this, FL_JObj_FindJoint(fl, 0), desc->joint, aj, maj, saj);
}

/* Walk the joint tree in step with the jobj tree and the three anim-joint trees and record the first node
 * whose joint name matches self->name. -inline auto unrolls the recursion 3 levels deep. */
void FL_JObjAnimSubTreeFind_Search(FL_JObjAnimSubTreeFind* self, HSD_JObj* jobj, HSD_Joint* joint, HSD_AnimJoint* aj, HSD_MatAnimJoint* maj, HSD_ShapeAnimJoint* saj)
{
    if (FL_GlobMatch(self->name, FL_Joint_GetName(joint))) {
        self->jobj = jobj;
        self->joint = joint;
        self->ajoint = aj;
        self->mjoint = maj;
        self->sjoint = saj;
        return;
    }
    if (joint->child != NULL) {
        FL_JObjAnimSubTreeFind_Search(self, jobj->child, joint->child, aj ? aj->child : 0,
                    maj ? maj->child : 0, saj ? saj->child : 0);
    }
    if (joint->next != NULL) {
        FL_JObjAnimSubTreeFind_Search(self, jobj->next, joint->next, aj ? aj->next : 0,
                    maj ? maj->next : 0, saj ? saj->next : 0);
    }
}
