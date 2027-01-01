#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbkdtree.h"
#include "game/lbquake.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/jobj.h"
#include "msl/trig_inline.h"
#include "game/vecinline.h"

LbQuakeGlobal lbQuakeGlobal;

void lbQuakeInit(void) {
    HSD_GObj* gobj;

    HSD_ObjAllocInit(&lbQuakeGlobal.src_alloc, 0x78, 4);
    HSD_ObjAllocSetNumLimit(&lbQuakeGlobal.src_alloc, 0x100);
    HSD_ObjAllocEnableNumLimit(&lbQuakeGlobal.src_alloc);
    HSD_ObjAllocInit(&lbQuakeGlobal.listener_alloc, 0x78, 4);
    HSD_ObjAllocSetNumLimit(&lbQuakeGlobal.listener_alloc, 0x20);
    HSD_ObjAllocEnableNumLimit(&lbQuakeGlobal.listener_alloc);
    lbQuakeGlobal.listeners = NULL;
    lbQuakeGlobal.orphans = NULL;
    lbQuakeGlobal.srcs = NULL;
    lbQuakeGlobal.src_serial = 1;
    lbQuakeGlobal.listener_serial = 1;
    gobj = (void*)GObj_Create(0x19, 0x10, 0);
    if (gobj != NULL) {
        HSD_GObj_SetupProc(gobj, lbQuakeProc, 0xB);
    }
}

void lbQuakeRemoveSrc(LbQuakeListener* listener, u32 id) {
    LbQuakeSrc* p;
    LbQuakeSrc* prev;
    LbQuakeSrc* q2;
    LbQuakeSrc* q;
    LbQuakeSrc* r2;
    LbQuakeSrc* r;

    if (listener != NULL) {
        for (p = listener->children, prev = NULL; p != NULL; prev = p, p = p->sibling) {
            if (p->id == id) {
                if (prev != NULL) {
                    prev->sibling = p->sibling;
                } else {
                    listener->children = p->sibling;
                }
                break;
            }
        }
    } else {
        for (r2 = NULL, r = lbQuakeGlobal.orphans; r != NULL; r2 = r, r = r->sibling) {
            if (r->id == id) {
                if (r2 != NULL) {
                    r2->sibling = r->sibling;
                } else {
                    lbQuakeGlobal.orphans = r->sibling;
                }
                break;
            }
        }
    }
    for (q2 = NULL, q = lbQuakeGlobal.srcs; q != NULL; q2 = q, q = q->next) {
        if (q->id == id) {
            if (q2 != NULL) {
                q2->next = q->next;
            } else {
                lbQuakeGlobal.srcs = q->next;
            }
            break;
        }
    }
    HSD_ObjFree(&lbQuakeGlobal.src_alloc, q);
}

void lbQuakeFreeSrc(u32 id) {
    lbQuakeRemoveSrc(lbQuakeFindListener(id >> 16), id);
}

void lbQuakeFreeListener(u32 id)
{
    LbQuakeListener* q;
    LbQuakeListener* p = lbQuakeGlobal.listeners;
    LbQuakeListener* prev = NULL;

    while (p != NULL) {
        if (p->id == id) {
            q = lbQuakeFindListener(id);
            if (q != NULL) {
                while (q->children != NULL) {
                    lbQuakeRemoveSrc(q, q->children->id);
                }
                q->children = NULL;
            }
            if (prev != NULL) {
                prev->next = p->next;
            } else {
                lbQuakeGlobal.listeners = p->next;
            }
            HSD_ObjFree(&lbQuakeGlobal.listener_alloc, p);
            return;
        }
        prev = p;
        p = p->next;
    }
}

/* The square root of lbQuakeProc / lbQuakeCreateOffsetSrc / lbQuakeSetSrcOffset, a plain static: compiled here, so its
 * 0.0f / 0.5 / 3.0 open the pool ahead of lbQuakeUpdateOsc's literals; inlined into the three callers and the
 * unreferenced copy stripped by mwld. */
static f32 my_sqrtf(f32 x) {
    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);
        volatile f32 v;
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        v = (f32)(x * guess);
        x = v;
    }
    return x;
}

s32 lbQuakeUpdateOsc(LbQuakeOsc* o, Vec3* out) {
    s32 wrap = 0;
    f32 ang;
    f32 t;

    o->rate += o->rate_accel;
    o->phase += o->rate;
    if (o->phase > 1.0f) {
        wrap = 1;
        o->phase = o->phase - 1.0f;
    } else if (o->phase < 0.0f) {
        wrap = 1;
        o->phase += 1.0f;
    }
    o->amp_vel += o->amp_accel;
    o->amp += o->amp_vel;
    if (wrap || o->restart) {
        o->from_x = o->to_x;
        o->from_y = o->to_y;
        if (o->var_random_dir) {
            ang = 6.283185307179586 * HSD_Randf();
            if (o->var_no_x) {
                o->to_x = 0.0f;
            } else {
                o->to_x = o->amp * lbQuake_cos(ang);
            }
            if (o->var_no_y) {
                o->to_y = 0.0f;
            } else {
                o->to_y = o->amp * lbQuake_sin(ang);
            }
        } else {
            if (o->var_no_x) {
                o->to_x = 0.0f;
            } else {
                o->to_x = o->from_x > 0.0f ? -o->amp : o->amp;
            }
            if (o->var_no_y) {
                o->to_y = 0.0f;
            } else {
                o->to_y = o->from_y > 0.0f ? -o->amp : o->amp;
            }
        }
        if (o->restart) {
            o->restart = 0;
        } else {
            o->var_first_swing = 0;
        }
    }
    if (o->var_first_swing) {
        t = lbQuake_sin(3.141592653589793 * o->phase - 1.5707963267948966);
    } else {
        t = lbQuake_sin(3.141592653589793 * o->phase - 1.5707963267948966);
        t = 0.5f * t + 0.5f;
    }
    if (o->var_square) {
        if (t > o->square_threshold) {
            t = 1.0f;
        } else {
            t = 0.0f;
        }
    }
    out->x = floatLerp(o->from_x, o->to_x, t);
    out->y = floatLerp(o->from_y, o->to_y, t);
    out->z = o->amp;
    return 0;
}

static inline f32 sinQ(f32 x, f64 h)
{
    if (x <= 0.7853981633974483) {
        return sinPoly(x);
    }
    return cosPoly(h - x);
}

static inline f32 sinH(f32 x)
{
    f64 h = 1.5707963267948966;
    if (x <= h) {
        return sinQ(x, h);
    }
    return sinQ((f32)(3.141592653589793 - x), h);
}

f32 lbQuake_sin(f32 x) {
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

f32 lbQuake_cos(f32 x) {
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

/* A quake source shaken down to rest (end mode 2: offset length below 0.0001). A plain static, compiled here, so its
 * 0.0001f is pooled ahead of lbQuakeUpdateListener's 40 / 500 / -1 / 460 (as in the DOL); auto-inlined into
 * lbQuakeProc, the copy stripped by mwld. */
static BOOL isAtRest(LbQuakeSrc* e) {
    return e->offset.z < 0.0001f;
}

static inline f32 update(LbQuakeListener* l, LbQuakeSrc* o) {
    Vec3 v;
    f32 att;
    f32 d;

    if (o->no_pos != 0) {
        att = 1.0f;
    } else {
        d = PSVECDistance(&l->pos, &o->pos);
        if (d < 40.0f) {
            att = 1.0f;
        } else if (d > 500.0f) {
            att = 0.0f;
        } else {
            att = -1.0f * ((d - 40.0f) / 460.0f) + 1.0f;
        }
    }
    v.x = o->scale_x * (o->offset.x * att);
    v.y = o->scale_y * (o->offset.y * att);
    v.z = o->offset.z * att * (o->scale_x > o->scale_y ? o->scale_x : o->scale_y);
    l->vol = v;
    if (o->no_vol2 != 0) {
        l->vol2.x = 0.0f;
        l->vol2.y = 0.0f;
        l->vol2.z = 0.0f;
    } else {
        l->vol2 = v;
    }
    return v.z;
}

void lbQuakeUpdateListener(LbQuakeListener* l) {
    LbQuakeSrc* o;
    s32 prio;
    f32 res;

    l->src_num = 0;
    if (l->enabled != 0) {
        res = 0.0f;
        prio = 0;
        for (o = l->children; o != NULL; o = o->sibling) {
            if (prio < o->prio || prio == o->prio) {
                prio = o->prio;
                res = update(l, o);
            }
            l->src_num++;
        }
        /* the orphan list is linked through sibling (lbQuakeCreateSrc) but walked through next here */
        for (o = lbQuakeGlobal.orphans; o != NULL; o = o->next) {
            if (prio < o->prio || prio == o->prio) {
                prio = o->prio;
                res = update(l, o);
            }
            l->src_num++;
        }
        l->magnitude = res;
        return;
    }
    l->vol.x = 0.0f;
    l->vol.y = 0.0f;
    l->vol.z = 0.0f;
    l->vol2.x = 0.0f;
    l->vol2.y = 0.0f;
    l->vol2.z = 0.0f;
    l->magnitude = 0.0f;
}

static inline f32 __ir5(f32 v) { return v; }
void lbQuakeProc(HSD_GObj* gobj)
{
    f32 c;
    s32 done;
    f32 a;
    f32 len;
    HSD_JObj* jobj;
    LbQuakeListener* n;
    f32 x;
    LbQuakeSrc* e;
    f32 y;
    LbQuakeSrc* next;

    for (e = lbQuakeGlobal.srcs; e != NULL; e = next) {
        next = e->next;
        done = 0;
        if (e->kind == 3) {
            jobj = e->u.owner->hsd_obj;
            a = HSD_JObjGetScaleX(jobj);
            x = __ir5(HSD_JObjGetTranslationX(jobj) * __ir5(a));
            c = HSD_JObjGetScaleY(jobj);
            y = HSD_JObjGetTranslationY(jobj) * __ir5(c);
            e->offset.x = x;
            e->offset.y = y;
            len = my_sqrtf(x * x + y * y);
            e->offset.z = len;
        } else if (e->kind == 1) {
            if (lbQuakeUpdateOsc(&e->u.osc, &e->offset)) {
                done = 1;
            }
        } else if (e->kind == 2) {
            e->offset = e->u.v;
        }
        if (e->cb != NULL && e->cb(e)) {
            done = 1;
        }
        e->frame++;
        if (e->end_mode == 1) {
            if (e->frame >= e->duration) {
                done = 1;
            }
        } else if (e->end_mode == 2) {
            if (isAtRest(e)) {
                done = 1;
            }
        } else if (e->end_mode == 4) {
            if (e->kind != 3 || e->u.owner == NULL || !JObj_IsAObjPlaying(e->u.owner->hsd_obj)) {
                done = 1;
            }
        }
        if (done) {
            lbQuakeRemoveSrc(lbQuakeFindListener(e->id >> 16), e->id);
        }
    }
    for (n = lbQuakeGlobal.listeners; n != NULL; n = n->next) {
        lbQuakeUpdateListener(n);
    }
}

LbQuakeListener* lbQuakeCreateListener(void) {
    LbQuakeListener* p = HSD_ObjAlloc(&lbQuakeGlobal.listener_alloc);
    if (p != NULL) {
        LbQuakeGlobal* g = &lbQuakeGlobal;
        p->next = g->listeners;
        g->listeners = p;
        if (++g->listener_serial == 0) {
            g->listener_serial++;
        }
        p->id = g->listener_serial;
        p->x18 = 0;
        p->enabled = 1;
        p->children = NULL;
        p->scale_x = 1.0f;
        p->scale_y = 1.0f;
        p->vol.x = 0.0f;
        p->vol.y = 0.0f;
        p->vol.z = 0.0f;
        p->vol2.x = 0.0f;
        p->vol2.y = 0.0f;
        p->vol2.z = 0.0f;
        p->src_num = 0;
        p->magnitude = 0.0f;
    }
    return p;
}

LbQuakeSrc* lbQuakeCreateSrc(LbQuakeListener* parent, s16 prio, s8 end_mode, s16 duration, Vec3* pos,
                        s32 (*cb)(LbQuakeSrc*), f32 scale_x, f32 scale_y) {
    LbQuakeSrc* p = HSD_ObjAlloc(&lbQuakeGlobal.src_alloc);
    if (p != NULL) {
        LbQuakeGlobal* g = &lbQuakeGlobal;
        if (++g->src_serial == 0) {
            g->src_serial++;
        }
        if (parent != NULL) {
            p->id = (parent->id << 16) | g->src_serial;
        } else {
            p->id = g->src_serial;
        }
        g = &lbQuakeGlobal;
        p->next = g->srcs;
        g->srcs = p;
        if (parent != NULL) {
            p->sibling = parent->children;
            parent->children = p;
        } else {
            p->sibling = g->orphans;
            g->orphans = p;
        }
        p->kind = 0;
        p->end_mode = end_mode;
        p->prio = prio;
        p->frame = 0;
        p->duration = duration;
        p->cb = cb;
        p->scale_x = scale_x;
        p->scale_y = scale_y;
        p->offset.x = 0.0f;
        p->offset.y = 0.0f;
        p->offset.z = 0.0f;
        p->no_vol2 = 0;
        if (pos != NULL) {
            p->pos = *pos;
            p->no_pos = 0;
        } else {
            p->no_pos = 1;
        }
    }
    return p;
}

/* a joint-following source (kind 3) */
s32 lbQuakeCreateJointSrc(LbQuakeListener* parent, s16 prio, s8 end_mode, s16 duration, HSD_GObj* owner, Vec3* pos,
                s32 (*cb)(LbQuakeSrc*), f32 scale_x, f32 scale_y) {
    LbQuakeSrc* p;
    if (owner != NULL) {
        p = lbQuakeCreateSrc(parent, prio, end_mode, duration, pos, cb, scale_x, scale_y);
        if (p != NULL) {
            p->kind = 3;
            p->u.owner = owner;
            return p->id;
        }
        return 0;
    }
    return 0;
}

/* a fixed-offset source (kind 2): offset (x, y) and its length (as lbQuakeSetSrcOffset) */
s32 lbQuakeCreateOffsetSrc(LbQuakeListener* parent, s16 prio, f32 x, f32 y) {
    f32 len;
    LbQuakeSrc* p = lbQuakeCreateSrc(parent, prio, 3, 0, NULL, 0, 1.0f, 1.0f);
    if (p != NULL) {
        p->kind = 2;
        p->u.v.x = x;
        p->u.v.y = y;
        len = my_sqrtf(x * x + y * y);
        p->u.v.z = len;
        return p->id;
    }
    return 0;
}

s32 lbQuakeSetSrcOffset(u32 id, f32 x, f32 y) {
    f32 len;
    LbQuakeSrc* p = lbQuakeFindSrc(id);
    if (p != NULL && p->kind == 2) {
        p->u.v.x = x;
        p->u.v.y = y;
        len = my_sqrtf(x * x + y * y);
        p->u.v.z = len;
        return 1;
    }
    return 0;
}

void fn_lbQuakeSetNoVol2(u32 id, s32 no_vol2) {
    LbQuakeSrc* p = lbQuakeFindSrc(id);
    if (p != NULL) {
        p->no_vol2 = no_vol2;
    }
}

void lbQuakeSetSrcScale(u32 id, f32 scale_x, f32 scale_y) {
    LbQuakeSrc* p = lbQuakeFindSrc(id);
    if (p != NULL) {
        p->scale_x = scale_x;
        p->scale_y = scale_y;
    }
}

void lbQuakeSetSrcPos(u32 id, Vec3* pos) {
    LbQuakeSrc* p = lbQuakeFindSrc(id);
    if (p != NULL) {
        if (pos != NULL) {
            p->pos = *pos;
            p->no_pos = 0;
        } else {
            p->no_pos = 1;
        }
    }
}
