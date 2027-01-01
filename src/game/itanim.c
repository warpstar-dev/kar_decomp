#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"
#include "game/flagbits.h"
#include "game/lbairride.h"

/* aobj.h's HSD_AObjGetCurrFrame, kept as a copy */

static inline f32 GetFrame(ItWork* p)
{
    s32 i;
    for (i = 0; i < p->data->model->njobj; i++) {
        HSD_JObj* j = p->joints[i];
        if (j->aobj != NULL) {
            return HSD_AObjGetCurrFrame(j->aobj);
        }
    }
    __assert("itanim.c", 0x20, "0");
    return 0.0f;
}

void itanim_AdvanceJobjAnimationFrame(ItWork* p) {
    ItAnimRow* info;
    s32 i;
    if (p->anim != -1 && (info = p->anim_row) != NULL) {
        if (info->anim_joint != NULL) {
            HSD_AObjInitEndCallBack();
            for (i = 0; i < p->data->model->njobj; i++) {
                HSD_JObjAnim(p->joints[i]);
            }
            HSD_AObjInvokeCallBacks();
            if (info->wrap_ofs) {
                if (GetFrame(p) < p->anim_frame) {
                    p->anim_frame_ofs = p->anim_frame_ofs + (p->anim_frame + p->anim_rate);
                }
            }
            p->anim_frame = GetFrame(p);
        } else {
            p->anim_frame = p->anim_frame + p->anim_rate;
        }
    }
}

void Item_UpdateAnim(ItWork* p) {
    ItAnimRow* info;
    itanim_AdvanceJobjAnimationFrame(p);
    if (p->kind_group != 0 && p->anim != -1 && (info = p->anim_row) != NULL && info->anim_joint == NULL && info->matanim_joint != NULL) {
        HSD_JObjAnimAll(p->gobj->hsd_obj);
    }
    Item_RunFrameCommands(p->gobj);
}

#include "sysdolphin/baselib/jobj.h"
void itanim_RemoveJobjAnim(HSD_GObj* gobj) { HSD_JObjRemoveAnimAllByFlags(gobj->hsd_obj, 0x15); }

void Item_BindJobjAnimation(HSD_GObj* g, f32 fa, f32 fb) {
    HSD_JObj* j;
    ItWork* p = g->user_data;
    ItAnimRow* info;
    s32 mask;
    j = g->hsd_obj;
    info = p->anim_row;
    if (info != NULL) {
        p->anim_rate = fb;
        HSD_JObjRemoveAnimAll(j);
        lbCopyJointSRTAll(j == NULL ? NULL : j->child, p->joint_desc->child);
        HSD_JObjAddAnimAll(j, info->anim_joint, info->matanim_joint, 0);
        HSD_JObjReqAnimAllByFlags(j, 0x15, fa);
        mask = info->matanim_joint != NULL ? 0xFFFF : 0xFB7F;
        if (info->loop) {
            JObj_SetAllAOBJLoopByFlags(j, mask);
        }
        JObj_SetAllAOBJRateByFlags(j, mask, fb);
        p->anim_frame = fa - fb;
        p->anim_frame_ofs = 0.0f;
    }
}
