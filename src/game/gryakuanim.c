#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryakuanim.h"
#include "game/grwork.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/granim.h"
#include "game/grglobal.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "game/gryakulib.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/dobj.h"

static inline f32 lbGetJObjCurrFrame(HSD_JObj* jobj) {
    HSD_JObj* root = jobj;
    HSD_JObj* parent;

    if (root == NULL || (root->flags & 0x1000)) {
        return 0.0f;
    }
    if (root->child == NULL) {
        if (!root->aobj) {
            __assert("gryakuanim.c", 0x7B, "lbJObjGetAObj(jobj)");
        }
        return HSD_AObjGetCurrFrame(root->aobj);
    }
    while (TRUE) {
        if (jobj->aobj != NULL) {
            return HSD_AObjGetCurrFrame(jobj->aobj);
        }
        if ((jobj->child == NULL && jobj->next == NULL) || (jobj->flags & 0x1000)) {
            while (TRUE) {
                parent = jobj->parent;
                if (parent == root) {
                    __assert("gryakuanim.c", 0x89, "0");
                    continue;
                }
                if (parent->next != NULL) {
                    jobj = parent->next;
                    break;
                }
                jobj = parent;
            }
        } else if (jobj->child != NULL) {
            jobj = jobj->child;
        } else {
            jobj = jobj->next;
        }
    }
}

/* gryakuanim_GetPartCurrFrame's copy walks from the root parameter (the register order differs from lbGetJObjCurrFrame) */
static inline f32 getRootCurrFrame(HSD_JObj* root) {
    HSD_JObj* jobj = root;
    HSD_JObj* parent;

    if (root == NULL || (root->flags & 0x1000)) {
        return 0.0f;
    }
    if (root->child == NULL) {
        if (!root->aobj) {
            __assert("gryakuanim.c", 0x7B, "lbJObjGetAObj(jobj)");
        }
        return HSD_AObjGetCurrFrame(root->aobj);
    }
    while (TRUE) {
        if (jobj->aobj != NULL) {
            return HSD_AObjGetCurrFrame(jobj->aobj);
        }
        if ((jobj->child == NULL && jobj->next == NULL) || (jobj->flags & 0x1000)) {
            while (TRUE) {
                parent = jobj->parent;
                if (parent == root) {
                    __assert("gryakuanim.c", 0x89, "0");
                    continue;
                }
                if (parent->next != NULL) {
                    jobj = parent->next;
                    break;
                }
                jobj = parent;
            }
        } else if (jobj->child != NULL) {
            jobj = jobj->child;
        } else {
            jobj = jobj->next;
        }
    }
}

f32 gryakuanim_GetPartCurrFrame(GroundYaku* gyp, s32 i) {
    return getRootCurrFrame(gyp->partsAll.parts[i].jobj);
}

void gryakuanim_UpdateCurrentAnimFrame(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    gryakuanim_StepLocalAnimFrame(gobj);
    grYakuRunFrameCommands(gyp);
}

static inline GrAnimSet* getAnim(GroundYaku* gyp) { return gyp->anim_entry; }

static inline void setLocalAnim(GroundYaku* gyp, s32 flag, f32 fa, f32 fb)
{
    HSD_JObj* jobj = gyp->gobj->hsd_obj;
    GroundYakuData* data = ((GroundYaku*) gyp->gobj->user_data)->data;
    GrAnimSet* e = &data->anims[gyp->anim_index];
    granim_Remove(jobj, (*data->model_data)->joint, 0);
    granim_StartJObj(jobj, e->anim_joints[0], e->anim_joints[1], e->anim_joints[2], flag, fb, fa);
}

void gryakuanim_StartLocalAnim(HSD_GObj* gobj, f32 fa, f32 fb) {
    GroundYaku* gyp = gobj->user_data;
    void* jobj = gobj->hsd_obj;
    s32 flag;

    flag = (getAnim(gyp)->flags >> 7) & 1;
    gyp->anim_jobj = jobj;
    gyp->anim_rate = fb;
    if (getAnim(gyp)->anim_joints[0] != 0) {
        setLocalAnim(gyp, flag, fa, fb);
    } else {
        setLocalAnim(gyp, flag, fa, fb);
        gyp->anim_frame = fa - fb;
    }
}

void gryakuanim_StepLocalAnimFrame(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    if (gyp->data->anims != NULL) {
        HSD_JObjAnimAll(gobj->hsd_obj);
    }
    if (gyp->anim_entry != NULL) {
        if (gyp->anim_entry->anim_joints[0] != NULL) {
            gyp->anim_frame = lbGetJObjCurrFrame(gyp->anim_jobj);
        } else {
            gyp->anim_frame += gyp->anim_rate;
        }
    }
}

void gryakuanim_StepJobjSlotAnim(HSD_GObj* gobj, s32 idx) {
    HSD_JObjAnimAll(((GroundYaku*) gobj->user_data)->partsAll.parts[idx].jobj);
}

void gryakuanim_RemoveLocalAnim(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    GroundYakuData* data = gyp->data;
    if (data->model_data != NULL) {
        gyp->anim_jobj = gobj->hsd_obj;
        granim_Remove(gyp->anim_jobj, (*data->model_data)->joint, 0);
    }
}

static inline void setGlobalAnim(GrGlobal* gp, GroundYaku* gyp, s32 idx, s32 flag, f32 fa, f32 fb)
{
    granim_StartPart(gp->main, gyp->anim_index, idx, flag, 0, fb, fa);
}

void gryakuanim_StartGlobalAnim(HSD_GObj* gobj, s32 idx, f32 fa, f32 fb) {
    GrGlobal* gp = grGlobalP;
    GroundYaku* gyp = gobj->user_data;
    void* jobj = gp->partsAll.parts[idx].jobj;
    s32 flag;

    flag = (getAnim(gyp)->flags >> 7) & 1;
    gyp->anim_jobj = jobj;
    gyp->anim_rate = fb;
    if (getAnim(gyp)->anim_joints[0] != 0) {
        setGlobalAnim(gp, gyp, idx, flag, fa, fb);
    } else {
        setGlobalAnim(gp, gyp, idx, flag, fa, fb);
        gyp->anim_frame = fa - fb;
    }
}

void gryakuanim_StepGlobalAnimFrame(HSD_GObj* gobj, s32 idx) {
    GroundYaku* gyp = gobj->user_data;
    granim_StepPart(grGlobalP->main, idx);
    if (gyp->anim_entry->anim_joints[0] != NULL) {
        gyp->anim_frame = lbGetJObjCurrFrame(gyp->anim_jobj);
    } else {
        gyp->anim_frame += gyp->anim_rate;
    }
}

void gryakuanim_RemoveGlobalAnim(HSD_GObj* gobj, s32 idx) {
    GrGlobal* gp = grGlobalP;
    ((GroundYaku*) gobj->user_data)->anim_jobj = gp->partsAll.parts[idx].jobj;
    granim_Remove(gp->partsAll.parts[idx].jobj, gp->partsAll.parts[idx].joint, 0);
}

/* one of the entry's three joints (0 anim, 1 matanim, 2 shapeanim), as granim.c's granim_StartPartTexAnim indexes it */
static inline void* animJoint(GrAnimSet* set, s32 kind) { return set->anim_joints[kind]; }

void gryakuanim_StartDobjAnimForEntry(GroundYaku* gyp, s32 idx, s32 anim, s32 flag, f32 frame, f32 rate)
{
    HSD_JObj* jobj = gyp->partsAll.parts[idx].jobj;
    HSD_MatAnimJoint* aj = animJoint(&gyp->data->anims[anim], 1);   /* the matanim joint */
    if (aj != NULL) {
        JObj_AddTexAnimAll(jobj, aj);
        JObj_ReqAnimAllTOBJ(jobj, frame);
        JObj_SetAllAOBJRateByFlags(jobj, 0x400, rate);
        if (flag != 0) {
            JObj_SetAllAOBJLoopByFlags(jobj, 0x400);
        }
    }
}

void gryakuanim_StepPartTexAnim(GroundYaku* gyp, s32 idx) {
    JObj_AnimAllTOBJ(gyp->partsAll.parts[idx].jobj);
}

/* the rate comes from grYakuPointTargetIdle_Enter (f1 passes straight through) */
void gryakuanim_SetPartAnimRate(GroundYaku* gyp, s32 idx, f32 rate) {
    JObj_SetAllAOBJRateByFlags(gyp->partsAll.parts[idx].jobj, 0xFFFF, rate);
}

s32 gryakuanim_GetTexAnimFrame(HSD_JObj* jobj, f32* out) {
    HSD_DObj* dobj;
    HSD_TObj* tobj;

    for (dobj = HSD_JObjGetDObj(jobj); dobj != NULL; dobj = dobj->next) {
        tobj = HSD_MObjGetTObj(HSD_DObjGetMObj(dobj));
        if (tobj != NULL && tobj->aobj != NULL) {
            *out = HSD_AObjGetCurrFrame(tobj->aobj);
            return 1;
        }
    }
    return 0;
}

f32 gryakuanim_GetJobjAobjValue(HSD_JObj* jobj, f32 (*cb)(HSD_AObj*)) {
    HSD_JObj* root = jobj;

    if (jobj == NULL || (jobj->flags & 0x1000)) {
        return 0.0f;
    }
    if (jobj->child == NULL) {
        if (!jobj->aobj) {
            __assert("gryakuanim.c", 0x1D5, "lbJObjGetAObj(jobj)");
        }
        return cb(jobj->aobj);
    }
    while (TRUE) {
        if (jobj->aobj != NULL) {
            return cb(jobj->aobj);
        }
        if ((jobj->child == NULL && jobj->next == NULL) || (jobj->flags & 0x1000)) {
            while (TRUE) {
                if (jobj->parent == root) {
                    __assert("gryakuanim.c", 0x1E3, "0");
                    continue;
                }
                if (jobj->parent->next != NULL) {
                    jobj = jobj->parent->next;
                    break;
                }
                jobj = jobj->parent;
            }
        } else if (jobj->child != NULL) {
            jobj = jobj->child;
        } else {
            jobj = jobj->next;
        }
    }
}
