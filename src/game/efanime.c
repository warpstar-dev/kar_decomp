#include "types.h"
#include "msl/setjmp.h"
#include "game/efcontrol.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/efglobal.h"
#include "game/efdata.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/shapeanim.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/fobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/robj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/efanime.h"
#include "game/efrequest2.h"
#include "game/lbairride.h"

jmp_buf efModelAnimEndJmpBuf;

void efModelFindAnimCb(void* a, void** out) {
    *out = a;
    __longjmp(efModelAnimEndJmpBuf, 1);
}

/* efcontrol.c: the anim proc efModelReqAnimByFlags installs on a model effect's GObj (eup->anim_proc). */
void efModelAnimProc(HSD_GObj* gobj) {
    EfUser* p = gobj->user_data;
    void* old;
    HSD_JObj* j = gobj->hsd_obj;
    EfObj* o;
    if (p != NULL && (o = p->ep) != NULL && !o->var_anim_held) {
        EfGlobal* G = &efGlobal;
        old = G->cur_gobj;
        G->cur_gobj = gobj;
        efSetCurrentGroup(o->group);
        HSD_JObjAnimAll(j);
        efClearCurrentGroup();
        G->cur_gobj = old;
    }
}

static inline void DObjAddAnim(HSD_DObj* d, HSD_MatAnim* ma, HSD_ShapeAnimDObj* sa, u32 flags) {
    HSD_MObj* m;
    if (d == NULL) {
        return;
    }
    if (flags & 8) {
        HSD_PObjAddAnimAll(d->pobj, sa ? sa->shapeanim : NULL);
    }
    m = d->mobj;
    if (m == NULL || ma == NULL) {
        return;
    }
    if (flags & 4) {
        if (m->aobj != NULL) {
            HSD_AObjRemove(m->aobj);
        }
        m->aobj = HSD_AObjLoadDesc(ma->aobjdesc);
    }
    if (flags & 0x10) {
        HSD_TObjAddAnimAll(m->tobj, ma->texanim);
    }
}

void efDObjAddAnimAll(HSD_DObj* dobj, HSD_MatAnim* mtanim, HSD_ShapeAnimDObj* shanim, u32 flags) {
    HSD_DObj* dp;
    HSD_MatAnim* ma;
    HSD_ShapeAnimDObj* sa;
    if (dobj == NULL) {
        return;
    }
    for (dp = dobj, ma = mtanim, sa = shanim; dp != NULL; dp = dp->next, ma = ma ? ma->next : NULL, sa = sa ? sa->next : NULL) {
        DObjAddAnim(dp, ma, sa, flags);
    }
}

static void efAObjSortJObjTrack(HSD_AObj* aobj) {
    HSD_FObj* f;
    HSD_FObj** pp;
    if (aobj == 0 || aobj->fobj == 0) {
        return;
    }
    for (pp = &aobj->fobj; *pp != 0; pp = &f->next) {
        f = *pp;
        if (f->obj_type == TYPE_JOBJ) {
            *pp = f->next;
            f->next = aobj->fobj;
            aobj->fobj = f;
            break;
        }
    }
}

static void efJObjAddAnim(HSD_JObj* jobj, HSD_AnimJoint* aj, HSD_MatAnimJoint* mj, HSD_ShapeAnimJoint* sj, u32 flags) {
    if (jobj != 0) {
        if (aj != 0) {
            if (flags & 1) {
                if (jobj->aobj != 0) {
                    HSD_AObjRemove(jobj->aobj);
                }
                jobj->aobj = HSD_AObjLoadDesc(aj->aobjdesc);
                efAObjSortJObjTrack(jobj->aobj);
            }
            if (flags & 0x80) {
                HSD_RObjAddAnimAll(jobj->robj, aj->robj_anim);
            }
            if (flags & 1) {
                if (aj->flags & 1) {
                    HSD_JObjSetFlags(jobj, JOBJ_CLASSICAL_SCALE);
                } else {
                    HSD_JObjClearFlags(jobj, JOBJ_CLASSICAL_SCALE);
                }
            }
        }
        if (union_type_dobj(jobj)) {
            efDObjAddAnimAll(jobj->u.dobj, mj ? mj->matanim : 0, sj ? sj->shapeanimdobj : 0, flags);
        }
    }
}

void efJObjAddAnimAll(HSD_JObj* jobj, HSD_AnimJoint* ajoint, HSD_MatAnimJoint* mjoint, HSD_ShapeAnimJoint* sjoint, u32 flags) {
    HSD_JObj* jp;
    HSD_AnimJoint* aj;
    HSD_MatAnimJoint* mj;
    HSD_ShapeAnimJoint* sj;

    if (jobj != 0) {
        efJObjAddAnim(jobj, ajoint, mjoint, sjoint, flags);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            jp = jobj->child;
            aj = ajoint != 0 ? ajoint->child : 0;
            mj = mjoint != 0 ? mjoint->child : 0;
            sj = sjoint != 0 ? sjoint->child : 0;
            while (jp != 0) {
                efJObjAddAnimAll(jp, aj, mj, sj, flags);
                jp = jp->next;
                aj = aj != 0 ? aj->next : 0;
                mj = mj != 0 ? mj->next : 0;
                sj = sj != 0 ? sj->next : 0;
            }
        }
    }
}

/* each of these stays a call in its caller */
#pragma auto_inline off

s32 efModelReqAnimByFlags(HSD_GObj* gobj, s32 idx, u32 flags, f32 f) {
    HSD_JObj* j;
    EfUser* eup;
    EfModel* model;
    eup = gobj->user_data;
    j = gobj->hsd_obj;
    model = efGetModelData(eup->kind);
    if (model == NULL) {
        __assert("efanime.c", 0xC8, "model");
    }
    if ((model->animjoint != NULL && model->animjoint[idx] != NULL) || (model->matanim_joint != NULL && model->matanim_joint[idx] != NULL) ||
        (model->shapeanim_joint != NULL && model->shapeanim_joint[idx] != NULL)) {
        if (eup->anim_proc == NULL) {
            eup->anim_proc = HSD_GObj_SetupProc(gobj, efModelAnimProc, 1);
        }
        if (eup->ep != NULL) {
            efSetCurrentGroup(eup->ep->group);
        }
        eup->anim_index = idx;
        efJObjAddAnimAll(j, model->animjoint ? model->animjoint[idx] : NULL, model->matanim_joint ? model->matanim_joint[idx] : NULL,
                    model->shapeanim_joint ? model->shapeanim_joint[idx] : NULL, flags);
        HSD_JObjReqAnimAllByFlags(j, flags, f);
        efClearCurrentGroup();
        return 1;
    }
    return 0;
}

static void efModelReqAnim(HSD_GObj* g, s32 idx, f32 f) {
    efModelReqAnimByFlags(g, idx, 0x7FF, f);
}

void efReqAnim(EfObj* ep, s32 idx, f32 f) {
    if (ep != NULL && ep->is_model) {
        EfUser* eup = ep->u.gobj->user_data;
        eup->anim_index = idx;
        efModelReqAnim(eup->gobj, idx, f);
    }
}

void efResetModel(EfObj* ep) {
    if (ep != NULL && ep->is_model) {
        void* jobj;
        HSD_GObjObjectRemove(ep->u.gobj);
        jobj = efLoadModelJoint(ep->kind);
        if (jobj == NULL) {
            __assert("efanime.c", 0x13B, "jobj");
        }
        GObj_AddObject(ep->u.gobj, HSD_GObj_JObjKind, jobj);
    }
}

#pragma auto_inline reset

void efSetAnimLoop(EfObj* ep)
{
    if (ep != NULL && ep->is_model) {
        JObj_SetAllAOBJLoopByFlags(ep->u.gobj->hsd_obj, 0xFFFF);
    }
}

/* 1 unless the effect model still has an AObj that is playing (efModelFindAnimCb stores the first one it
 * finds and long-jumps out of the walk). */
s32 efModelIsAnimEnd(HSD_GObj* gobj)
{
    void* jobj = gobj->hsd_obj;
    HSD_AObj* aobj = NULL;

    if (__setjmp(efModelAnimEndJmpBuf) == 0) {
        HSD_ForeachAnim(jobj, 6, 0xFFFF, efModelFindAnimCb, 2, &aobj);
    }
    if (aobj != NULL && (HSD_AObjGetFlags(aobj) & 0x60000000) == 0) {
        return 0;
    }
    return 1;
}

void efModelSetAnimRate(HSD_GObj* gobj, f32 rate)
{
    HSD_ForeachAnim(gobj->hsd_obj, 6, 0xFFFF, HSD_AObjSetRate, 1, rate);
}

void efSetAnimRate(EfObj* ep, f32 rate)
{
    if (ep != NULL && ep->is_model) {
        efModelSetAnimRate(ep->u.gobj, rate);
    }
}

void efModelSetAnimFrame(HSD_GObj* gobj, f32 frame)
{
    HSD_JObj* jobj = gobj->hsd_obj;
    HSD_JObjReqAnimAllByFlags(jobj, 0x7FF, frame);
    HSD_JObjAnimAll(jobj);
}

/* The end frame of the effect model's first AObj (efModelFindAnimCb long-jumps out with it), else 0. */
f32 efModelGetAnimEndFrame(HSD_GObj* gobj)
{
    void* jobj = gobj->hsd_obj;
    HSD_AObj* aobj;

    aobj = NULL;
    if (__setjmp(efModelAnimEndJmpBuf) == 0) {
        HSD_ForeachAnim(jobj, 6, 0xFFFF, efModelFindAnimCb, 2, &aobj);
    }
    if (aobj != NULL) {
        return HSD_AObjGetEndFrame(aobj);
    }
    return 0.0f;
}
