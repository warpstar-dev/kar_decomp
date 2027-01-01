#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/emwork.h"
#include "game/lbanim.h"
#include "game/lbairride.h"
#include "game/grlib.h"
#include "game/lbcblist.h"
#include "game/grzgene.h"
#include "game/gmglobal.h"
#include "game/simpleshadow.h"
#include "game/efdata.h"
#include "game/emanim.h"
#include "game/enemy.h"

static inline void calc(Vec3* a, Vec3* b, Vec3* t, Vec3* o, f32 r)
{
    a->x = t->x + o->x;
    a->y = t->y + o->y;
    a->z = t->z + o->z;
    b->x = o->x * -r + t->x;
    b->y = o->y * -r + t->y;
    b->z = o->z * -r + t->z;
}

void Enemy_UpdateShadowSizeAndVis(EmWork* p) {
    Vec3 tmp;
    Vec3 hit;
    Vec3 a;
    Vec3 b;
    Vec3 s;
    f32 r;
    f32 d;
    f32 nr;
    f32 v;
    Vec3* off;
    s32 x;
    s32 ok;

    if (p->shadow_gobj != NULL) {
        p->shadow_placed = 0;
        ok = 0;
        x = p->kind;
        if (x == 0x4D || x == 0x4E) {
            r = 200.0f;
            ok = 1;
        } else {
            r = 25.0f;
            switch (p->lod) {
            case 0:
            case 1:
            case 2:
                ok = 1;
                break;
            }
        }
        if (ok) {
            switch (x) {
            case 0xB:
            case 0x23:
            case 0x3B:
                JObj_GetWorldPosition(p->joints[1], NULL, &tmp);
                off = &p->up;
                calc(&a, &b, &tmp, off, r);
                break;
            case 0x3:
            case 0x1B:
            case 0x33:
                JObj_GetWorldPosition(p->joints[3], NULL, &tmp);
                off = &p->up;
                calc(&a, &b, &tmp, off, r);
                break;
            case 0x4C:
            case 0x4D:
            case 0x4E:
                tmp = p->pos;
                off = &var_emUpVec;
                calc(&a, &b, &tmp, off, r);
                break;
            default:
                tmp = p->pos;
                off = &p->up;
                calc(&a, &b, &tmp, off, r);
                break;
            }
            if (EnvColl_Raycast(&a, &b, &hit) != -1) {
                b.x = a.x - hit.x;
                b.y = a.y - hit.y;
                b.z = a.z - hit.z;
                d = PSVECMag(&b);
                if (d < r) {
                    hit.x = hit.x - p->up.x;
                    hit.y = hit.y - p->up.y;
                    hit.z = hit.z - p->up.z;
                    SimpleShadow_SetEndpoints(p->shadow_gobj, &a, &hit);
                    SimpleShadow_SetUp(p->shadow_gobj, &p->dir);
                    v = p->data->attr->effect_scale * (p->scale * p->hold_scale) * ((r - d) / r);
                    s.x = s.y = s.z = v;
                    SimpleShadow_SetExtents(p->shadow_gobj, &s);
                    p->shadow_placed = 1;
                }
            }
        }
        if (p->shadow_placed && p->visible != 0) {
            p->shadow_active = 1;
        } else {
            p->shadow_active = 0;
        }
    }
}

s32 Enemy_IsOutsideView(EmWork* p) {
    return grZGeneIsPosOutOfView(&p->pos);
}

void Enemy_RunCallbacks(EmWork* p) {
    p->cb_list = lbCbListRun(p->cb_list);
}

s32 Enemy_GetPlayerNum(void) {
    return gmGetPlayerNum();
}

s32 Enemy_IsCarriedByGimmick(EmWork* p) {
    s32 r = 0;
    switch (p->state) {
    case 0xB:
    case 0xC:
    case 0xD:
        r = 1;
    }
    return r;
}

void Enemy_AllocKindWork(EmWork* p) {
    p->kind_work.raw = HSD_ObjAlloc(&enemy_kind_work_alloc_data);
}

void Enemy_InitParam(EmWork* d) {
    d->attr = *d->data->attr;
    if (emKindDescTable[d->kind]->copy_attr != NULL) {
        emKindDescTable[d->kind]->copy_attr(d);
    }
}

void Enemy_ReloadParam(EmWork* d) {
    d->attr = *d->data->attr;
    if (emKindDescTable[d->kind]->copy_attr != NULL) {
        emKindDescTable[d->kind]->copy_attr(d);
    }
    if (emKindDescTable[d->kind]->reload_param != NULL) {
        emKindDescTable[d->kind]->reload_param(d);
    }
}

s32 emKindWorkSizeTable[] = {
    24, 24, 12, 12, 36, 32, 8, 4, 4, 12, 12, 4, 4, 4, 12, 8, 4, 4, 8, 36, 4, 4, 4, 16, 24, 24, 12, 12, 8, 4, 8, 0, 4, 4, 4,
    4, 4, 4, 12, 4, 4, 4, 8, 0, 4, 4, 4, 4, 24, 24, 12, 12, 8, 4, 8, 0, 4, 4, 4, 4, 4, 4, 12, 4, 4, 4, 8, 0, 4, 4, 4, 4, 0,
    0, 0, 0, 48, 128, 172, 0,
};

void Enemy_InitKindWorkPool(void) {
    s32 max = 0;
    s32 i;
    for (i = 0; i < 0x4F; i++) {
        if (max < emKindWorkSizeTable[i]) {
            max = emKindWorkSizeTable[i];
        }
    }
    HSD_ObjAllocInit(&enemy_kind_work_alloc_data, max, 4);
}

extern Vec3 var_emZeroVec;

/* Plain static: compiled here, so its "aobj.h", "aobj", "0" take their .sdata slots ahead of
   Enemy_AnimJoints's jobj.h strings; auto-inlined into Enemy_AnimJoints, the out-of-line copy is stripped. */
static f32 findFrame(EmWork* p)
{
    u32 i;
    HSD_AObj* aobj;
    for (i = 0; i < p->data->model->count; i++) {
        aobj = p->joints[i]->aobj;
        if (aobj != NULL) {
            return HSD_AObjGetCurrFrame(aobj);
        }
    }
    __assert("emanim.c", 0x24, "0");
    return 0.0f;
}

static inline HSD_JObj* getJoint(EmWork* p, s32 i)
{
    return p->joints[i];
}

void Enemy_AnimJoints(EmWork* p) {
    HSD_JObj* j;
    EmKindAnim* r;
    s32 i;
    EmKindAnim* r2;
    f32 s;

    if (p->anim == -1) {
        return;
    }
    r = p->anim_row;
    efSetCurrentGroup(p->ef_group[0]);
    if (r != NULL && r->joint_anim != NULL) {
        HSD_AObjInitEndCallBack();
        for (i = 0; i < p->data->model->count; i++) {
            if (i == 1 && r->root_motion) {
                j = getJoint(p, i);
                HSD_JObjAnim(j);
                r2 = p->anim_row;
                if (r2 != NULL && r2->joint_anim != NULL && r2->root_motion) {
                    p->prev_root_offset = p->root_offset;
                    HSD_JObjGetTranslation(j, &p->root_offset);
                    s = p->scale;
                    p->root_offset.x *= s;
                    p->root_offset.y *= s;
                    p->root_offset.z *= s;
                    p->local_move.x = p->root_offset.x - p->prev_root_offset.x;
                    p->local_move.y = p->root_offset.y - p->prev_root_offset.y;
                    p->local_move.z = p->root_offset.z - p->prev_root_offset.z;
                    HSD_JObjSetTranslate(j, &var_emZeroVec);
                }
            } else {
                HSD_JObjAnim(p->joints[i]);
            }
        }
        HSD_AObjInvokeCallBacks();
        if (r->wrap_ofs) {
            if (findFrame(p) < p->frame) {
                p->frame_ofs = p->frame_ofs + (p->frame + p->frame_rate);
            }
        }
        p->frame = findFrame(p);
    } else {
        p->frame = p->frame + p->frame_rate;
    }
    efClearCurrentGroup();
}

void Enemy_UpdateAnim(EmWork* p) {
    Enemy_AnimJoints(p);
    Enemy_RunFrameCommands(p);
}

void Enemy_RemoveJobjAnim(EmWork* p) {
    HSD_JObjRemoveAnimAllByFlags(p->gobj->hsd_obj, 1);
}

void Enemy_BindJobjAnimation(EmWork* p, f32 frame, f32 rate) {
    HSD_JObj* j;
    EmKindAnim* info;
    s32 mask;

    info = p->anim_row;
    j = p->gobj->hsd_obj;
    p->frame_rate = rate;
    HSD_JObjRemoveAnimAll((HSD_JObj*)j);
    lbCopyJointSRTAll(j == NULL ? NULL : j->child, p->joint_desc->child);
    HSD_JObjAddAnimAll((HSD_JObj*)j, info->joint_anim, info->matanim_joint, 0);
    HSD_JObjReqAnimAllByFlags((HSD_JObj*)j, 0x15, frame);
    mask = info->matanim_joint != NULL ? 0xFFFF : 0xFB7F;
    if (info->loop) {
        JObj_SetAllAOBJLoopByFlags(j, mask);
    }
    JObj_SetAllAOBJRateByFlags(j, mask, rate);
    p->frame = frame - rate;
    p->frame_ofs = 0.0f;
}

s32 EventActor_JObjCheck(EmWork* em) {
    return JObj_IsAnimRewinded(em->gobj->hsd_obj);
}

f32 Enemy_GetJointAnimEndFrame(EmWork* p) {
    HSD_AObj* aobj;
    u32 i;
    f32 frame = 0.0f;

    for (i = 0; i < p->data->model->count; i++) {
        if (p->joints[i] != NULL) {
            aobj = lbJObjGetAObj(p->joints[i]);
            if (aobj != NULL && 0.0f != (frame = HSD_AObjGetEndFrame(aobj))) {
                break;
            }
        }
    }
    return frame;
}

void Enemy_SetJointAnimRate(EmWork* p, s32 i, f32 rate) {
    HSD_JObj* j = p->joints[i];
    if (j != NULL) {
        if (p->anim_row->matanim_joint != NULL) {
            JObj_SetAllAOBJRateByFlags(j, 0xFFFF, rate);
        } else {
            JObj_SetAllAOBJRateByFlags(j, 0xFB7F, rate);
        }
    }
}
