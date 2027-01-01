#include "types.h"
#include "game/vcwork.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/machine.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbanim.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/dobj.h"

void vcSetJointAnimFrame(VcWork* r, f32 frame) {
    s32 i;
    for (i = 0; i < r->data->model->joint_num; i++) {
        VcJoint* p = &r->joints[i];
        HSD_JObj* j = p->jobj;
        if (!p->anim_flags.in_anim_set) {
            HSD_AObj* a = j->aobj;
            if (a != NULL) {
                HSD_AObjSetCurrentFrame(a, frame);
            }
        }
    }
}

#undef HSD_JObjSetMtxDirty

/* a plain static: the original pools its 0.0f before scaleIt's 1.0f, which vcAdvanceMotion expands first */
static f32 findFrame(VcWork* o)
{
    s32 i;
    for (i = 0; i < o->data->model->joint_num; i++) {
        VcJoint* pt = &o->joints[i];
        HSD_JObj* j = pt->jobj;
        if (!pt->anim_flags.in_anim_set && j->aobj != NULL) {
            return HSD_AObjGetCurrFrame(j->aobj);
        }
    }
    return (0.0f);
}

static inline void update(VcWork* o)
{
    s32 i;
    for (i = 0; i < o->data->model->joint_num; i++) {
        VcJoint* pt = &o->joints[i];
        if (!pt->anim_flags.in_anim_set) {
            JObj_Anim(pt->jobj);
        } else {
            HSD_JObjCheckDepend(pt->jobj);
        }
    }
}

static inline void scaleIt(VcWork* o)
{
    f32 s = 1.0f / (o->model_scale * o->param.model_scale);
    HSD_JObj* jobj = o->joints[4].jobj;
    Vec3 v;
    HSD_JObjGetTranslation(jobj, &v);
    v.x *= s;
    v.y *= s;
    v.z *= s;
    HSD_JObjSetTranslate(jobj, &v);
}

void vcAdvanceMotion(VcWork* o, VcMotion* a) {
    VcKindAnim* r;
    f32 f;

    if (a->id == -1) {
        return;
    }
    r = a->anim;
    if (r->desc != NULL && a->anim_on) {
        HSD_AObjInitEndCallBack();
        update(o);
        if (a->anim->var_unscale_pos) {
            scaleIt(o);
        }
        HSD_AObjInvokeCallBacks();
        f = findFrame(o);
    } else {
        f = a->frame + a->rate;
        if (r->loop && f >= a->end) {
            f -= a->end;
        }
    }
    if (r->loop) {
        if (f < a->frame) {
            a->var_wrapped = 1;
            if (r->wrap_ofs) {
                a->wrap_frames = a->wrap_frames + (a->frame + a->rate);
            }
        } else {
            a->var_wrapped = 0;
        }
    } else {
        if (f >= a->end) {
            a->ended = 1;
        }
    }
    a->frame = f;
}

void vcUpdateAnim(VcWork* p, VcMotion* m) {
    vcAdvanceMotion(p, m);
    vcRunFrameCommands(p, m);
}

void vcAddJointAnims(VcWork* o, FigaTree* d, struct HSD_MatAnimJoint* anim) {
    s32 x;
    s32 i;
    i = x = 0;
    if (d != NULL) {
        s8* idx = d->nodes;
        FigaTrack* p = d->tracks;
        while (*idx != -1) {
            HSD_JObj* j = o->joints[i].jobj;
            lbAnim_AddTracks(j, d, p, *idx);
            HSD_JObjAddAnim(j, NULL, anim, NULL);
            p += *idx;
            i++;
            idx++;
            if (anim != NULL) {
                lbNextMatAnimJoint(&anim, &x);
            }
        }
    } else {
        while (anim != NULL) {
            HSD_JObjAddAnim(o->joints[i].jobj, NULL, anim, NULL);
            i++;
            lbNextMatAnimJoint(&anim, &x);
        }
    }
}

void vcSetMotionRate(VcWork* o, VcMotion* a, f32 rate) {
    s32 i;
    if (a->anim_on) {
        for (i = 0; i < o->data->model->joint_num; i++) {
            VcJoint* p = &o->joints[i];
            HSD_JObj* j = p->jobj;
            if (!p->anim_flags.in_anim_set) {
                HSD_AObj* ao = j->aobj;
                if (ao != NULL) {
                    HSD_AObjSetRate(ao, rate);
                }
            }
        }
    }
    a->rate = rate;
}

f32 vcGetAnimFrames(VcWork* p, s32 idx) {
    return lbAnim_GetFrames(stc_vcDataKind[p->kind]->anim[idx].desc);
}

void vcAnimSet_Clear(VcWork* o, VcAnimSet* a) {
    int i;
    a->n_tobj = 0;
    a->n_mobj = 0;
    for (i = 0; i < o->data->model->joint_num; i++) {
        a->jobj_aobj[i] = NULL;
    }
    for (i = 0; i < 30; i++) {
        a->mobj[i] = NULL;
        a->mobj_aobj[i] = NULL;
    }
    for (i = 0; i < 30; i++) {
        a->mobj[i] = NULL;
        a->tobj_aobj[i] = NULL;
    }
}

static inline HSD_DObj* DObjGetNext(HSD_DObj* d) {
    HSD_DObj* r;
    if (d) {
        r = d->next;
    } else {
        r = NULL;
    }
    return r;
}

void vcAnimSet_Store(VcWork* o, VcAnimSet* a) {
    s32 n0;
    s32 n1;
    s32 i;
    n0 = n1 = 0;
    for (i = 0; i < o->data->model->joint_num; i++) {
        HSD_JObj* j = o->joints[i].jobj;
        if (j != NULL) {
            HSD_DObj* d;
            a->jobj_aobj[i] = j->aobj;
            j->aobj = NULL;
            for (d = HSD_JObjGetDObj(j); d != NULL; d = DObjGetNext(d)) {
                HSD_MObj* m = HSD_DObjGetMObj(d);
                if (m != NULL) {
                    HSD_TObj* t;
                    HSD_AObj* ao = m->aobj;
                    a->mobj[n0] = m;
                    a->mobj_aobj[n0] = ao;
                    m->aobj = NULL;
                    n0++;
                    for (t = HSD_MObjGetTObj(m); t != NULL; t = HSD_TObjGetNext(t)) {
                        HSD_AObj* ao2 = t->aobj;
                        a->tobj[n1] = t;
                        a->tobj_aobj[n1] = ao2;
                        t->aobj = NULL;
                        n1++;
                    }
                }
            }
        }
    }
    a->n_mobj = n0;
    a->n_tobj = n1;
}

void vcAnimSet_Anim(VcWork* o, VcAnimSet* a) {
    s32 i;
    for (i = 0; i < a->n_mobj; i++) {
        if (a->mobj[i] != NULL && a->mobj_aobj[i] != NULL) {
            MObj_Anim(a->mobj[i]);
        }
    }
    for (i = 0; i < a->n_tobj; i++) {
        if (a->tobj[i] != NULL && a->tobj_aobj[i] != NULL) {
            HSD_TObjAnim(a->tobj[i]);
        }
    }
}

void vcAnimSet_ReqAnim(VcWork* o, VcAnimSet* a, f32 f) {
    s32 i;
    for (i = 0; i < a->n_mobj; i++) {
        if (a->mobj[i] != NULL && a->mobj_aobj[i] != NULL) {
            HSD_AObjReqAnim(a->mobj[i]->aobj, f);
        }
    }
    for (i = 0; i < a->n_tobj; i++) {
        if (a->tobj[i] != NULL && a->tobj_aobj[i] != NULL) {
            HSD_AObjReqAnim(a->tobj[i]->aobj, f);
        }
    }
}

void vcAnimSet_Remove(VcWork* o, VcAnimSet* a) {
    s32 i;
    for (i = 0; i < o->data->model->joint_num; i++) {
        HSD_JObj* j = o->joints[i].jobj;
        if (a->jobj_aobj[i] != NULL) {
            j->aobj = NULL;
            HSD_AObjRemove(a->jobj_aobj[i]);
        }
    }
    for (i = 0; i < a->n_mobj; i++) {
        HSD_MObj* m = a->mobj[i];
        if (a->mobj_aobj[i] != NULL) {
            m->aobj = NULL;
            HSD_AObjRemove(a->mobj_aobj[i]);
        }
    }
    for (i = 0; i < a->n_tobj; i++) {
        HSD_TObj* t = a->tobj[i];
        if (a->tobj_aobj[i] != NULL) {
            t->aobj = NULL;
            HSD_AObjRemove(a->tobj_aobj[i]);
        }
    }
}

static inline void removeAnims(VcWork* o) {
    s32 i;
    for (i = 0; i < o->data->model->joint_num; i++) {
        VcJoint* pt = &o->joints[i];
        if (!pt->anim_flags.in_anim_set) {
            HSD_JObjRemoveAnimByFlags(pt->jobj, 1);
        }
    }
}

static inline void iter(VcWork* o) {
    s32 x;
    HSD_Joint* it;
    s32 i;
    s32 k;
    x = k = 0;
    it = o->joint_desc;
    for (; k < 4; k++) {
        lbNextJoint(&it, &x);
    }
    i = 4;
    while (it != NULL) {
        VcJoint* pt = &o->joints[i];
        if (!pt->anim_flags.in_anim_set) {
            lbCopyJointSRT(pt->jobj, it);
        }
        i++;
        lbNextJoint(&it, &x);
    }
}

static inline void addAnim(VcWork* o, FigaTree* d, struct HSD_MatAnimJoint* anim) {
    s32 x;
    s32 i;
    i = x = 0;
    if (d != NULL) {
        s8* idx = d->nodes;
        FigaTrack* p = d->tracks;
        while (*idx != -1) {
            VcJoint* pt = &o->joints[i];
            HSD_JObj* j = pt->jobj;
            if (!pt->anim_flags.in_anim_set) {
                lbAnim_AddTracks(j, d, p, *idx);
            }
            HSD_JObjAddAnim(j, NULL, anim, NULL);
            p += *idx;
            i++;
            idx++;
            if (anim != NULL) {
                lbNextMatAnimJoint(&anim, &x);
            }
        }
    } else {
        while (anim != NULL) {
            HSD_JObjAddAnim(o->joints[i].jobj, NULL, anim, NULL);
            i++;
            lbNextMatAnimJoint(&anim, &x);
        }
    }
}

static inline void play(VcWork* o, VcKindAnim* r, f32 frame, f32 rate) {
    HSD_JObj* jobj = o->joints[0].jobj;
    iter(o);
    addAnim(o, r->desc, NULL);
    HSD_JObjReqAnimAllByFlags(jobj, 1, frame);
    if (r->loop) {
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFB7F);
    }
    JObj_SetAllAOBJRateByFlags(jobj, 0xFB7F, rate);
}

static inline void load(VcWork* o, VcMotion* a, f32 frame, f32 rate) {
    VcKindAnim* r;
    a->anim = &stc_vcDataKind[o->kind]->anim[a->id];
    r = a->anim;
    a->rate = rate;
    if (a->anim_on) {
        removeAnims(o);
    }
    if (r->desc != NULL) {
        if (a->anim_on) {
            play(o, r, frame, rate);
        }
        a->end = lbAnim_GetFrames(r->desc);
    } else {
        a->end = -1.0f;
    }
}

void vcSetMotion(VcWork* o, VcMotion* a, s32 id, f32 frame, f32 rate) {
    s32 (*fp)(VcWork*, s32);

    fp = vcKindDescTable[o->kind]->get_motion_id;
    if (fp != NULL) {
        a->id = fp(o, id);
    } else {
        a->id = id;
    }
    if (a->id != -1) {
        load(o, a, frame, rate);
        a->ended = a->wrap_frames = 0.0f;
        a->frame = frame - rate;
        a->wrap_frames = 0.0f;
        vcAdvanceMotion(o, a);
        vcSetFrameCommandStream(o, a);
        vcRunFrameCommands(o, a);
        if (!a->anim->no_first_step && !a->anim->loop) {
            vcUpdateAnim(o, a);
        }
    } else {
        a->anim = NULL;
        if (a->anim_on) {
            removeAnims(o);
            iter(o);
        }
        vcResetScript(o, a);
    }
}

void vcInitMotion(VcWork* o, VcMotion* a) {
    a->id = -1;
    a->anim_on = 1;
    a->ended = a->wrap_frames = 0.0f;
    a->rate = a->wrap_frames = a->frame = 0.0f;
    vcResetScript(o, a);
}

void vcEnableMotionAnim(VcWork* o, VcMotion* a) {
    VcKindAnim* r;
    a->anim_on = 1;
    if (a->id != -1) {
        r = a->anim;
        if (r->desc != NULL) {
            play(o, r, a->frame, a->rate);
            vcAdvanceMotion(o, a);
        }
    }
}

void vcDisableMotionAnim(VcMotion* m) {
    m->anim_on = 0;
}
