#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/id.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/lbcolanim.h"
#include "game/rider.h"
#include "game/mpcoll.h"
#include "game/lbairride.h"

u32 Rider_GetBranchBit(RdWork* r, s32 id) {
    RdDataX8* t = r->data->branches;
    RdDataX8Entry* e;
    s32 i;
    if (t != NULL && t->count != 0) {
        e = t->list;
        for (i = 0; i < t->count; i++, e++) {
            if (e->slot == id) {
                return 1 << i;
            }
        }
    }
    return 0;
}

static inline HSD_DObj* DObjGetNext(HSD_DObj* d) {
    HSD_DObj* n;
    if (d) {
        n = d->next;
    } else {
        n = NULL;
    }
    return n;
}

void Rider_SetupPart(RdWork* r, RdPart* part, HSD_JObj* jobj, s32* ndobj, s32 id, s32* ntobj) {
    HSD_DObj* dobj;
    HSD_MObj* mobj;
    HSD_TObj* tobj;
    s32 n;

    dobj = HSD_JObjGetDObj(jobj);
    HSD_JObjGetFlags(jobj);
    part->jobj = jobj;
    n = 0;
    part->used = 1;
    part->depth = id;
    while (TRUE) {
        if (dobj == NULL) {
            break;
        }
        r->dobjs.list[*ndobj] = dobj;
        mobj = HSD_DObjGetMObj(dobj);
        if (mobj != NULL) {
            tobj = HSD_MObjGetTObj(mobj);
            hsdChangeClass(mobj, &caMObj);
            while (TRUE) {
                if (tobj == NULL) {
                    break;
                }
                r->tobjs[*ntobj] = tobj;
                tobj = HSD_TObjGetNext(tobj);
                *ntobj += 1;
            }
        }
        dobj = DObjGetNext(dobj);
        n++;
        *ndobj += 1;
    }
    if (*ndobj != 0) {
        part->last_dobj = *ndobj - 1;
    } else {
        part->last_dobj = 0;
    }
    part->has_dobj = (n != 0);
}

void Rider_SetupParts(RdWork* r) {
    s32 ndobj;
    s32 ntobj;
    HSD_JObj* jobj;
    s32 i;
    s32 depth;

    i = 0;
    depth = 0;
    jobj = r->gobj->hsd_obj;
    ndobj = 0;
    ntobj = 0;
    while (jobj != NULL) {
        if (Rider_GetBranchBit(r, i) != 0) {
            r->parts[i].jobj = NULL;
            i++;
            continue;
        }
        Rider_SetupPart(r, &r->parts[i], jobj, &ndobj, depth, &ntobj);
        i++;
        if (!(HSD_JObjGetFlags(jobj) & 0x1000) && HSD_JObjGetChild(jobj) != NULL) {
            jobj = HSD_JObjGetChild(jobj);
            depth++;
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
                    depth--;
                    break;
                }
                jobj = HSD_JObjGetParent(jobj);
                depth--;
            }
        }
    }
    r->dobjs.count = ndobj;
}

void Rider_AllocSecondModelJoints(RdWork* p) {
    p->model2_joints = HSD_ObjAlloc(&rdModel2JointPool);
}

void Rider_SetupSecondModelJoints(RdWork* r) {
    s32 i;
    HSD_JObj* jobj;

    i = 0;
    jobj = r->model2_root;
    while (jobj != NULL) {
        r->model2_joints[i] = jobj;
        i++;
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
}

void rdInitModelGroups(PartsVisDesc* group_desc, RdModelGroups* p, RdModelDObjs* b) {
    s32 i;
    p->group_desc = group_desc;
    for (i = 0; i < 3; i++) {
        p->channel_shown[i] = 1;
        Rider_HideDisplayGroupChannel(p, i, b);
    }
}

void Rider_InitDisplayGroups(RdWork* r) {
    s32 i;
    r->model_groups.group_desc = &r->data->model->disp_groups;
    for (i = 0; i < 3; i++) {
        r->model_groups.channel_shown[i] = 1;
        Rider_HideDisplayGroupChannel(&r->model_groups, i, &r->dobjs);
    }
    for (i = 0; i < r->model_groups.group_desc->group_num; i++) {
        r->disp_group[i].cur = -2;
        r->disp_group[i].req = -1;
    }
    Rider_ResetDisplayGroupStates(r);
}

void Rider_RequestDisplayGroup(RdWork* r, s32 idx, s8 val) {
    r->disp_group[idx].req = val;
    r->disp_group_dirty = 1;
}

void Rider_ApplyDisplayGroup(RdWork* p, s32 idx) {
    if (p->disp_group[idx].cur != p->disp_group[idx].req) {
        Rider_SetDisplayGroupState(p, idx, p->disp_group[idx].req);
    }
}

void Rider_ApplyDirtyDisplayGroups(RdWork* r) {
    s32 i;
    for (i = 0; i < r->model_groups.group_desc->group_num; i++) {
        if (r->disp_group[i].cur != r->disp_group[i].req) {
            Rider_SetDisplayGroupState(r, i, r->disp_group[i].req);
        }
    }
    r->disp_group_dirty = 0;
}

void Rider_ResetDisplayGroupStates(RdWork* r) {
    s32 i;
    for (i = 0; i < r->model_groups.group_desc->group_num; i++) {
        Rider_SetDisplayGroupState(r, i, -1);
    }
    r->disp_group_dirty = 0;
}

void Rider_SetDisplayGroupState(RdWork* r, s32 idx, s32 val) {
    s32 i;
    if (val != r->disp_group[idx].cur) {
        r->disp_group[idx].cur = val;
        r->disp_group_dirty = 1;
        for (i = 0; i < 3; i++) {
            Rider_HideDisplayGroupChannel(&r->model_groups, i, &r->dobjs);
        }
    }
}

void Rider_ShowDisplayGroupChannel(RdModelGroups* groups, s32 ch, RdModelDObjs* dobjs) {
    RdDispEntry* entry = groups->group_desc->channel[ch];
    if (entry != NULL && !groups->channel_shown[ch]) {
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
                    HSD_DObjClearFlags(dobjs->list[idx[k]], 1);
                }
            }
        }
        groups->channel_shown[ch] = 1;
    }
}

void Rider_HideDisplayGroupChannel(RdModelGroups* groups, s32 ch, RdModelDObjs* dobjs) {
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
                    HSD_DObjSetFlags(dobjs->list[idx[k]], 1);
                }
            }
        }
        groups->channel_shown[ch] = 0;
    }
}

static inline void hideSet(RdDispSet* set, RdModelDObjs* dobjs)
{
    s32 k;
    u8* idx = set->idx;
    for (k = 0; k < set->n; k++) {
        HSD_DObjSetFlags(dobjs->list[idx[k]], 1);
    }
}

/* shows the channel's chosen set of every display group */
static inline void rdParts_ShowSel(RdWork* r, RdModelGroups* groups, s32 ch, RdModelDObjs* dobjs)
{
    RdDispEntry* entry = groups->group_desc->channel[ch];
    if (entry != NULL && !groups->channel_shown[ch]) {
        s32 i;
        for (i = 0; i < groups->group_desc->group_num; i++) {
            s32 sel = r->disp_group[i].cur;
            s32 j;
            for (j = 0; j < entry[i].n; j++) {
                RdDispSet* set;
                u8* idx;
                set = &entry[i].sets[j];
                idx = set->idx;
                if (j == sel) {
                    s32 k;
                    for (k = 0; k < set->n; k++) {
                        HSD_DObjClearFlags(dobjs->list[idx[k]], 1);
                    }
                } else {
                    hideSet(set, dobjs);
                }
            }
            groups->channel_shown[ch] = 1;
        }
    }
}

static inline void rdParts_HideModelChannel(RdWork* r, s32 ch)
{
    Rider_HideDisplayGroupChannel(&r->model_groups, ch, &r->dobjs);
}

static inline void rdParts_SetModelChannel(RdWork* r, s32 ch, s32 on)
{
    if (on) {
        rdParts_ShowSel(r, &r->model_groups, ch, &r->dobjs);
    } else {
        rdParts_HideModelChannel(r, ch);
    }
}

void Rider_SetDisplayChannelVisible(RdWork* r, s32 ch, s32 on)
{
    void (*cb)(RdWork*, s32, s32);

    rdParts_SetModelChannel(r, ch, on);
    if (r->model2_dobjs.list != NULL) {
        if (on) {
            Rider_ShowDisplayGroupChannel(&r->model2_groups, ch, &r->model2_dobjs);
        } else {
            Rider_HideDisplayGroupChannel(&r->model2_groups, ch, &r->model2_dobjs);
        }
    }
    cb = rdKindDescTable[r->kind]->set_channel_visible;
    if (cb != NULL) {
        cb(r, ch, on);
    }
}

void Rider_SelectDisplayChannel(RdWork* r, s32 mode) {
    switch (mode) {
    case 0:
        Rider_SetDisplayChannelVisible(r, 1, 0);
        Rider_SetDisplayChannelVisible(r, 2, 0);
        Rider_SetDisplayChannelVisible(r, 0, 1);
        break;
    case 1:
        Rider_SetDisplayChannelVisible(r, 0, 0);
        Rider_SetDisplayChannelVisible(r, 2, 0);
        Rider_SetDisplayChannelVisible(r, 1, 1);
        break;
    case 2:
        Rider_SetDisplayChannelVisible(r, 0, 0);
        Rider_SetDisplayChannelVisible(r, 1, 0);
        Rider_SetDisplayChannelVisible(r, 2, 1);
        break;
    }
}

/* rd_intp_jobj's load method (HSD_JObjInfo.load): hsdJObj's load without the joint's DObj desc */
int rdIntpJObjLoad(HSD_JObj* jobj, HSD_Joint* joint, HSD_JObj* parent) {
    struct HSD_DObjDesc* u = joint->u.dobjdesc;
    int ret;
    joint->u.dobjdesc = NULL;
    ret = hsdJObj.load(jobj, joint, parent);
    joint->u.dobjdesc = u;
    return ret;
}

HSD_JObjInfo rdIntpJObj = { rdIntpJObjInitInfo };

void rdIntpJObjInitInfo(void) {
    hsdInitClassInfo(HSD_CLASS_INFO(&rdIntpJObj), HSD_CLASS_INFO(&hsdJObj), "rider_class_library", "rd_intp_jobj", 0x54, 0x88);
    rdIntpJObj.load = rdIntpJObjLoad;
}

HSD_JObj* rdLoadIntpJObj(HSD_Joint* desc) {
    HSD_JObj* j;
    HSD_JObjSetDefaultClass(HSD_CLASS_INFO(&rdIntpJObj));
    j = HSD_JObjLoadJoint(desc);
    HSD_JObjSetDefaultClass(NULL);
    return j;
}

void Rider_SetupAnimSkeletonParts(RdWork* r) {
    s32 i;
    HSD_JObj* jobj;

    i = 0;
    jobj = r->anim_skeleton;
    while (jobj != NULL) {
        if (Rider_GetBranchBit(r, i) != 0) {
            r->parts[i].anim_jobj = NULL;
            i++;
            continue;
        }
        r->parts[i].anim_jobj = jobj;
        i++;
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
}

void Rider_InsertSpringJObj(RdWork* p) {
    p->parts[49].jobj = JObj_AddDummyChild(p->parts[0].jobj);
}

void Rider_RemoveSpringJObj(RdWork* p) {
    HSD_JObjRemove(p->parts[49].jobj);
}

static inline void attach(HSD_JObj* t, HSD_JObj* j, s32 mode) {
    HSD_JObj* c;
    switch (mode) {
    case 0:
        c = HSD_JObjGetChild(t);
        j->child = c;
        j->parent = t;
        t->child = j;
        if (c != NULL) {
            c->parent = j;
        }
        break;
    case 1:
        j->next = HSD_JObjGetChild(t);
        j->parent = t;
        t->child = j;
        break;
    case 2:
        j->child = HSD_JObjGetNext(t);
        j->parent = t->parent;
        t->next = j;
        break;
    case 3:
        j->next = HSD_JObjGetNext(t);
        j->parent = t->parent;
        t->next = j;
        break;
    }
}

void Rider_AttachModelBranch(RdWork* r, RdDataX8Entry* e, HSD_Joint* d_) {
    HSD_JObj* j1;
    HSD_Joint* dp;
    HSD_Joint desc;
    s32 id;
    s32 i;
    s32 ndobj;
    s32 ntobj;
    s32 n;
    HSD_JObj* j2;

    dp = d_;
    if (e->joint_idx != 0xFF) {
        n = 0;
        for (i = 0; i < e->joint_idx; i++) {
            lbNextJoint(&dp, &n);
        }
    }
    desc = *dp;
    desc.child = desc.next = NULL;
    j1 = rdLoadIntpJObj(&desc);
    j2 = rdLoadIntpJObj(&desc);

    attach(r->parts[e->parent].jobj, j1, e->var_attach_mode);
    attach(r->parts[e->parent].anim_jobj, j2, e->var_attach_mode);

    id = r->parts[e->parent].depth;
    if (e->var_attach_mode == 0 || e->var_attach_mode == 1) {
        id++;
    }
    ntobj = 0;
    ndobj = 0;
    Rider_SetupPart(r, &r->parts[e->slot], j1, &ndobj, id, &ntobj);
    r->parts[e->slot].anim_jobj = j2;
    r->parts[e->slot].is_branch = 1;
}

void Rider_AttachModelBranches(RdWork* r, RdModelBranchDesc* a) {
    u32 k;
    u32 mask;
    RdDataX8Entry* e;
    RdDataX8* t;
    HSD_Joint* d;
    s32 n;
    s32 i;

    mask = a->branch_mask;
    if (mask != 0) {
        t = r->data->branches;
        d = r->joint_desc = a->joint;
        i = n = 0;
        for (; i < r->data->model->part_num; i++) {
            if (r->parts[i].used) {
                HSD_JObjSetFlags(r->parts[i].jobj, d->flags & 0x701C0000);
            }
            lbNextJoint(&d, &n);
        }
        e = t->list;
        for (k = 0; k < t->count; k++, e++) {
            if ((1 << k) & mask) {
                Rider_AttachModelBranch(r, e, a->joint);
            }
        }
    }
}

void Rider_AttachModelDObjs(RdWork* r, RdModelDObjs* out, HSD_Joint* root, s8* ids) {
    HSD_Joint* desc;
    s32 d;
    s32 i;
    s32 n;
    HSD_JObj* jobj;
    HSD_DObj* dobj;
    HSD_DObj* cur;
    HSD_MObj* mobj;

    desc = root;
    i = n = d = 0;
    while (desc != NULL) {
        while (!r->parts[i].used) {
            i++;
        }
        HSD_IDInsertToTable(NULL, (u32)desc, r->parts[i].jobj);
        i++;
        lbNextJoint(&desc, &d);
    }

    desc = root;
    d = 0;
    i = 0;
    while (desc != NULL) {
        while (!r->parts[i].used) {
            i++;
        }
        jobj = r->parts[i].jobj;
        dobj = HSD_DObjLoadDesc(desc->u.dobjdesc);
        ids[i] = n;
        if (dobj != NULL) {
            cur = HSD_JObjGetDObj(jobj);
            HSD_DObjResolveRefsAll(dobj, desc->u.dobjdesc);
            if (cur == NULL) {
                if (jobj != NULL) {
                    jobj->u.dobj = dobj;
                }
            } else {
                while (cur != NULL) {
                    if (DObjGetNext(cur) == NULL) {
                        break;
                    }
                    cur = DObjGetNext(cur);
                }
                if (cur != NULL) {
                    cur->next = dobj;
                }
            }
            while (TRUE) {
                if (dobj == NULL) {
                    break;
                }
                out->list[n] = dobj;
                mobj = HSD_DObjGetMObj(dobj);
                if (mobj != NULL) {
                    hsdChangeClass(mobj, &caMObj);
                }
                dobj = DObjGetNext(dobj);
                n++;
            }
            r->parts[i].var_dobj_added = 1;
        }
        i++;
        lbNextJoint(&desc, &d);
    }
    out->count = n;
}

/* Melee ftKb_SpecialN_800EF35C (matanim walk) + ftParts_8007487C / 80074D7C (refs/melee ft/ftkirby.c, ft/ftparts.c) in
 * the rider's types. */

static inline void rdParts_AddMatAnims(RdWork* r, RdModelDObjs* dobjs, RdModelBranchDesc* desc, u8* ids)
{
    s32 part;
    HSD_MatAnimJoint* joint;
    s32 idx;

    joint = desc->matanim;
    part = idx = 0;
    while (joint != NULL) {
        if (Rider_GetBranchBit(r, part) != 0) {
            part++;
            continue;
        }
        if (joint->matanim != NULL) {
            HSD_DObjAddAnimAll(dobjs->list[ids[part]], joint->matanim, NULL);
        }
        part++;
        lbNextMatAnimJoint(&joint, &idx);
    }
}

typedef enum RdChannel { RD_CHANNEL_MAX = 0x7FFFFFFF } RdChannel;

static inline void rdParts_InitGroups(RdModelDObjs* dobjs, RdModelGroups* groups)
{
    RdChannel ch;
    for (ch = 0; ch < 3; ch++) {
        groups->channel_shown[ch] = 1;
        Rider_HideDisplayGroupChannel(groups, ch, dobjs);
    }
}

void Rider_AttachModel(RdWork* r, RdModelDObjs* dobjs, RdModelTObjs* tobjs, RdModelGroups* groups, RdModelBranchDesc* desc)
{
    u8 ids[0x30];

    Rider_AttachModelBranches(r, desc);
    dobjs->list = HSD_ObjAlloc(&rdDObjListPool);
    Rider_AttachModelDObjs(r, dobjs, desc->joint, (s8*)ids);
    rdParts_AddMatAnims(r, dobjs, desc, ids);
    groups->group_desc = &desc->groups;
    rdParts_InitGroups(dobjs, groups);
    rdStopTexAnims(&desc->texanim, tobjs);
}

static inline void clearJointFlags(HSD_Joint* n, RdWork* obj)
{
    s32 k;
    s32 c;

    k = c = 0;
    for (; n != NULL; lbNextJoint(&n, &c)) {
        while (!obj->parts[k].used) {
            k++;
        }
        HSD_JObjModifyFlags(obj->parts[k].jobj, n->flags, 0x701C0000);
        k++;
    }
}

static inline HSD_JObj* getJObj(HSD_JObj* v) { return v; }

void Rider_DetachModel(RdWork* obj, RdModelDObjs* dobjs, RdModelBranchDesc* desc)
{
    s32 i;
    s32 b;
    RdPart* sa;
    HSD_JObj* j;
    HSD_DObj* o;
    RdDataX8* d8;
    RdPart* sb;

    if (dobjs->list != NULL) {
        for (i = 0; i < obj->data->model->part_num; i++) {
            sa = &obj->parts[i];
            j = getJObj(sa->jobj);
            if (j != NULL && sa->var_dobj_added) {
                s32 idx = i;
                if (sa->has_dobj) {
                    o = obj->dobjs.list[sa->last_dobj];
                    HSD_DObjRemoveAll(o != NULL ? o->next : NULL);
                    if (o != NULL) {
                        o->next = NULL;
                    }
                } else {
                    HSD_DObjRemoveAll(HSD_JObjGetDObj(j));
                    if (j != NULL) {
                        j->u.dobj = NULL;
                    }
                }
                obj->parts[idx].var_dobj_added = 0;
            }
        }
        HSD_ObjFree(&rdDObjListPool, dobjs->list);
        dobjs->list = NULL;
    }
    {
    u32 mask = desc->branch_mask;
    if (mask != 0) {
        d8 = obj->data->branches;
        for (b = d8->count - 1; b >= 0; b--) {
            if ((1 << b) & mask) {
                sb = &obj->parts[d8->list[b].slot];
                HSD_JObjRemove(sb->jobj);
                HSD_JObjRemove(sb->anim_jobj);
                sb->jobj = NULL;
                sb->anim_jobj = NULL;
                sb->used = 0;
                sb->is_branch = 0;
            }
        }
        clearJointFlags(obj->joint_desc = obj->data->model->joint, obj);
    }
    }
}

void Rider_SetAnimFrame(RdWork* r, f32 frame) {
    s32 i;
    for (i = 0; i < r->data->model->part_num; i++) {
        RdPart* p = &r->parts[i];
        if (p->used) {
            HSD_AObj* a = p->jobj->aobj;
            if (a != NULL) {
                HSD_AObjSetCurrentFrame(a, frame);
            }
        }
    }
}
