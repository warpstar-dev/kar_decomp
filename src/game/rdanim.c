#include "types.h"
#include "msl/math.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/rdwork.h"
#include "game/lbairride.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/lbanim.h"
#include "game/mpcoll.h"

/* Rider model animation, texture animation and motion lookup. */

static inline f32 getFrame(RdWork* p)
{
    s32 i;
    HSD_AObj* aobj;
    for (i = 0; i < p->data->model->part_num; i++) {
        RdPart* e = &p->parts[i];
        if (e->used) {
            aobj = e->jobj->aobj;
            if (aobj != NULL) {
                return HSD_AObjGetCurrFrame(aobj);
            }
        }
    }
    return 0.0f;
}

void Rider_AdvanceAnim(RdWork* r) {
    if (r->motion_id != -1) {
        RdMotionDesc* in = r->motion_desc;
        if (in->figatree != 0) {
            HSD_JObj* jobj = r->parts[0].jobj;
            HSD_JObjClearFlagsAll(jobj, 0x20000);
            JObj_AnimAll(jobj);
            if (in->wrap_ofs) {
                if (getFrame(r) < r->anim_frame) {
                    r->anim_frame_ofs += r->anim_frame + r->anim_rate;
                }
            }
            r->anim_frame = getFrame(r);
        } else {
            r->anim_frame += r->anim_rate;
        }
    }
}

static inline RdMotionDesc* getDesc(RdMotionDesc* v) { return v; }

static inline void advanceAnim(RdWork* p) {
    HSD_JObj* jobj;
    RdMotionDesc* info;
    info = getDesc(p->motion_desc);
        if (info->figatree != NULL) {
            jobj = p->parts->jobj;
            HSD_JObjClearFlagsAll(jobj, 0x20000);
            JObj_AnimAll(jobj);
            if (info->wrap_ofs) {
                if (getFrame(p) < p->anim_frame) {
                    p->anim_frame_ofs = p->anim_frame_ofs + (p->anim_frame + p->anim_rate);
                }
            }
            p->anim_frame = getFrame(p);
        } else {
            p->anim_frame = p->anim_frame + p->anim_rate;
        }
}

void Rider_AdvanceAnimAndScript(RdWork* p)
{

    if (p->motion_id != -1) {
        advanceAnim(p);
    }
    Rider_RunFrameCommands(p);
}

void Rider_RemoveJObjAnim(HSD_JObj* jobj) {
    HSD_JObjRemoveAnimAllByFlags(jobj, 1);
}

static inline void applyAnim(RdWork* r, RdMotionDesc* res, HSD_JObj* jobj, f32 frame, f32 rate) {
    u32 m;
    FigaTree* desc;
    s8* seq;
    FigaTrack* data;
    u32 mask;
    s32 i;

    i = 0;
    desc = res->figatree;
    seq = desc->nodes;
    data = desc->tracks;
    mask = r->motion_desc->part_mask;
    while (*seq != -1) {
        while (!r->parts[i].used) {
            i++;
        }
        while (TRUE) {
            if (!r->parts[i].is_branch) {
                break;
            }
            m = Rider_GetBranchBit(r, i);
            if (m == 0 || (m & mask)) {
                break;
            }
            i++;
        }
        if (!r->parts[i].no_anim) {
            lbAnim_AddTracks(r->parts[i].jobj, desc, data, *seq);
        }
        data += *seq;
        seq++;
        i++;
    }
    HSD_JObjReqAnimAllByFlags(jobj, 1, frame);
    if (res->loop) {
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFB7F);
    }
    JObj_SetAllAOBJRateByFlags(jobj, 0xFB7F, rate);
}

void Rider_StartAnim(RdWork* r, f32 frame, f32 rate) {
    HSD_JObj* jobj;
    RdMotionDesc* res;

    res = r->motion_desc;
    jobj = r->parts[0].jobj;
    r->anim_rate = rate;
    HSD_JObjRemoveAnimAllByFlags(jobj, 1);
    if (res->figatree != NULL) {
        Rider_ResetPartsToDesc(r, 1, r->joint_desc->child);
        applyAnim(r, res, jobj, frame, rate);
    }
    r->anim_frame = frame - rate;
    r->anim_frame_ofs = 0.0f;
}

s32 Rider_CheckAnimationEnd(RdWork* rider) {
    s32 i;
    for (i = 0; i < rider->data->model->part_num; i++) {
        RdPart* p = &rider->parts[i];
        if (p->used) {
            if (JObj_IsAObjPlaying(p->jobj)) {
                return 0;
            }
        }
    }
    return 1;
}

s32 Rider_IsAnimRewinded(RdWork* r) {
    s32 i;
    for (i = 0; i < r->data->model->part_num; i++) {
        RdPart* p = &r->parts[i];
        if (p->used) {
            if (JObj_IsAObjRewinded(p->jobj)) {
                return 1;
            }
        }
    }
    return 0;
}

static inline void animTObjs(s32 frame, RdTexList* list, RdWork* rd)
{
    u32 i;
    HSD_TObj* t;
    for (i = 0; i < list->count; i++) {
        t = rd->tobjs[list->idx[i]];
        HSD_AObjReqAnim(t->aobj, (f32)frame);
        HSD_TObjAnim(t);
    }
}
void RiderKirby_SetFaceTexture(RdWork* rd, s32 idx, s32 face) {
    s32 frame;

    if (rd->tex_locked) {
        return;
    }
    if (face == rd->tex_slots[idx].cur) {
        return;
    }
    frame = face + rd->tex_slots[idx].base;
    animTObjs(frame, &rd->data->model->tex_lists.lists[idx], rd);
    rd->tex_slots[idx].cur = face;
    rd->tex_dirty = 1;
}

void RiderKirby_SetMaterialColor(RdWork* rd, s32 i, s32 v) {
    rd->tex_slots[i].req = v;
    rd->tex_dirty = 1;
}

void RiderKirby_SetMaterialColorAndUpdate(RdWork* rd, s32 idx, s8 frame) {
    RdTexList* ent;
    s32 old;
    u32 i;
    HSD_TObj* tobj;
    s32 f;

    rd->tex_slots[idx].base = frame;
    old = rd->tex_slots[idx].cur;
    rd->tex_slots[idx].cur = -1;
    if (!rd->tex_locked && old != rd->tex_slots[idx].cur) {
        { s8 fr = rd->tex_slots[idx].base; f = old + fr; }
        ent = &rd->data->model->tex_lists.lists[idx];
        animTObjs(f, ent, rd);
        rd->tex_slots[idx].cur = old;
        rd->tex_dirty = 1;
    }
}

void RiderKirby_ApplyModelTexture(RdWork* rd) {
    s32 i;
    for (i = 0; i < rd->data->model->tex_lists.count; i++) {
        if (rd->tex_slots[i].cur != rd->tex_slots[i].req) {
            RiderKirby_SetFaceTexture(rd, i, rd->tex_slots[i].req);
        }
    }
    rd->tex_dirty = 0;
}

void rdStopTexAnims(RdTexLists* l, RdModelTObjs* t) {
    u32 i;
    RdTexList* e;
    u32 j;
    for (i = 0; i < l->count; i++) {
        e = &l->lists[i];
        for (j = 0; j < e->count; j++) {
            HSD_AObjSetRate(t->list[e->idx[j]]->aobj, 0.0f);
        }
    }
}

static inline void setRate(RdTexLists* l, RdWork* rd) {
    u32 i;
    RdTexList* e;
    u32 j;
    for (i = 0; i < l->count; i++) {
        e = &l->lists[i];
        for (j = 0; j < e->count; j++) {
            HSD_AObjSetRate(rd->tobjs[e->idx[j]]->aobj, 0.0f);
        }
    }
}

void Rider_InitTexAnims(RdWork* rd) {
    u32 i;
    HSD_JObjAddAnimAll(rd->parts->jobj, NULL, rd->data->model->matanim, NULL);
    setRate(&rd->data->model->tex_lists, rd);
    for (i = 0; i < rd->data->model->tex_lists.count; i++) {
        rd->tex_slots[i].cur = -2;
        rd->tex_slots[i].base = 0;
        rd->tex_slots[i].req = -1;
    }
}

void Rider_LoadAnimSkeleton(RdWork* o) {
    o->anim_skeleton = rdLoadIntpJObj(o->joint_desc);
    o->x2A8 = o->x2A4 = 0.0f;
    Rider_SetupAnimSkeletonParts(o);
}

/* blends the rider's lean animation by |f|: anim `a` for f <= 0, `b` for f > 0; *cur caches the playing motion */
void Rider_ApplyDirectionalAnim(RdWork* rd, s32* cur, s32 a, s32 b, f32 f) {
    f64 t = __fabs(f);
    f32 af = (f32)t;

    if (af > 0.001f) {
        s32 motion;
        RdMotionId anim;
        anim = (f > 0.0f) ? b : a;
        motion = rdKindDescTable[rd->kind]->get_motion_id(rd, anim);

        if (motion != *cur) {
            Rider_StartSkeletonAnim(rd, motion, rd->anim_frame, 1.0f);
            HSD_JObjAnimAll(rd->anim_skeleton);
            *cur = motion;
        } else {
            HSD_JObjAnimAll(rd->anim_skeleton);
        }
        if (1.0f != af) {
            Rider_BlendSkeletonToParts(rd, 1, af, 1.0f - af);
        } else {
            Rider_CopySkeletonToParts(rd, 1);
        }
    } else {
        *cur = -1;
    }
}

static inline void applySkeletonAnim(RdWork* r, RdMotionDesc* res, HSD_JObj* jobj, f32 frame, f32 rate) {
    u32 m;
    FigaTree* desc;
    s8* seq;
    FigaTrack* data;
    u32 mask;
    s32 i;

    i = 0;
    desc = res->figatree;
    seq = desc->nodes;
    data = desc->tracks;
    mask = r->motion_desc->part_mask;
    while (*seq != -1) {
        while (!r->parts[i].used) {
            i++;
        }
        while (TRUE) {
            if (!r->parts[i].is_branch) {
                break;
            }
            m = Rider_GetBranchBit(r, i);
            if (m == 0 || (m & mask)) {
                break;
            }
            i++;
        }
        if (!r->parts[i].no_anim) {
            lbAnim_AddTracks(r->parts[i].anim_jobj, desc, data, *seq);
        }
        data += *seq;
        seq++;
        i++;
    }
    HSD_JObjReqAnimAllByFlags(jobj, 1, frame);
    if (res->loop) {
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFB7F);
    }
    JObj_SetAllAOBJRateByFlags(jobj, 0xFB7F, rate);
}

void Rider_StartSkeletonAnim(RdWork* r, s32 anim, f32 frame, f32 rate) {
    HSD_JObj* jobj;
    RdMotionDesc* res;

    jobj = r->anim_skeleton;
    res = Rider_GetMotionDesc(r, anim);
    HSD_JObjRemoveAnimAllByFlags(jobj, 1);
    Rider_ResetSkeletonToDesc(r, 1, r->joint_desc->child);
    applySkeletonAnim(r, res, jobj, frame, rate);
}

void Rider_ResetPartsToDesc(RdWork* r, s32 i, HSD_Joint* jobj) {
    s32 d = 0;
    while (jobj != NULL) {
        while (!r->parts[i].used) {
            i++;
        }
        lbCopyJointSRT(r->parts[i].jobj, jobj);
        i++;
        lbNextJoint(&jobj, &d);
    }
}

void Rider_ResetSkeletonToDesc(RdWork* r, s32 i, HSD_Joint* jobj) {
    s32 d = 0;
    while (jobj != NULL) {
        while (!r->parts[i].used) {
            i++;
        }
        lbCopyJointSRT(r->parts[i].anim_jobj, jobj);
        i++;
        lbNextJoint(&jobj, &d);
    }
}

void Rider_BlendSkeletonToParts(RdWork* r, s32 i, f32 x, f32 y) {
    for (; i < r->data->model->part_num; i++) {
        RdPart* p = &r->parts[i];
        if (p->used) {
            if (p->no_blend) {
                lbCopyJObjSRT(p->anim_jobj, p->jobj);
            } else {
                lbBlendJObjSRT(p->anim_jobj, p->jobj, p->jobj, x, y);
            }
        }
    }
}

void Rider_CopySkeletonToParts(RdWork* r, s32 i) {
    for (; i < r->data->model->part_num; i++) {
        RdPart* p = &r->parts[i];
        if (p->used) {
            lbCopyJObjSRT(p->anim_jobj, p->jobj);
        }
    }
}

BOOL Rider_IsAnimLoop(RdWork* rd) {
    return rd->motion_desc->loop != 0;
}

void Rider_SetAnimRate(RdWork* p, f32 rate) {
    HSD_ForeachAnim(p->parts[0].jobj, 6, 0xFB7F, HSD_AObjSetRate, 1, rate);
    HSD_ForeachAnim(p->anim_skeleton, 6, 0xFB7F, HSD_AObjSetRate, 1, rate);
    p->anim_rate = rate;
}

f32 Rider_GetMotionFrames(RdWork* p, s32 idx) {
    return lbAnim_GetFrames(Rider_GetMotionDesc(p, idx)->figatree);
}

RdMotionDesc* Rider_GetMotionDesc(RdWork* p, s32 idx) {
    RdMotionGroup* t = p->data->motion;
    s32 i = 0;
    RdMotionGroup* q = t;
    for (;;) {
        if (idx < q->num) {
            return &t[i].desc[idx];
        }
        idx -= q->num;
        q++;
        i++;
    }
}

static inline RdMotionDesc* lookup(RdMotionGroup* t, s32 idx) {
    RdMotionGroup* q = t;
    s32 i = 0;
    for (;;) {
        if (idx < q->num) {
            return &t[i].desc[idx];
        }
        idx -= q->num;
        q++;
        i++;
    }
}

static inline RdMotionDesc* lookup2(RdMotionGroup* t, s32 idx0) {
    RdMotionGroup* q = t;
    s32 idx = idx0;
    s32 i = 0;
    for (;;) {
        if (idx < q->num) {
            return &t[i].desc[idx];
        }
        idx -= q->num;
        q++;
        i++;
    }
}

void rdResolveSharedMotion(RdMotionGroup* t, s32 idx) {
    RdMotionDesc* it = lookup(t, idx);
    if (it->shared) {
        it->figatree = lookup2(t, it->shared_idx)->figatree;
    }
}
