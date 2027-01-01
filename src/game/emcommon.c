#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "msl/math_ppc.h"
#include "msl/string.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/random.h"
#include "game/emwork.h"
#include "game/lbvector.h"
#include "game/lbairride.h"
#include "game/vecinline.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"
#include "game/grzgene.h"
#include "game/hitcoll.h"
#include "game/clobject.h"
#include "game/enemy.h"
#include "game/rider.h"

void Enemy_ClearAccelAndVelocity(EmWork* p) {
    p->accel = var_emZeroVec;
    p->vel = var_emZeroVec;
}

void Enemy_SetVelAlongDir(EmWork* p, f32 s) {
    p->vel.x = p->dir.x * s;
    p->vel.y = p->dir.y * s;
    p->vel.z = p->dir.z * s;
}

void Enemy_SetOrientation(EmWork* p, Vec3* dir, Vec3* up) {
    Vec3 t;
    lbvector_NormalizeWithAxisFallback(up, &p->up);
    lbvector_NormalizeWithAxisFallback(dir, &p->dir);
    lbvector_CrossNormalize(&p->up, &p->dir, &t);
    lbvector_CrossNormalize(&t, &p->up, &p->dir);
}

void EventActor_SharedUpdate(EmWork* p) {
    JObj_SetOrientationMtx(p->gobj->hsd_obj, &p->dir, &p->up, &p->pos, p->scale);
}

void Enemy_ClampFallSpeed(EmWork* p, Vec3* accel, f32 max_fall_speed) {
    Vec3* n;
    Vec3* v;
    Vec3 t;
    Vec3 u;
    f32 d;
    f32 r;
    if (p->ground_or_air == 1) {
        if (lbvector_AngleBetween((Vec3*)(&p->gravity_dir), (Vec3*)(&p->vel)) < 1.5707964f) {
            n = (Vec3*)(&p->gravity_dir);
            v = (Vec3*)(&p->vel);
            r = p->attr.max_fall_speed;
            d = vlInner(n, v);
            if (d < -r) {
                t.x = n->x * d;
                t.y = n->y * d;
                t.z = n->z * d;
                u.x = v->x - t.x;
                u.y = v->y - t.y;
                u.z = v->z - t.z;
                t.x = n->x * r;
                t.y = n->y * r;
                t.z = n->z * r;
                v->x = u.x + t.x;
                v->y = u.y + t.y;
                v->z = u.z + t.z;
            }
        }
    }
}

static inline f32 absf(f32 x)
{
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

static inline void apply(EmWork* p, HSD_JObj* jobj, Vec3* pos, Vec3* d, Vec3* u)
{
    f32 s;
    HSD_JObjGetTranslation(jobj, pos);
    s = p->scale;
    pos->x = pos->x * s;
    pos->y = pos->y * s;
    pos->z = pos->z * s;
    pos->x = p->pos.x + pos->x;
    pos->y = p->pos.y + pos->y;
    pos->z = p->pos.z + pos->z;
    JObj_SetOrientationMtx(jobj, d, u, pos, p->scale);
}

s32 Enemy_AimJointAt(EmWork* p, HSD_JObj* jobj, Vec3* pos, Vec3* tgt, f32 f) {
    Vec3 d;
    Vec3 u;
    Vec3 w;
    f32 ay;
    f32 dy;
    f32 vlInner;
    s32 r = 1;
    s32 i;

    d.x = tgt->x - pos->x;
    d.y = tgt->y - pos->y;
    d.z = tgt->z - pos->z;
    lbvector_NormalizeWithAxisFallback(&d, &d);
    lbvector_NormalizeWithAxisFallback(&p->up, &u);
    ay = absf(u.y);
    dy = absf(d.y);
    if (dy == ay) {
        return 0;
    }
    lbvector_CrossNormalize(&u, &d, &w);
    lbvector_CrossNormalize(&d, &w, &u);
    for (i = 0; i < 2; i++) {
        if (p->aim[i].jobj == NULL || p->aim[i].jobj == jobj) {
            if (lbvector_AngleBetween(&d, &p->dir) < 0.0f) {
                vlInner = -lbvector_AngleBetween(&d, &p->dir);
            } else {
                vlInner = lbvector_AngleBetween(&d, &p->dir);
            }
            if (vlInner > 0.017453292f * f) {
                if (p->aim[i].jobj != NULL) {
                    d = p->aim[i].dir;
                    u = p->aim[i].up;
                    apply(p, jobj, pos, &d, &u);
                }
                r = 0;
            } else {
                apply(p, jobj, pos, &d, &u);
                r = 1;
                p->aim[i].jobj = jobj;
                p->aim[i].dir = d;
                p->aim[i].up = u;
            }
            break;
        }
    }
    return r;
}

s32 Enemy_YawJointAt(EmWork* p, HSD_JObj* jobj, Vec3* pos, Vec3* tgt, f32 f) {
    Vec3 d;
    Vec3 u;
    Vec3 w;
    f32 ay;
    f32 dy;
    f32 vlInner;
    s32 r = 1;
    s32 i;

    d.x = tgt->x - pos->x;
    d.y = tgt->y - pos->y;
    d.z = tgt->z - pos->z;
    lbvector_NormalizeWithAxisFallback(&d, &d);
    lbvector_NormalizeWithAxisFallback(&p->up, &u);
    ay = absf(u.y);
    dy = absf(d.y);
    if (dy == ay) {
        return 0;
    }
    lbvector_CrossNormalize(&u, &d, &w);
    lbvector_CrossNormalize(&w, &u, &d);
    for (i = 0; i < 2; i++) {
        if (p->aim[i].jobj == NULL || p->aim[i].jobj == jobj) {
            if (lbvector_AngleBetween(&d, &p->dir) < 0.0f) {
                vlInner = -lbvector_AngleBetween(&d, &p->dir);
            } else {
                vlInner = lbvector_AngleBetween(&d, &p->dir);
            }
            if (vlInner > 0.017453292f * f) {
                if (p->aim[i].jobj != NULL) {
                    d = p->aim[i].dir;
                    apply(p, jobj, pos, &d, &u);
                }
                r = 0;
            } else {
                apply(p, jobj, pos, &d, &u);
                r = 1;
                p->aim[i].jobj = jobj;
                p->aim[i].dir = d;
                p->aim[i].up = u;
            }
            break;
        }
    }
    return r;
}

s32 Enemy_TurnJointBack(EmWork* p, HSD_JObj* jobj, f32 t) {
    Vec3 a;
    Vec3 b;
    Vec3 w;
    Vec3 pos;
    s32 r = 0;
    s32 i;
    f32 s;

    for (i = 0; i < 2; i++) {
        if (p->aim[i].jobj != NULL && p->aim[i].jobj == jobj) {
            lbvector_Slerp(&p->aim[i].dir, &p->dir, t, &a);
            lbvector_NormalizeWithAxisFallback(&a, &a);
            b = p->up;
            lbvector_NormalizeWithAxisFallback(&b, &b);
            lbvector_CrossNormalize(&b, &a, &w);
            lbvector_CrossNormalize(&a, &w, &b);
            HSD_JObjGetTranslation(p->aim[i].jobj, &pos);
            s = p->scale;
            pos.x = pos.x * s;
            pos.y = pos.y * s;
            pos.z = pos.z * s;
            pos.x = p->pos.x + pos.x;
            pos.y = p->pos.y + pos.y;
            pos.z = p->pos.z + pos.z;
            JObj_SetOrientationMtx(p->aim[i].jobj, &a, &b, &pos, s);
            p->aim[i].dir = a;
            p->aim[i].up = b;
            r = 0.0f == lbvector_AngleBetween(&a, &p->dir);
            break;
        }
    }
    return r;
}

void Enemy_ResetJointAim(EmWork* p) {
    HSD_JObj* jobj;
    s32 i;
    for (i = 0; i < 2; i++) {
        jobj = p->aim[i].jobj;
        if (jobj != NULL) {
            HSD_JObjClearMtxFlags(jobj);
            memset(&p->aim[i], 0, sizeof(EmAimSave));
        }
    }
}

static inline void release(EmWork* p, HSD_JObj* jobj)
{
    s32 i;
    for (i = 0; i < 2; i++) {
        if (p->aim[i].jobj != NULL && p->aim[i].jobj == jobj) {
            HSD_JObjClearMtxFlags(jobj);
            memset(&p->aim[i], 0, sizeof(EmAimSave));
            return;
        }
    }
}

void Enemy_RestoreJointAim(EmWork* p, HSD_JObj* jobj) {
    Vec3 w;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (p->aim[i].jobj == jobj) {
            p->dir = p->aim[i].dir;
            p->up = p->aim[i].up;
            lbvector_NormalizeWithAxisFallback(&p->up, &p->up);
            lbvector_NormalizeWithAxisFallback(&p->dir, &p->dir);
            lbvector_CrossNormalize(&p->up, &p->dir, &w);
            lbvector_CrossNormalize(&w, &p->up, &p->dir);
            release(p, jobj);
            return;
        }
    }
}

s32 Enemy_AimJointAtPlayer(EmWork* p, HSD_JObj* jobj, s32 id, f32 f) {
    Vec3 tgt;
    Vec3 pos;
    s32 r = 0;
    s32 ok = 0;
    if (id >= 0) {
        ok = (u32)plGetRiderGObj(id) != 0;
    }
    if (ok) {
        plGetPosition(id, &tgt);
        JObj_GetWorldPosition(jobj, NULL, &pos);
        r = Enemy_AimJointAt(p, jobj, &pos, &tgt, f);
    }
    return r;
}

s32 Enemy_YawJointAtPlayer(EmWork* p, HSD_JObj* jobj, s32 id, f32 f) {
    Vec3 tgt;
    Vec3 cp;
    Vec3 pos;
    s32 r = 0;
    s32 ok = 0;
    if (id >= 0) {
        ok = (u32)plGetRiderGObj(id) != 0;
    }
    if (ok) {
        plGetPosition(id, &tgt);
        cp = tgt;
        JObj_GetWorldPosition(jobj, NULL, &pos);
        r = Enemy_YawJointAt(p, jobj, &pos, &cp, f);
    }
    return r;
}

s32 EnemyActor_IsPlayerInCone(Vec3* pos, Vec3* dir, s32 id, f32 f) {
    Vec3 v;
    s32 r = 0;
    if ((u32)plGetRiderGObj(id) != 0) {
        plGetPosition(id, &v);
        v.x = v.x - pos->x;
        v.y = v.y - pos->y;
        v.z = v.z - pos->z;
        lbvector_NormalizeWithAxisFallback(&v, &v);
        if (57.29578f * lbvector_AngleBetween(dir, &v) <= f) {
            r = 1;
        }
    }
    return r;
}

s32 EnemyActor_FindNearestPlayerAhead(Vec3* pos, Vec3* dir, f32 ang, f32 maxd) {
    Vec3 v;
    s32 i;
    s32 best = -1;
    f32 d;
    f32 bestd = maxd;
    f32 vlInner;
    s32 ok;

    for (i = 0; i < 4; i++) {
        d = 3.4028235e+38f;
        ok = 0;
        if (i >= 0) {
            ok = (u32)plGetRiderGObj(i) != 0;
        }
        if (ok) {
            plGetPosition(i, &v);
            d = Enemy_VecDistance(pos, &v);
            if (d < maxd) {
                v.x = v.x - pos->x;
                v.y = v.y - pos->y;
                v.z = v.z - pos->z;
                lbvector_NormalizeWithAxisFallback(&v, &v);
                if (lbvector_AngleBetween(dir, &v) < 0.0f) {
                    vlInner = -lbvector_AngleBetween(dir, &v);
                } else {
                    vlInner = lbvector_AngleBetween(dir, &v);
                }
                if (57.29578f * vlInner > ang) {
                    d = 3.4028235e+38f;
                }
            }
        }
        if (d < bestd) {
            bestd = d;
            best = i;
        }
    }
    return best;
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

s32 EnemyActor_FindPlayerInRangeFwd(Vec3* pos, Vec3* dir, f32 lim, f32 maxDist) {
    f32 d;
    f32 best;
    Vec3 v;
    s32 i;
    s32 r = -1;
    for (i = 0, best = maxDist; i < 4; i++) {
        d = 3.4028235e+38f;
        if ((u32)plGetRiderGObj(i) != 0) {
            plGetPosition(i, &v);
            d = Enemy_VecDistance(pos, &v);
            if (d < maxDist) {
                v.x -= pos->x;
                v.y -= pos->y;
                v.z -= pos->z;
                lbvector_NormalizeWithAxisFallback(&v, &v);
                if (57.29578f * ABS(lbvector_AngleBetween(dir, &v)) > lim) {
                    d = 3.4028235e+38f;
                }
            }
        }
        if (d < best) {
            best = d;
            r = i;
        }
    }
    return r;
}

#undef ABS

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

static inline BOOL isValid(s32 i) {
    BOOL r = FALSE;
    if (i >= 0) {
        r = (u32)plGetRiderGObj(i) != 0;
    }
    return r;
}

s32 EnemyActor_FindDiveTarget(EmWork* p, f32 lim, f32 maxDist) {
    Vec3 v;
    s32 r = -1;
    s32 i;
    f32 best = maxDist;
    f32 d;
    for (i = 0; i < 4; i++) {
        d = 3.4028235e+38f;
        if (isValid(i)) {
            plGetPosition(i, &v);
            d = Enemy_VecDistance(&p->pos, &v);
            if (d < maxDist) {
                v.x -= p->pos.x;
                v.y -= p->pos.y;
                v.z -= p->pos.z;
                lbvector_NormalizeWithAxisFallback(&v, &v);
                if (57.29578f * ABS(lbvector_AngleBetween(&p->dir, &v)) > lim) {
                    d = 3.4028235e+38f;
                }
            }
        }
        if (d < best) {
            best = d;
            r = i;
        }
    }
    return r;
}

#undef ABS

/* player i's signed distance along the enemy's dir (*out); 1 if the player is behind, 0 ahead, -1 without a rider */
s32 EnemyActor_PlayerAheadDist(EmWork* p, s32 i, f32* out) {
    Vec3 v;
    unsigned long long result = -1;

    *out = 3.4028235e+38f;
    if ((u32)plGetRiderGObj(i)) {
        f32 dx, dy, dz, t;
        plGetPosition(i, &v);
        dy = v.y - p->pos.y;
        dx = v.x - p->pos.x;
        dz = v.z - p->pos.z;
        t = ((dx * p->dir.x) + (dy * p->dir.y)) + (dz * p->dir.z);
        *out = t;
        result = (t < 0.0f) ? (1) : (0);
    }
    return result;
}

/* d: the distance along up x dir, the left-hand side */
static inline EnemySide getSide(f32 d)
{
    EnemySide side = d < 0.0f ? ENEMY_SIDE_RIGHT : ENEMY_SIDE_LEFT;
    return side;
}

s32 EnemyActor_GetPlayerSideDist(EmWork* p, s32 i, f32* out) {
    Vec3 v;
    Vec3 c;
    s32 r = -1;
    f32 dx, dy, dz;
    f32 d;
    *out = 3.4028235e+38f;
    if ((u32)plGetRiderGObj(i) != 0) {
        plGetPosition(i, &v);
        dx = v.x - p->pos.x;
        dy = v.y - p->pos.y;
        dz = v.z - p->pos.z;
        lbvector_CrossNormalize((Vec3*)(&p->up), (Vec3*)(&p->dir), &c);
        d = dx * c.x + dy * c.y + dz * c.z;
        *out = d;
        r = getSide(d);
    }
    return r;
}

f32 Enemy_VecDistance(Vec3* a, Vec3* b) {
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

void Enemy_ShowJObj(HSD_JObj* jobj)
{
    HSD_JObjClearFlagsAll(jobj, 0x10);
}

void Enemy_HideJObj(HSD_JObj* jobj)
{
    HSD_JObjSetFlagsAll(jobj, 0x10);
}

/* every caller passes the EmWork (the per-kind _Free hooks pass theirs through); the spawn slot is keyed by the enemy GObj. */
void Enemy_ReleaseSpawnHandle(EmWork* p) {
    grZGeneReleaseSlot(p->gobj);
}

void EventActor_Hide(EmWork* p) {
    p->hidden = 1;
    EventActor_DisableRendering(p->gobj);
}

void EventActor_SetVisibility(EmWork* p) {
    p->hidden = 0;
    if (p->kind < EMKIND_TAC) {
        EventActor_EnableRendering(p->gobj);
        grZGeneDeactivateSlot(p->gobj);
    } else {
        EventActor_DisableRendering(p->gobj);
    }
}

/* start the fade-out: alpha drops to 0 over fade_frames frames (Enemy_FadeOutProc) */
void Enemy_StartFadeOut(EmWork* p, s32 fade_frames) {
    p->fading_out = 1;
    if (fade_frames > 0) {
        p->fade_frames = fade_frames;
    } else {
        p->fade_frames = 1;
    }
    HurtData_BeginIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
}

static void Enemy_ApplyTranslucentMaterialToModel(HSD_JObj* j, f32 a) {
    HSD_DObj* d;
    HSD_TObj* t;
    for (; j != NULL; j = j->next) {
        if (HSD_JObjGetFlags(j) & 0x70000000) {
            HSD_JObjClearFlags(j, 0x70000000);
            HSD_JObjSetFlags(j, 0x20000000);
        }
        if (HSD_JObjGetFlags(j) & 0x1C0000) {
            HSD_JObjClearFlags(j, 0x1C0000);
            HSD_JObjSetFlags(j, 0x80000);
        }
        for (d = j->u.dobj; d != NULL; d = d->next) {
            HSD_DObjClearFlags(d, 0xA);
            HSD_DObjSetFlags(d, 4);
            if (d->mobj != NULL) {
                HSD_MObjClearFlags(d->mobj, 0x28000000);
                HSD_MObjSetFlags(d->mobj, 0x40002000);
                HSD_MObjSetAlpha(d->mobj, a);
                if (d->mobj->pe != NULL) {
                    d->mobj->pe->flags = 0x33;
                    d->mobj->pe->type = 1;
                    d->mobj->pe->src_factor = 4;
                    d->mobj->pe->dst_factor = 5;
                    d->mobj->pe->ref0 = 0;
                    d->mobj->pe->ref1 = 0xFF;
                    d->mobj->pe->alpha_op = 0;
                    d->mobj->pe->alpha_comp0 = 4;
                    d->mobj->pe->alpha_comp1 = 3;
                }
                for (t = d->mobj->tobj; t != NULL; t = t->next) {
                    t->flags = t->flags & ~0x00F00000;
                    t->flags = t->flags | 0x300000;
                }
                HSD_MObjCompileTev(d->mobj);
            }
        }
        if (j->child != NULL) {
            Enemy_ApplyTranslucentMaterialToModel(j->child, a);
        }
    }
}

void Enemy_SetVisible(EmWork* p, HSD_JObj* j, u32 flag) {
    for (; j; j = j->next) {
        if (flag == 0) {
            HSD_JObjSetFlagsAll(j, 0x10);
        } else {
            HSD_JObjClearFlagsAll(j, 0x10);
        }
        if (j->child) {
            Enemy_SetVisible(p, j->child, flag);
        }
    }
    p->visible = flag;
}

static void Enemy_ApplyAlpha(HSD_JObj* j, f32 a) {
    HSD_DObj* d;
    for (; j; j = j->next) {
        for (d = j->u.dobj; d; d = d->next) {
            if (d->mobj) {
                HSD_MObjSetAlpha(d->mobj, a);
            }
        }
        if (j->child) {
            Enemy_ApplyAlpha(j->child, a);
        }
    }
}

void Enemy_FadeInProc(HSD_GObj *gobj)
{
  EmWork *anim = gobj->user_data;
  if (anim->alpha < 1.0f)
  {
    f32 step;
    s32 fast;
    Enemy_ApplyAlpha(gobj->hsd_obj, anim->alpha);
    fast = 0;
    if ((anim->kind >= EMKIND_TAC) && (anim->kind < EMKIND_NUM))
    {
      fast = 1;
    }
    if (fast)
    {
      step = 0.02f;
    }
    else
    {
      step = 0.1f;
    }
    anim->alpha += step;
    if (anim->alpha > 1.0f)
    {
      anim->alpha = 1.0f;
    }
    return;
  }
  HSD_ObjFree(&enemy_parts_alloc_data, anim->joints);
  HSD_ObjFree(&enemy_dobj_list_alloc_data, anim->dobjs.list);
  HSD_ObjFree(&enemy_tobj_list_alloc_data, anim->tobjs);
  HSD_GObjObjectRemove(anim->gobj);
  Enemy_FreeCollisionHandle(anim);
  Enemy_LoadModel(anim);
  Enemy_AllocModelLists(anim);
  Enemy_CacheParts(anim);
  Enemy_InitDisplayGroups(anim);
  JObj_SetOrientationMtx(anim->gobj->hsd_obj, &anim->dir, &anim->up, &anim->pos, anim->scale);
  Enemy_InitHurtData(anim);
  clobject_ResetHandle(anim->coll, 0, anim->coll_scale, 2, 0);
  Enemy_InitTrigger(anim);
  if (anim->fadein_cb != ((void *) 0))
  {
    anim->fadein_cb(anim);
  }
  else
  {
    Enemy_ActionStateChange(anim, anim->state, anim->frame, 0x10, anim->frame_rate, 0.0f);
  }
  HSD_GObjProc_RemoveProc(HSD_GObj_CurrentInvokedProc);
}

void Enemy_FadeOutProc(HSD_GObj* gobj)
{
    EmWork* anim = gobj->user_data;

    if (anim->alpha > 0.001f) {
        Enemy_ApplyAlpha(gobj->hsd_obj, anim->alpha);
        anim->alpha -= 1.0f / anim->fade_frames;
        if (anim->alpha < 0.001f) {
            anim->alpha = 0.001f;
        }
    } else {
        Enemy_Hide(anim->gobj);
    }
}

/* the fade-out is done (alpha <= 0.001) */
BOOL Enemy_IsFadedOut(HSD_GObj* g) {
    EmWork* p = g->user_data;
    BOOL r;
    if (p->alpha <= 0.001f) {
        r = TRUE;
    } else {
        r = FALSE;
    }
    return r;
}

void Enemy_FadeIn(EmWork* p) {
    Enemy_Show(p->gobj);
    p->alpha = 0.1f;
    Enemy_ApplyTranslucentMaterialToModel(p->gobj->hsd_obj, p->alpha);
    HSD_GObj_SetupProc(p->gobj, Enemy_FadeInProc, 0);
}

void Enemy_FadeOut(EmWork* p) {
    Enemy_Show(p->gobj);
    p->alpha = 1.0f;
    Enemy_ApplyTranslucentMaterialToModel(p->gobj->hsd_obj, p->alpha);
    HSD_GObj_SetupProc(p->gobj, Enemy_FadeOutProc, 0);
}

s32 EnemyActor_RumblePlayer(s32 i, s32 a, s32 b) {
    HSD_GObj* r = plGetRiderGObj(i);
    if (r != NULL) {
        RiderGObj_Rumble(r, a, b);
        return 0;
    }
    return 1;
}

void fn_Enemy_RumbleAll(s32 a, s32 b) {
    RiderGObj_RumbleAll(a, b);
}

BOOL Enemy_UsesPath(EmWork* p) {
    s32 k = p->kind;
    if (k >= 0 && k < 0x18) {
        return k != 0x13;
    }
    return FALSE;
}

BOOL Enemy_IsStKind(EmWork* p) {
    s32 k = p->kind;
    if (k >= 0x18 && k < 0x48) {
        return TRUE;
    }
    return FALSE;
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

static inline void relax(EmWork* p, Vec3* pa, Vec3* pb, Vec3* pc, Vec3* pt) {
    HSD_JObj* jobj;
    s32 i;
    f32 s;

    jobj = p->joints[2];
    for (i = 0; i < 2; i++) {
        if (p->aim[i].jobj != NULL && p->aim[i].jobj == jobj) {
            lbvector_Slerp(&p->aim[i].dir, &p->dir, 0.1f, pa);
            lbvector_NormalizeWithAxisFallback(pa, pa);
            *pb = p->up;
            lbvector_NormalizeWithAxisFallback(pb, pb);
            lbvector_CrossNormalize(pb, pa, pc);
            lbvector_CrossNormalize(pa, pc, pb);
            HSD_JObjGetTranslation(p->aim[i].jobj, pt);
            s = p->scale;
            pt->x = pt->x * s;
            pt->y = pt->y * s;
            pt->z = pt->z * s;
            pt->x = p->pos.x + pt->x;
            pt->y = p->pos.y + pt->y;
            pt->z = p->pos.z + pt->z;
            JObj_SetOrientationMtx(p->aim[i].jobj, pa, pb, pt, p->scale);
            p->aim[i].dir = *pa;
            p->aim[i].up = *pb;
            lbvector_AngleBetween(pa, &p->dir);
            return;
        }
    }
}

static inline void aim(EmWork* p, s32 idx, Vec3* tgt, Vec3* w) {
    HSD_JObj* j = p->joints[2];
    if (isValid(idx)) {
        plGetPosition(idx, tgt);
        JObj_GetWorldPosition(j, NULL, w);
        Enemy_AimJointAt(p, j, w, tgt, 180.0f);
    }
}

void EnemyActor_FindNearestPlayerFOV(EmWork* p, f32 x) {
    Vec3 tgt;
    Vec3 t;
    Vec3 c;
    Vec3 b;
    Vec3 a;
    Vec3 w;
    s32 idx;
    f32 m;

    if (p->joints[2] != NULL) {
        m = x / 0.114285715f;
        idx = EnemyActor_FindDiveTarget(p, 180.0f, m);
        if (idx != -1) {
            aim(p, idx, &tgt, &w);
            return;
        }
    }
    relax(p, &a, &b, &c, &t);
}

#undef ABS

f32 Enemy_GetGroundOffset(EmWork* p) {
    f32 v = p->attr.ground_offset;
    if (v < 0.1f) {
        v = 0.1f;
    }
    return v;
}

s32 EnemyActor_FindNearestPlayerWithin(EmWork* p, f32 best) {
    Vec3 v;
    s32 i;
    s32 r = -1;
    f32 d;
    for (i = 0; i < 4; i++) {
        if ((u32)plGetRiderGObj(i) != 0) {
            plGetPosition(i, &v);
            d = PSVECDistance(&v, &p->pos);
            if (d < best) {
                best = d;
                r = i;
            }
        }
    }
    return r;
}

void EnemyActor_FindNearestPlayer(EmWork* p) {
    Vec3 v;
    Vec3 d;
    s32 t;
    if (p->target_player_idx == -1) {
        p->target_player_idx = EnemyActor_FindNearestPlayerWithin(p, emCommonData->detect_range);
    } else if ((t = p->retarget_cooldown) == 0) {
        p->target_player_idx = EnemyActor_FindNearestPlayerWithin(p, emCommonData->detect_range);
        p->retarget_cooldown = emCommonData->retarget_min +
            HSD_Randi(emCommonData->retarget_max - emCommonData->retarget_min);
    } else {
        p->retarget_cooldown = t - 1;
    }
    if (p->target_player_idx != -1 && 0.0f == p->turn_blend) {
        plGetPosition(p->target_player_idx, &v);
        d.x = ((Vec3*)(&p->pos))->x - v.x;
        d.y = ((Vec3*)(&p->pos))->y - v.y;
        d.z = ((Vec3*)(&p->pos))->z - v.z;
        if (Enemy_VecIsZero(&d) == 0) {
            lbvector_NormalizeWithAxisFallback(&d, &d);
            p->turn_to_dir = d;
            p->turn_blend = 0.0f;
            Enemy_SetOrientation(p, &d, &p->up);
        }
    }
}

void fn_EnemyActor_GetPlayerPos(s32 i, struct Vec3* out) {
    plGetPosition(i, out);
}

f32 EnemyActor_DistToPlayer(s32 i, Vec3* pos) {
    Vec3 v;
    if ((u32)plGetRiderGObj(i) != 0) {
        plGetPosition(i, &v);
        return PSVECDistance(&v, pos);
    }
    return 3.4028235e+38f;
}
