#include "types.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "game/lbcolanim.h"
#include "sysdolphin/baselib/dobj.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/plwork.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/cmlib.h"
#include "game/rider.h"

void vcAllocJoints(VcWork* v) {
    s32 i;
    v->joints = HSD_ObjAlloc(&vc_joint_alloc_data);
    v->dobjs.list = HSD_ObjAlloc(&vc_dobj_alloc_data);
    for (i = 0; i < v->data->model->joint_num; i++) {
        v->joints[i].x4_s16 = 0;
        v->joints[i].jobj = NULL;
    }
}

void vcInitJointsAndDObjs(VcWork* v) {
    s32 j;
    HSD_DObj* dobj;
    void* mobj;
    HSD_DObj* next;
    HSD_JObj* jobj;
    s32 i;

    j = 0;
    i = 0;
    jobj = v->gobj->hsd_obj;
    while (jobj != NULL) {
        dobj = HSD_JObjGetDObj(jobj);
        v->joints[j].jobj = jobj;
        j++;
        while (1) {
            if (dobj == NULL) {
                break;
            }
            v->dobjs.list[i] = dobj;
            mobj = HSD_DObjGetMObj(dobj);
            if (mobj != NULL) {
                hsdChangeClass(mobj, &caMObj);
            }
            if (dobj != NULL) {
                next = dobj->next;
            } else {
                next = NULL;
            }
            dobj = next;
            i++;
        }
        if (!(HSD_JObjGetFlags(jobj) & 0x1000) && HSD_JObjGetChild(jobj) != NULL) {
            jobj = HSD_JObjGetChild(jobj);
        } else if (HSD_JObjGetNext(jobj) != NULL) {
            jobj = HSD_JObjGetNext(jobj);
        } else {
            while (1) {
                if (HSD_JObjGetParent(jobj) == NULL) {
                    jobj = NULL;
                    break;
                }
                if (HSD_JObjGetNext(HSD_JObjGetParent(jobj)) != NULL) {
                    jobj = HSD_JObjGetNext(HSD_JObjGetParent(jobj));
                    break;
                }
                jobj = HSD_JObjGetParent(jobj);
            }
        }
    }
    v->dobjs.count = i;
}

void vcInitDisplayGroups(VcWork* r) {
    s32 i;
    r->model_groups.group_desc = &r->data->model->disp_groups;
    for (i = 0; i < 6; i++) {
        r->model_groups.channel_shown[i] = 1;
        vcHideDisplayGroupChannel(&r->model_groups, i, &r->dobjs);
    }
    for (i = 0; i < r->model_groups.group_desc->group_num; i++) {
        r->disp_group[i].cur = -2;
        r->disp_group[i].req = -1;
    }
    vcResetDisplayGroupStates(r);
}

void vcRequestDisplayGroup(VcWork* r, s32 idx, s8 val) {
    r->disp_group[idx].req = val;
    r->disp_group_dirty = 1;
}

void vcApplyDirtyDisplayGroups(VcWork* r) {
    s32 i;
    for (i = 0; i < r->model_groups.group_desc->group_num; i++) {
        if (r->disp_group[i].cur != r->disp_group[i].req) {
            vcSetDisplayGroupState(r, i, r->disp_group[i].req);
        }
    }
    r->disp_group_dirty = 0;
}

void vcResetDisplayGroupStates(VcWork* r) {
    s32 i;
    for (i = 0; i < r->model_groups.group_desc->group_num; i++) {
        vcSetDisplayGroupState(r, i, -1);
    }
    r->disp_group_dirty = 0;
}

void vcSetDisplayGroupState(VcWork* r, s32 idx, s32 val) {
    s32 i;
    if (val != r->disp_group[idx].cur) {
        r->disp_group[idx].cur = val;
        r->disp_group_dirty = 1;
        for (i = 0; i < 6; i++) {
            vcHideDisplayGroupChannel(&r->model_groups, i, &r->dobjs);
        }
    }
}

/* the machine copy of the rider's display-group hide (rider.h), on VcWork.model_groups with 6 channels; dobjs is &VcWork.dobjs */
void vcHideDisplayGroupChannel(VcDispGroups* groups, s32 ch, VcModelDObjs* model_dobjs) {
    u8* dobjs;
    s32 i;
    s32 j;
    RdDispEntry* entries;
    RdDispSet* part;
    s32 k;

    entries = groups->group_desc->channel[ch];
    if (entries != NULL) {
        if (groups->channel_shown[ch] != 0) {
            for (i = 0; i < groups->group_desc->group_num; i++) {
                for (j = 0; j < entries[i].n; j++) {
                    part = &entries[i].sets[j];
                    dobjs = part->idx;
                    for (k = 0; k < part->n; k++) {
                        HSD_DObjSetFlags(model_dobjs->list[dobjs[k]], 1);
                    }
                }
            }
            groups->channel_shown[ch] = 0;
        }
    }
}

/*
 * The machine copy of Melee's ftParts_80074B6C / ftParts_80074D7C pair (refs/melee ft/ftparts.c) on VcWork.model_groups:
 * show one display set per group of a channel (the others hidden), or hide every set of the channel.
 * set / k live in the outer wrapper and q in the function itself (passed down by address): that is what
 * orders their registers before the loop counters of the inlined bodies.
 */
static inline void vcParts_SelOne(VcWork* vc, RdDispSet** set, s32 j, s32 sel, u8** q, s32* k)
{
    u8* idx = (*set)->idx;
    if (j == sel) {
        for (*k = 0; *k < (*set)->n; (*k)++) {
            HSD_DObjClearFlags(vc->dobjs.list[idx[*k]], 1);
        }
    } else {
        *q = idx;
        for (*k = 0; *k < (*set)->n; (*k)++, (*q)++) {
            HSD_DObjSetFlags(vc->dobjs.list[**q], 1);
        }
    }
}

static inline void vcParts_ShowChannelSel(VcWork* vc, VcDispGroups* groups, s32 ch, u8** q, RdDispSet** set, s32* k)
{
    RdDispEntry* entry = groups->group_desc->channel[ch];
    if (entry != NULL && !groups->channel_shown[ch]) {
        s32 i;
        for (i = 0; i < groups->group_desc->group_num; i++) {
            s32 sel = vc->disp_group[i].cur;
            s32 j;
            for (j = 0; j < entry[i].n; j++) {
                *set = &entry[i].sets[j];
                vcParts_SelOne(vc, set, j, sel, q, k);
            }
            groups->channel_shown[ch] = 1;
        }
    }
}

static inline void vcParts_HideChannel(VcDispGroups* groups, s32 ch, VcWork* vc)
{
    RdDispEntry* entry = groups->group_desc->channel[ch];
    if (entry != NULL && groups->channel_shown[ch]) {
        s32 i;
        for (i = 0; i < groups->group_desc->group_num; i++) {
            s32 j;
            for (j = 0; j < entry[i].n; j++) {
                RdDispSet* set;
                s32 k;
                u8* idx;
                set = &entry[i].sets[j];
                idx = set->idx;
                for (k = 0; k < set->n; k++) {
                    HSD_DObjSetFlags(vc->dobjs.list[idx[k]], 1);
                }
            }
        }
        groups->channel_shown[ch] = 0;
    }
}

static inline void vcParts_ShowChannel(VcWork* vc, VcDispGroups* groups, s32 ch, u8** q)
{
    RdDispSet* set;
    s32 k;
    vcParts_ShowChannelSel(vc, groups, ch, q, &set, &k);
}

static inline void vcParts_HideChannelAll(VcDispGroups* groups, s32 ch, VcWork* vc)
{
    vcParts_HideChannel(groups, ch, vc);
}

static inline void vcParts_ClearChannel(VcDispGroups* groups, s32 ch, VcWork* vc)
{
    vcParts_HideChannelAll(groups, ch, vc);
}

void vcSetDisplayChannelVisible(VcWork* vc, s32 ch, s32 on)
{
    u8* q;

    if (on) {
        vcParts_ShowChannel(vc, &vc->model_groups, ch, &q);
    } else {
        vcParts_ClearChannel(&vc->model_groups, ch, vc);
    }
}

void vcSelectDisplayChannel(VcWork* p, s32 kind) {
    s32 on = (p->engine_off | p->stopped) == 0;
    switch (kind) {
    case 0:
        vcSetDisplayChannelVisible(p, 2, 0);
        vcSetDisplayChannelVisible(p, 3, 0);
        vcSetDisplayChannelVisible(p, 4, 0);
        vcSetDisplayChannelVisible(p, 5, 0);
        vcSetDisplayChannelVisible(p, 0, 1);
        vcSetDisplayChannelVisible(p, 1, on);
        break;
    case 1:
        vcSetDisplayChannelVisible(p, 0, 0);
        vcSetDisplayChannelVisible(p, 1, 0);
        vcSetDisplayChannelVisible(p, 4, 0);
        vcSetDisplayChannelVisible(p, 5, 0);
        vcSetDisplayChannelVisible(p, 2, 1);
        vcSetDisplayChannelVisible(p, 3, on);
        break;
    case 2:
        vcSetDisplayChannelVisible(p, 0, 0);
        vcSetDisplayChannelVisible(p, 1, 0);
        vcSetDisplayChannelVisible(p, 2, 0);
        vcSetDisplayChannelVisible(p, 3, 0);
        vcSetDisplayChannelVisible(p, 4, 1);
        vcSetDisplayChannelVisible(p, 5, on);
        break;
    }
}

void vcInitMatAnimFrame(VcWork* v, VcDesc* desc) {
    HSD_JObj* jobj;
    if (v->data->model->matanim != NULL) {
        jobj = (v->gobj)->hsd_obj;
        HSD_JObjAddAnimAll(jobj, NULL, v->data->model->matanim, NULL);
        HSD_JObjReqAnimAllByFlags(jobj, 0x10, desc->matanim_frame);
        HSD_JObjAnimAll(jobj);
        HSD_JObjRemoveAnimAll(jobj);
    }
}

s32 vcGetDisplayChannel(VcWork* d, struct HSD_CObj* x) {
    s32 r;
    s32 t;
    f32 dist;
    if (d->rider_gobj == NULL) {
        return 2;
    }
    dist = camCalcProjectedSize(x, &d->center, d->param.cam_sphere_radius);
    if (dist > d->param.channel1_size) {
        r = 0;
    } else if (dist > d->param.channel2_size) {
        r = 1;
    } else {
        r = 2;
    }
    t = RiderGObj_GetLod(d->rider_gobj, x);
    if (r < t) {
        r = t;
    }
    return r;
}
