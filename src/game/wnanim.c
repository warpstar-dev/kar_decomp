#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/wnlib.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/efdata.h"
#include "sysdolphin/baselib/aobj.h"

static inline f32 findFrame(WnWork* p)
{
    s32 i;
    HSD_AObj* aobj;
    for (i = 0; i < p->data->model->parts_num; i++) {
        aobj = p->joints[i]->aobj;
        if (aobj != NULL) {
            return HSD_AObjGetCurrFrame(aobj);
        }
    }
    __assert("wnanim.c", 0x22, "0");
    return 0.0f;
}

void wnAdvanceAnim(WnWork* p) {
    WnAnimRow* r;

    if (p->anim != -1) {
        r = p->anim_row;
        efSetCurrentGroup(p->ef_group[0]);
        if (r->anim_joint != NULL || r->matanim_joint != NULL) {
            HSD_JObjAnimAll(p->joints[0]);
            if (r->anim_joint != NULL) {
                if (r->wrap_ofs) {
                    if (findFrame(p) < p->anim_frame) {
                        p->anim_frame_ofs = p->anim_frame_ofs + (p->anim_frame + p->anim_rate);
                    }
                }
                p->anim_frame = findFrame(p);
            } else {
                p->anim_frame = p->anim_frame + p->anim_rate;
            }
        } else {
            p->anim_frame = p->anim_frame + p->anim_rate;
        }
        efClearCurrentGroup();
    }
}

void wnUpdateAnim(WnWork* p) {
    wnAdvanceAnim(p);
    wnRunFrameCommands(p);
}

void wnRemoveJobjAnim(WnWork* p) {
    HSD_JObjRemoveAnimAllByFlags(*((void**)p->joints), 1);
}

void wnSetAnimRate(WnWork* p, f32 f) {
    JObj_SetAllAOBJRateByFlags(*((void**)p->joints), p->anim_row->matanim_joint != NULL ? 0xFFFF : 0xFB7F, f);
}

void wnBindJobjAnimation(WnWork* p, f32 fa, f32 fb) {
    HSD_JObj* j;
    WnAnimRow* info;
    s32 mask;
    u32 flags;

    info = p->anim_row;
    j = *((HSD_JObj**)p->joints);
    p->anim_rate = fb;
    HSD_JObjRemoveAnimAll(j);
    lbCopyJointSRTAll(j == NULL ? NULL : j->child, p->joint_desc->child);
    HSD_JObjAddAnimAll(j, info->anim_joint, info->matanim_joint, 0);
    if (info->matanim_joint != NULL) {
        flags = 0x15;
        mask = 0xFFFF;
    } else {
        flags = 1;
        mask = 0xFB7F;
    }
    HSD_JObjReqAnimAllByFlags(j, flags, fa);
    if (info->loop) {
        JObj_SetAllAOBJLoopByFlags(j, mask);
    }
    JObj_SetAllAOBJRateByFlags(j, mask, fb);
    p->anim_frame = fa - fb;
    p->anim_frame_ofs = 0.0f;
}
