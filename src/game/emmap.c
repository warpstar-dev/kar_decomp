#include "types.h"
#include "game/emwork.h"
#include "game/mpcoll.h"
#include "game/enemy.h"
#include "game/sfxid.h"
#include "game/grcoll.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/mtxtypes.h"
#include "game/plclearchecker.h"
#include "game/grlib.h"
#include "game/gryakulib.h"
#include "game/lbvector.h"
#include "game/empass.h"
#include "game/mplib.h"
#include "game/vecinline.h"

extern f32 K_005;

/* the enemy's map-collision sphere var_face_enabled (mpSetSphereFaceEnabled; Enemy_ApplyKnockback sets it at the knock-back) */
void Enemy_SetEnvFaceEnabled(EmWork* p, s32 on) {
    mpSetSphereFaceEnabled(p->env_sphere, on);
}

void Enemy_AllocEnvSphere(EmWork* p)
{
    p->env_sphere = mpAllocSphereHandle(0);
    mpSetSphereFaceEnabled(p->env_sphere, 0);
    mpSetSphereZoneEnabled(p->env_sphere, 1);
    mpSetSphereRailEnabled(p->env_sphere, 1);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    p->target_player_idx = -1;
    p->retarget_cooldown = 0;
    p->turn_blend = 0.0f;
    p->turn_from_dir = p->dir;
    p->turn_to_dir = p->dir;
}

void Enemy_InitEnvSphere(EmWork* p)
{
    Vec3 v;
    EmAttr* attr = p->data->attr;
    f32 s = attr->sphere_radius * p->coll_scale;
    v.x = attr->sphere_offset.x;
    v.y = attr->sphere_offset.y;
    v.z = attr->sphere_offset.z;
    mpInitSphere(p->env_sphere, &p->pos, &p->dir, &p->up, &v, 0,
                s, 0.0f);
}

void Enemy_FreeEnvSphere(EmWork* p) {
    if (p->env_sphere != NULL) {
        mpFreeSphereHandle(p->env_sphere);
        p->env_sphere = NULL;
    }
}

static inline void runSphereColl(EmWork* p, f32 k)
{
    if (p->coll_response) {
        mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->dir, &p->up, 0, 0.0f, k);
        mpRunDefaultCollisionResponse(p->env_sphere);
        mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    }
}

void Enemy_UpdateEnvColl(EmWork* p)
{
    runSphereColl(p, -1.0f);
}

void Enemy_PassThroughEnvColl(EmWork* p)
{
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->dir, &p->up, 0,
                    0.0f, -1.0f);
    mpRunPassThroughCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
}

void Enemy_UpdateEnvSphere(EmWork* p)
{
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->dir, &p->up, 0,
                    0.0f, -1.0f);
    mpRunDefaultCollisionResponse(p->env_sphere);
}

s32 Enemy_HasEnvContact(EmWork* p)
{
    return mpCollReportHasHit(p->env_sphere->contacts.report);
}

s32 Enemy_RaycastGround(Vec3* a, Vec3* b, Vec3* out) {
    return EnvColl_Raycast(a, b, out);
}

s32 Enemy_RaycastWall(Vec3* a, Vec3* b, Vec3* out) {
    return EnvColl_RaycastWall(a, b, out);
}

s32 Enemy_ProbeBelow(EmWork* p, Vec3* out, f32 t)
{
    Vec3 b;
    Vec3 a;
    a = p->pos;
    b.x = p->pos.x - p->up.x * t;
    b.y = p->pos.y - p->up.y * t;
    b.z = p->pos.z - p->up.z * t;
    p->ground_probed = 1;
    return EnvColl_Raycast(&a, &b, out);
}

s32 Enemy_RaycastDown(Vec3* a, Vec3* v, f32 t, Vec3* out)
{
    Vec3 b;
    b.x = a->x - v->x * t;
    b.y = a->y - v->y * t;
    b.z = a->z - v->z * t;
    return EnvColl_Raycast(a, &b, out);
}

s32 Enemy_GetGroundNormal(EmWork* p, Vec3* out)
{
    if (grIsFaceIdInvalid(p->ground_face) == 0) {
        grGetFaceNormal(p->ground_face, out);
        return 1;
    }
    out->x = 0.0f;
    out->y = 1.0f;
    out->z = 0.0f;
    return 0;
}

__declspec(section ".sdata2") f32 K_5 = 5.0f;

static inline s32 snapToGround(EmWork* p, f32 t, f32 k)
{
    Vec3 lo;
    Vec3 hi;

    hi.x = p->pos.x + p->up.x * K_5;
    hi.y = p->pos.y + p->up.y * K_5;
    hi.z = p->pos.z + p->up.z * K_5;
    lo.x = p->pos.x - p->up.x * k;
    lo.y = p->pos.y - p->up.y * k;
    lo.z = p->pos.z - p->up.z * k;
    p->ground_face = EnvColl_Raycast(&hi, &lo, &p->ground_pos);
    if (grIsFaceIdInvalid(p->ground_face) == 0) {
        p->pos = p->ground_pos;
        if (0.0f != t) {
            lo.x = p->up.x * t;
            lo.y = p->up.y * t;
            lo.z = p->up.z * t;
        } else {
            lo.x = p->up.x * K_005;
            lo.y = p->up.y * K_005;
            lo.z = p->up.z * K_005;
        }
        p->pos.x = p->pos.x + lo.x;
        p->pos.y = p->pos.y + lo.y;
        p->pos.z = p->pos.z + lo.z;
        Enemy_GetGroundNormal(p, &p->up);
        Enemy_SetOrientation(p, &p->dir, &p->up);
        p->ground_or_air = 0;
        return 1;
    }
    p->ground_or_air = 1;
    return 0;
}

s32 Enemy_SnapToGround(EmWork* p, f32 t)
{
    return snapToGround(p, t, 50.0f);
}

__declspec(section ".sdata2") f32 K_005 = 0.005f;

s32 Enemy_SnapToGroundWithin(EmWork* p, f32 t, f32 k)
{
    Vec3 hi;
    Vec3 lo;

    hi.x = p->pos.x + p->up.x * K_5;
    hi.y = p->pos.y + p->up.y * K_5;
    hi.z = p->pos.z + p->up.z * K_5;
    lo.x = p->pos.x - p->up.x * k;
    lo.y = p->pos.y - p->up.y * k;
    lo.z = p->pos.z - p->up.z * k;
    p->ground_face = EnvColl_Raycast(&hi, &lo, &p->ground_pos);
    if (grIsFaceIdInvalid(p->ground_face) == 0) {
        p->pos = p->ground_pos;
        if (0.0f != t) {
            lo.x = p->up.x * t;
            lo.y = p->up.y * t;
            lo.z = p->up.z * t;
        } else {
            lo.x = p->up.x * K_005;
            lo.y = p->up.y * K_005;
            lo.z = p->up.z * K_005;
        }
        p->pos.x = p->pos.x + lo.x;
        p->pos.y = p->pos.y + lo.y;
        p->pos.z = p->pos.z + lo.z;
        Enemy_GetGroundNormal(p, &p->up);
        Enemy_SetOrientation(p, &p->dir, &p->up);
        p->ground_or_air = 0;
        return 1;
    }
    p->ground_or_air = 1;
    return 0;
}

void Enemy_AlignToGround(EmWork* p, f32 t, f32 s)
{
    Vec3 dir;
    Vec3 vel;

    dir = p->dir;
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    p->ground_face = Enemy_ProbeBelow(p, &p->ground_pos, t);
    p->ground_probed = 1;
    if (grIsFaceIdInvalid(p->ground_face) != 0) {
        Enemy_UpdateGravity(p);
        vel = p->gravity_dir;
        vel.x = -vel.x;
        vel.y = -vel.y;
        vel.z = -vel.z;
    } else {
        Enemy_GetGroundNormal(p, &vel);
    }
    if (s) {
        lbvector_Slerp(&p->up, &vel, s, &vel);
    }
    if (0.0f != vel.x || 0.0f != vel.y ||
        0.0f != vel.z) {
        Enemy_SetOrientation(p, &dir, &vel);
    }
}

void Enemy_UpdateGravity(EmWork* p) {
    p->gravity = grGetGravity(&p->pos, &p->gravity_dir);
}

__declspec(section ".sdata2") f64 sqrt_half = 0.5;
__declspec(section ".sdata2") f64 sqrt_three = 3.0;

static inline s32 tryEnterSuperJump(EmWork* p)
{
    s32 x;
    s32 done = 0;
    if (0.0f != (f32)p->attr.var_gimmick_mode && p->state != 0xB && p->superjump_phase == 0) {
        f32 f;
        x = mpGetSuperJumpZone(p->env_sphere, &f);
        if (p->state != 0xB && grIsInvalidZone(x) == 0) {
            struct HSD_AnimJoint* a;
            s32 b;
            grGetSuperJumpZoneParam(x, &a, &b, 0);
            emSuperJump_Enter(p, a, b, f);
            done = 1;
        }
    }
    return done;
}

static inline s32 tryEnterRail(EmWork* p)
{
    s32 id;
    s32 done = 0;
    if (0.0f != (f32)p->attr.var_gimmick_mode && p->state != 0xC && p->rail_phase == 0) {
        f32 tmp;
        id = mpGetSavedRailContact(p->env_sphere, &p->rail_t, &tmp);
        if (id != -1) {
            if (id != -1 && p->rail_id != -1 && p->rail_id == id) {
                id = -1;
            }
            if (p->rail_cooldown <= 0 && grIsInvalidRail(id) == 0) {
                p->rail_id = id;
                emRailRun_Enter(p);
                done = 1;
            }
        }
    }
    if (p->rail_cooldown > 0) {
        p->rail_cooldown--;
        if (p->rail_cooldown <= 0) {
            p->rail_id = -1;
            p->rail_cooldown = 0;
        }
    }
    return done;
}

static inline s32 tryEnterYaku(EmWork* p)
{
    s32 done = 0;
    if (0.0f != (f32)p->attr.var_gimmick_mode && p->state != 0xD && p->yaku_gobj == NULL) {
        s32 x = mpGetCatchZone(p->env_sphere);
        if (grIsInvalidZone(x) == 0) {
            p->yaku_gobj = fn_grFindCatchYaku(x, p->gobj);
            if (p->yaku_gobj != NULL) {
                switch (grYakuGetKind(p->yaku_gobj)) {
                case 0x2E:
                    if (grYakuStartRide(p->yaku_gobj, p->gobj) != 0) {
                        emGondola_Enter(p);
                    }
                    break;
                case 0x2F:
                    break;
                case 0x30:
                    if (grYakuStartRide(p->yaku_gobj, p->gobj) != 0) {
                        emCannon_Enter(p);
                    }
                    break;
                }
                done = 1;
            } else {
                switch (fn_grGetCatchZoneYakuKind(x)) {
                case 0x30:
                    EventActor_Destroy(p->gobj);
                    done = 1;
                    break;
                }
            }
        } else {
            done = 0;
            p->yaku_gobj = NULL;
        }
    }
    return done;
}

static void Enemy_CheckGimmicks(EmWork* p)
{
    if (p->kind < EMKIND_TAC) {
        if (tryEnterSuperJump(p) == 0) {
            if (tryEnterRail(p) == 0) {
                if (tryEnterYaku(p) == 0) {
                    if (grIsFaceIdInvalid(p->ground_face) == 0 && grIsSwingFloorFace(p->ground_face) != 0) {
                        Vec3 v;
                        p->gravity = grGetGravity(&p->pos, &p->gravity_dir);
                        v = p->gravity_dir;
                        v.x = v.x * p->gravity;
                        v.y = v.y * p->gravity;
                        v.z = v.z * p->gravity;
                        mpPushSwingFloor(p->ground_face, &p->ground_pos, &v);
                    }
                }
            }
        }
    }
}

void Enemy_GroundEnvColl(EmWork* p, EmWorkFn cb)
{
    f32 k = -1.0f;
    if (k == p->bound_radius) {
        if (p->coll_response) {
            runSphereColl(p, k);
            Enemy_CheckGimmicks(p);
        } else {
            mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->dir, &p->up, 0, 0.0f, k);
            mpRunPassThroughCollisionResponse(p->env_sphere);
            mpGetSphereOwnerPos(p->env_sphere, &p->pos);
        }
        if (!p->ground_probed) {
            p->ground_face = Enemy_ProbeBelow(p, &p->ground_pos, 0.2f);
            Enemy_GetGroundNormal(p, &p->ground_normal);
        } else {
            p->ground_probed = 0;
        }
        if (grIsFaceIdInvalid(p->ground_face) != 0 && cb != NULL) {
            p->ground_or_air = 1;
            cb(p);
        }
    } else if (Enemy_StEnvColl(p) == 0 && cb != NULL) {
        p->ground_or_air = 1;
        cb(p);
    }
}

void Enemy_AirEnvColl(EmWork* p, EmWorkFn cb)
{
    f32 k = -1.0f;
    if (k == p->bound_radius) {
        if (p->coll_response) {
            runSphereColl(p, k);
            Enemy_CheckGimmicks(p);
            if (p->env_sphere->contacts.report->bykind[MpCollKind_Under].n != 0 && cb != NULL) {
                p->ground_or_air = 0;
                cb(p);
            }
        } else {
            mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->dir, &p->up, 0, 0.0f, k);
            mpRunPassThroughCollisionResponse(p->env_sphere);
            mpGetSphereOwnerPos(p->env_sphere, &p->pos);
            if (EnemyPath_CheckLandBounce(p) != 0 && cb != NULL) {
                p->ground_or_air = 0;
                cb(p);
            }
        }
    } else if (Enemy_StEnvColl(p) != 0 && cb != NULL) {
        p->ground_or_air = 0;
        cb(p);
    }
}

void Enemy_KnockbackEnvColl(EmWork* p, s32 arg1)
{
    s32 n;
    s32 id;
    MpCollReport* in;
    f32 len;
    f32 ang;
    Vec3 v20;
    Vec3 v14;
    Vec3 v8;
    MpCollFace* d;

    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->dir, &p->up, 0, 0.0f,
                -1.0f);
    mpRunFirstContactCollisionResponse(p->env_sphere);
    in = p->env_sphere->contacts.report;
    if ((n = in->bykind[MpCollKind_Under].n) != 0) {
        d = in->bykind[MpCollKind_Under].face[0];
        id = mpCollFaceGetUnderId(d, 0);
    } else if ((n = in->bykind[MpCollKind_Wall].n) != 0) {
        d = in->bykind[MpCollKind_Wall].face[0];
        id = mpCollFaceGetWallId(d, 0);
    } else if ((n = in->bykind[MpCollKind_Top].n) != 0) {
        d = in->bykind[MpCollKind_Top].face[0];
        id = mpCollFaceGetTopId(d, 0);
    }
    if (n != 0) {
        len = PSVECMag(&p->vel);
        grGetFaceNormal(id, &v20);
        if (Enemy_VecIsZero(&v20) != 0) {
            v20 = var_emUpVec;
        }
        lbvector_NormalizeWithAxisFallback(&v20, &v20);
        if (Enemy_VecIsZero(&p->vel) != 0) {
            p->vel = var_emDownVec;
        }
        ang = lbvector_AngleBetween(&p->vel, &v20);
        if (ang > 1.5707964f) {
            PSVECReflect(&p->vel, &v20, &p->vel);
            ang = lbvector_AngleBetween(&p->vel, &v20);
        }
        if (ang <= 1.5707964f) {
            if (ang > 1.2217305f) {
                lbvector_CrossNormalize(&p->vel, &v20, &v14);
                ang -= 1.2217305f;
                lbvector_RotateAboutAxis(&p->vel, &v14, ang);
            }
        } else {
            p->vel = v20;
        }
        lbvector_NormalizeWithAxisFallback(&p->vel, &p->vel);
        p->vel.x *= len;
        p->vel.y *= len;
        p->vel.z *= len;
        switch (HSD_Randi(3)) {
        case 0:
            Enemy_PlaySFX(p, SFX_emy_kabe_hit1, 1);
            break;
        case 1:
            Enemy_PlaySFX(p, SFX_emy_kabe_hit2, 1);
            break;
        case 2:
            Enemy_PlaySFX(p, SFX_emy_kabe_hit3, 1);
            break;
        }
        switch (p->rider_kind) {
        case 0:
        case 1:
        case 5:
            plGetPosition(p->attacker_ply, &v8);
            if (PSVECDistance(&p->pos, &v8) < emCommonData->wall_hit_rumble_dist) {
                EventActor_SpawnEffect(p, 1, 128.0f);
                EnemyActor_RumblePlayer(p->attacker_ply, 0, 10);
            }
            break;
        }
    }
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
}

s32 Enemy_GetPointBelow(Vec3* a, Vec3* b)
{
    *b = *a;
    b->y -= 2000.0f;
    return 1;
}

s32 Enemy_StEnvColl(EmWork* p)
{
    Vec3 a;
    Vec3 b;
    Vec3 out;
    Vec3 v30;
    Vec3 v24;
    Vec3 v18;
    Vec3 n;
    s32 r;
    s32 id;
    f32 dx;
    f32 dz;
    f32 d;
    f32 ang;
    EmKindAnim* q;
    f32 rr;
    f32 sx;
    f32 sz;
    volatile f32 vy;

    r = 0;
    if (p->state >= 0xE) {
        if (-1.0f != p->bound_radius &&
            (p->pos.x != p->bound_center.x || p->pos.z != p->bound_center.z)) {
            a = p->pos;
            a.y = p->bound_center.y;
            dx = a.x - p->bound_center.x;
            dz = a.z - p->bound_center.z;
            sx = dx * dx;
            sz = dz * dz;
            d = sx + sz;
            if (d > 0.0f) {
                f64 guess = __frsqrte((f64)d);
                guess = sqrt_half * guess * (sqrt_three - guess * guess * d);
                guess = sqrt_half * guess * (sqrt_three - guess * guess * d);
                guess = sqrt_half * guess * (sqrt_three - guess * guess * d);
                vy = (f32)(d * guess);
                d = vy;
            }
            if (d > p->bound_radius) {
                b.x = a.x - p->bound_center.x;
                b.y = a.y - p->bound_center.y;
                b.z = a.z - p->bound_center.z;
                lbvector_NormalizeWithAxisFallback(&b, &b);
                rr = p->bound_radius;
                b.x = b.x * rr + p->bound_center.x;
                b.y = b.y * rr + p->bound_center.y;
                b.z = b.z * rr + p->bound_center.z;
                p->pos.x = b.x;
                p->pos.z = b.z;
                if (0.0f == p->turn_blend) {
                    p->turn_blend = 1.0f;
                    p->turn_from_dir = p->dir;
                    v18.x = p->bound_center.x - b.x;
                    v18.y = p->bound_center.y - b.y;
                    v18.z = p->bound_center.z - b.z;
                    lbvector_NormalizeWithAxisFallback(&v18, &v18);
                    lbvector_CrossNormalize(&v18, &p->up, &v24);
                    v30.x = -p->dir.x;
                    v30.y = -p->dir.y;
                    v30.z = -p->dir.z;
                    ang = lbvector_AngleBetween(&p->dir, &v24);
                    if (lbvector_AngleBetween(&v30, &v24) < ang) {
                        v24.x = -v24.x;
                        v24.y = -v24.y;
                        v24.z = -v24.z;
                    }
                    lbvector_Lerp(&v30, &v24, &p->turn_to_dir,
                                0.6f * HSD_Randf() + 0.2f);
                    if (Enemy_VecIsZero(&p->turn_to_dir) == 0) {
                        lbvector_NormalizeWithAxisFallback(&p->turn_to_dir, &p->turn_to_dir);
                    } else {
                        p->turn_to_dir = v18;
                    }
                }
            }
        }
        a = p->pos;
        a.y += 20.0f;
        b = p->pos;
        b.y -= 50.0f;
        id = EnvColl_Raycast(&a, &b, &out);
        if (id != -1) {
            if (p->ground_or_air == 0) {
                p->pos = out;
                p->pos.y += p->ground_offset;
                if (grIsFaceIdInvalid(id) == 0) {
                    grGetFaceNormal(id, &n);
                    if (Enemy_VecIsZero(&n) == 0 && Enemy_VecIsZero(&p->dir) == 0) {
                        Enemy_SetOrientation(p, &p->dir, &n);
                    }
                }
                r = 1;
            } else {
                p->pos.x = out.x;
                p->pos.z = out.z;
                switch (p->kind) {
                case 7:
                case 0x1F:
                case 0x37:
                    if (p->pos.y - p->ground_offset < out.y) {
                        r = 1;
                        p->pos.y = out.y + p->ground_offset;
                    }
                    break;
                default:
                    if (p->pos.y - p->ground_offset < out.y) {
                        r = 1;
                    }
                    p->pos.y = out.y + p->ground_offset;
                    break;
                }
                Enemy_SetOrientation(p, &p->dir, &var_emUpVec);
            }
            q = p->anim_row;
            if (q != NULL && q->joint_anim != NULL && q->root_motion) {
                switch (p->kind) {
                case 7:
                case 0x1F:
                case 0x37:
                    p->pos.x += p->local_move.x;
                    p->pos.y += p->local_move.y;
                    p->pos.z += p->local_move.z;
                    break;
                default:
                    p->pos.x += p->root_offset.x;
                    p->pos.y += p->root_offset.y;
                    p->pos.z += p->root_offset.z;
                    break;
                }
            }
        }
    }
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->dir, &p->up, 0, 0.0f,
                -1.0f);
    mpRunPassThroughCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    return r;
}

#define SETUP(D) \
    vecScaleAdd(&end, (D), 1.0f, &p->pos); \
    vecScaleAdd(&start, (D), -1.0f, &p->prev_pos);

#define BODY(D)                                                                       \
    {                                                                                 \
        Vec3 d;                                                                       \
        Vec3 t;                                                                       \
        Vec3 n;                                                                       \
        f32 s;                                                                        \
        f32 fx;                                                                       \
        f32 fy;                                                                       \
        f32 fz;                                                                       \
        if (Enemy_VecEqual(&end, &hit) != 0) {                                           \
            vecScaleAdd(&end, (D), 1.0f, &end);                     \
        }                                                                             \
        if (grIsFaceIdInvalid(id) == 0) {                                                   \
            grGetFaceNormal(id, &n);                                                      \
            d.x = end.x - hit.x;                                                      \
            d.y = end.y - hit.y;                                                      \
            d.z = end.z - hit.z;                                                      \
            lbvector_CrossNormalize(&n, &d, &t);                                                  \
            lbvector_CrossNormalize(&t, &n, &d);                                                  \
            s = PSVECDistance(&hit, &end);                                              \
            fx = d.x * s + hit.x;                                                     \
            fy = d.y * s + hit.y;                                                     \
            fz = d.z * s + hit.z;                                                     \
            fx -= end.x;                                                              \
            fy -= end.y;                                                              \
            fz -= end.z;                                                              \
            p->pos.x += fx;                                                          \
            p->pos.y += fy;                                                          \
            p->pos.z += fz;                                                          \
        } else {                                                                      \
            p->pos = hit;                                                            \
        }                                                                             \
    }

s32 fn_Enemy_CombatEnvColl(EmWork* p)
{
    Vec3 hit;
    Vec3 start;
    Vec3 end;
    Vec3 dir;
    s32 r;
    s32 id;

    r = p->ground_or_air == 0;
    if (Enemy_VecEqual(&p->prev_pos, &p->pos) == 0) {
        dir.x = p->pos.x - p->prev_pos.x;
        dir.y = p->pos.y - p->prev_pos.y;
        dir.z = p->pos.z - p->prev_pos.z;
        if (0.0f != PSVECMag(&dir)) {
            lbvector_NormalizeWithAxisFallback(&dir, &dir);
            SETUP(&dir)
            if ((id = EnvColl_RaycastWall(&start, &end, &hit)) != -1) {
                BODY(&dir)
            } else {
                SETUP(&p->dir)
                if ((id = EnvColl_RaycastWall(&start, &end, &hit)) != -1) {
                    BODY(&p->dir)
                }
            }
            vecScaleAdd(&end, &dir, p->ground_offset, &p->pos);
            vecScaleAdd(&start, &dir, -1.0f, &p->prev_pos);
            vecScaleAdd(&end, &p->up, -1.0f, &end);
            vecScaleAdd(&start, &p->up, 1.0f, &start);
            if (Enemy_VecEqual(&start, &end) == 0) {
                if ((p->ground_face = EnvColl_Raycast(&start, &end, &hit)) != -1) {
                    if (grIsFaceIdInvalid(p->ground_face) == 0) {
                        grGetFaceNormal(p->ground_face, &p->ground_normal);
                    }
                    r = 1;
                    vecScaleAdd(&p->pos, &p->up, p->ground_offset, &hit);
                }
            }
        }
    }
    return r;
}

void EnemyActor_CombatAI(EmWork* p)
{
    s32 done = 0;
    if (p->ground_or_air == 0) {
        Enemy_GroundEnvColl(p, 0);
    } else {
        if (EnemyPath_CheckLand(p) != 0) {
            done = 1;
        }
        Enemy_AirEnvColl(p, 0);
        if (fn_Enemy_CombatEnvColl(p) != 0) {
            done = 1;
        }
    }
    if (done) {
        p->ground_or_air = 0;
        EnemyPath_AttachOnLand(p);
    }
}

void Enemy_GroundEnvCollOrFall(EmWork* p, EmWorkFn cb)
{
    MpCollReport* in;
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->dir, &p->up, 0, 0.0f,
                -1.0f);
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    p->ground_probed = 0;
    in = p->env_sphere->contacts.report;
    if (in->bykind[MpCollKind_Under].n != 0) {
        p->ground_face = mpCollFaceGetUnderId(in->bykind[MpCollKind_Under].face[0], 0);
        if (grIsFaceIdInvalid(p->ground_face) == 0) {
            grGetFaceNormal(p->ground_face, &p->ground_normal);
            p->ground_probed = 1;
        }
    }
    if (!p->ground_probed && cb != NULL) {
        p->ground_or_air = 1;
        cb(p);
    }
}

void Enemy_AirEnvCollOrLand(EmWork* p, EmWorkFn cb)
{
    MpCollReport* in;
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->dir, &p->up, 0, 0.0f,
                -1.0f);
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    p->ground_probed = 0;
    in = p->env_sphere->contacts.report;
    if (in->bykind[MpCollKind_Under].n != 0) {
        p->ground_face = mpCollFaceGetUnderId(in->bykind[MpCollKind_Under].face[0], 0);
        if (grIsFaceIdInvalid(p->ground_face) == 0) {
            grGetFaceNormal(p->ground_face, &p->ground_normal);
            p->ground_probed = 1;
        }
    }
    if (p->ground_probed && cb != NULL) {
        p->ground_or_air = 0;
        cb(p);
    }
}

__declspec(section ".data") char pad_804B2AD0[4] = {0};
