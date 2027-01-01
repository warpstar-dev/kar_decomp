#include "types.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/grcoll.h"
#include "game/granim.h"
#include "game/lbairride.h"

void grHidePart(GrGlobal* gp, s32 idx) {
    HSD_JObj* jobj = gp->partsAll.parts[idx].jobj;
    HSD_JObjSetFlagsAll(jobj, 0x10);
    grcoll_SetJointColl(grcoll_FindJoint(&gp->coll, jobj), 0);
}

typedef enum Kind { KIND_0, KIND_1, KIND_2 } Kind;

static inline void removeAnim(HSD_Joint* joint, HSD_JObj* jobj, Kind kind) {
    HSD_JObjRemoveAnimAll(jobj);
    if (kind == 1) {
        lbCopyJointSRTAll(jobj == NULL ? NULL : jobj->child, joint->child);
    } else if (kind == 2) {
        lbCopyJointSRTAll(jobj, joint);
    }
}

void granim_Remove(HSD_JObj* jobj, HSD_Joint* joint, s32 kind) {
    removeAnim(joint, jobj, kind);
}

void granim_StartJObj(HSD_JObj* jobj, struct HSD_AnimJoint* anim, struct HSD_MatAnimJoint* matanim, struct HSD_ShapeAnimJoint* shapeanim, s32 loop, f32 rate, f32 frame) {
    HSD_JObjAddAnimAll(jobj, anim, matanim, shapeanim);
    HSD_JObjReqAnimAll(jobj, frame);
    if (loop) {
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
    JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, rate);
}

void granim_StartRoot(HSD_GObj* gobj, s32 animIdx) {
    GrData* data = ((GrGlobal*)gobj->user_data)->data;
    if (data->root_model != NULL) {
        HSD_Joint* joint;
        GrAnimSet* set;
        HSD_JObj* jobj;
        joint = data->root_model->disp->joint;
        jobj = gobj->hsd_obj;
        set = &data->anims[animIdx];
        HSD_JObjRemoveAnimAll(jobj);
        lbCopyJointSRTAll(jobj == NULL ? NULL : jobj->child, joint->child);
        HSD_JObjAddAnimAll(jobj, set->anim_joints[0], set->anim_joints[1], set->anim_joints[2]);
        HSD_JObjReqAnimAll(jobj, 0.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
        JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 1.0f);
    }
}

void granim_StartParts(GrPartsAll* partsAll, GrAnimSet* set, s32 unused, s32 parts_num, s32 loop, s32 flag, f32 rate, f32 frame) {
    if (parts_num == 0) {
        __assert("granim.c", 0x5F, "parts_num != 0");
    }
    removeAnim(partsAll->parts[parts_num].joint, partsAll->parts[parts_num].jobj, flag ? KIND_2 : KIND_0);
    granim_StartJObj(partsAll->parts[parts_num].jobj, set->anim_joints[0], set->anim_joints[1], set->anim_joints[2], loop, rate, frame);
}

void granim_StartPart(HSD_GObj* gobj, s32 animIdx, s32 parts_num, s32 loop, s32 flag, f32 rate, f32 frame) {
    GrGlobal* gp = gobj->user_data;
    granim_StartParts(&gp->partsAll, &gp->data->anims[animIdx], animIdx, parts_num, loop, flag, rate, frame);
}

/* granim_StartAnimModel passes the jobj first: the argument order sets the load order, so it keeps its own copy */
void granim_StartAnimModel(HSD_GObj* gobj, s32 animIdx) {
    GrGlobal* gp = gobj->user_data;
    GrDataC4* m;
    if (gp->data->root_model != NULL) {
        m = gp->data->root_model->anim_joint;
    } else {
        m = NULL;
    }
    if (m != NULL && m->anims != NULL) {
        GrAnimSet* set = &m->anims[animIdx];
        granim_Remove(gp->anim_jobj, m->joint, KIND_1);
        granim_StartJObj(gp->anim_jobj, set->anim_joints[0], set->anim_joints[1], set->anim_joints[2], 1, 1.0f, 0.0f);
    }
}

void granim_StepRoot(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void granim_StepPart(HSD_GObj* gobj, s32 idx) {
    HSD_JObjAnimAll(((GrGlobal*)gobj->user_data)->partsAll.parts[idx].jobj);
}

void granim_StartPartTexAnim(s32 idx, s32 animIdx, s32 loop, f32 frame, f32 rate) {
    s32 kind = 1;
    HSD_JObj* jobj = grGlobalP->partsAll.parts[idx].jobj;
    struct HSD_MatAnimJoint* matanim = grGlobalP->data->anims[animIdx].anim_joints[kind];
    if (matanim == NULL) {
        return;
    }
    JObj_AddTexAnimAll(jobj, matanim);
    JObj_ReqAnimAllTOBJ(jobj, frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0x400, rate);
    if (loop) {
        JObj_SetAllAOBJLoopByFlags(jobj, 0x400);
    }
}

void granim_StepPartTexAnim(s32 idx) {
    JObj_AnimAllTOBJ(grGlobalP->partsAll.parts[idx].jobj);
}

void granim_StartLoopAnims(GrGlobal* gp, GrLoopAnimAll* all) {
    s32 i;
    for (i = 0; i < all->num; i++) {
        GrLoopAnim* r = &all->data[i];
        granim_StartPart(gp->main, r->anim, r->part, 1, 1, r->rate, 0.0f);
        granim_StepPart(gp->main, r->part);
    }
}
