#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/dobj.h"
#include "game/sfxid.h"
#include "game/lbvector.h"
#include "game/lbairride.h"
#include "game/mpcoll.h"
#include "game/wnlib.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"

void Rider_CreateSpit(RdWork* p, s32 kind) {
    BulletSpawn s;
    Vec3 v;
    HSD_JObj* jobj;
    f32 (*m)[4];
    HSD_JObj* wj;

    wj = p->parts[18].jobj;
    s.kind = (kind == 1);
    s.owner = p->gobj;
    s.owner2 = p->gobj;
    s.uses_hitlag = 0;
    JObj_GetWorldPosition(wj, NULL, &s.pos);
    jobj = p->parts[0].jobj;
    m = HSD_JObjGetMtxPtr(jobj);
    s.dir_a.x = m[0][2];
    s.dir_a.y = m[1][2];
    s.dir_a.z = m[2][2];
    lbvector_NormalizeWithAxisFallback(&s.dir_a, &s.dir_a);
    s.dir_b.x = m[0][1];
    s.dir_b.y = m[1][1];
    s.dir_b.z = m[2][1];
    lbvector_NormalizeWithAxisFallback(&s.dir_b, &s.dir_b);
    s.scale = 1.0f;
    Rider_GetMachinePosDelta(p, &v);
    s.vel.x = v.x + p->vel.x;
    s.vel.y = v.y + p->vel.y;
    s.vel.z = v.z + p->vel.z;
    s.coll_ground_or_air = 1;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    wnCreate(&s);
}

void Rider_CreateSpitAbility(RdWork* p) {
    BulletSpawn s;
    Vec3 v;
    HSD_JObj* jobj;
    f32 (*m)[4];
    HSD_JObj* wj;

    wj = p->parts[18].jobj;
    s.kind = 0xB;
    s.owner = p->gobj;
    s.owner2 = p->gobj;
    s.uses_hitlag = 0;
    JObj_GetWorldPosition(wj, NULL, &s.pos);
    jobj = p->parts[0].jobj;
    m = HSD_JObjGetMtxPtr(jobj);
    s.dir_a.x = m[0][2];
    s.dir_a.y = m[1][2];
    s.dir_a.z = m[2][2];
    lbvector_NormalizeWithAxisFallback(&s.dir_a, &s.dir_a);
    s.dir_b.x = m[0][1];
    s.dir_b.y = m[1][1];
    s.dir_b.z = m[2][1];
    lbvector_NormalizeWithAxisFallback(&s.dir_b, &s.dir_b);
    s.scale = 1.0f;
    Rider_GetMachinePosDelta(p, &v);
    s.vel.x = v.x + p->vel.x;
    s.vel.y = v.y + p->vel.y;
    s.vel.z = v.z + p->vel.z;
    s.coll_ground_or_air = 1;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    wnCreate(&s);
}

void Rider_CreateFireBullet(RdWork* p, Vec3* pos, Vec3* up, Vec3* dir_in) {
    BulletSpawn s;
    Vec3 dir;
    Vec3 axis;
    Vec3 off;
    Vec3 v;
    f32 angle;
    f32 len;

    dir = *dir_in;
    off.x = off.y = off.z = 0.0f;
    off.x = p->attr.kirby->fire_shot_speed;
    if (lbvector_AngleBetween(&dir, up) < 1e-05f) {
        lbvector_GetNonParallel(&dir, &dir);
    }
    lbvector_CrossNormalize(up, &dir, &axis);
    lbvector_CrossNormalize(&axis, up, &dir);
    s.kind = 2;
    s.owner = *(void**)p;
    s.owner2 = *(void**)p;
    s.uses_hitlag = 0;
    s.pos = *pos;
    s.dir_a = dir;
    s.dir_b = *up;
    s.scale = p->attr.kirby->fire_shot_scale;
    s.vel.x = s.vel.y = s.vel.z = 0.0f;
    angle = 0.017453292f * -p->attr.kirby->fire_shot_angle;
    len = PSVECMag(&off);
    off = dir;
    lbvector_RotateAboutAxisAndScale(&off, &axis, angle, len);
    s.vel = off;
    Rider_GetMachinePosDelta(p, &v);
    s.vel.x = v.x + s.vel.x;
    s.vel.y = v.y + s.vel.y;
    s.vel.z = v.z + s.vel.z;
    s.coll_ground_or_air = 1;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    wnCreate(&s);
    Rider_ApplyColAnim(p, 0x1F, 0);
}

static inline f32 absf(f32 x) {
    return x < 0.0f ? -x : x;
}

struct HSD_GObj* Rider_CreateFire(RdWork* p) {
    BulletSpawn s;
    Vec3 pos;
    Vec3 t;
    Vec3 dir;
    Vec3 v;
    f32 len;
    f32 inv;

    pos = p->center;
    MachineGObj_GetCenter(p->machine_gobj, &t);
    pos.x += t.x;
    pos.y += t.y;
    pos.z += t.z;
    pos.x *= 0.5f;
    pos.y *= 0.5f;
    pos.z *= 0.5f;
    Rider_GetMachinePosDelta(p, &v);
    len = PSVECMag(&v);
    if (len < 1e-05f) {
        dir = p->forward;
    } else {
        inv = 1.0f / len;
        dir.x = v.x * inv;
        dir.y = v.y * inv;
        dir.z = v.z * inv;
        if (1.0f - absf(dir.x * p->up.x + dir.y * p->up.y + dir.z * p->up.z) < 1e-05f) {
            lbvector_GetNonParallel(&p->up, &dir);
        }
    }
    s.kind = 3;
    s.owner = *(void**)p;
    s.owner2 = *(void**)p;
    s.uses_hitlag = 0;
    s.pos = pos;
    s.dir_a = dir;
    s.dir_b = p->up;
    s.scale = 1.0f;
    s.vel.x = s.vel.y = s.vel.z = 0.0f;
    s.coll_ground_or_air = 0;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    return wnCreate(&s);
}

void Rider_AbilityWeaponOnDamage(RdWork* p, s32 kind) {
    HSD_GObj* x = p->ability_gobj;
    if (x != NULL) {
        switch (kind) {
        case 0:
            wnFire_OnOwnerDamage(x);
            break;
        case 1:
            wnNeedle_OnOwnerDamage(x);
            break;
        case 2:
            wnIce_OnOwnerDamage(x);
            break;
        }
    }
}

void Rider_AbilityWeaponOnRecover(RdWork* p, s32 kind) {
    HSD_GObj* x = p->ability_gobj;
    if (x != NULL) {
        switch (kind) {
        case 0:
            wnFire_OnOwnerRecover(x);
            break;
        case 1:
            wnNeedle_OnOwnerRecover(x);
            break;
        case 2:
            wnIce_OnOwnerRecover(x);
            break;
        }
    }
}

void* Rider_CreateBomb(RdWork* p) {
    BulletSpawn s;
    Vec3 v;
    HSD_JObj* jobj;
    f32 (*m)[4];
    HSD_JObj* wj;

    wj = p->parts[18].jobj;
    s.kind = 4;
    s.owner = p->gobj;
    s.owner2 = p->gobj;
    s.uses_hitlag = 0;
    JObj_GetWorldPosition(wj, NULL, &s.pos);
    jobj = p->parts[0].jobj;
    m = HSD_JObjGetMtxPtr(jobj);
    s.dir_a.x = m[0][2];
    s.dir_a.y = m[1][2];
    s.dir_a.z = m[2][2];
    lbvector_NormalizeWithAxisFallback(&s.dir_a, &s.dir_a);
    s.dir_b.x = m[0][1];
    s.dir_b.y = m[1][1];
    s.dir_b.z = m[2][1];
    lbvector_NormalizeWithAxisFallback(&s.dir_b, &s.dir_b);
    s.scale = 1.0f;
    Rider_GetMachinePosDelta(p, &v);
    s.vel.x = v.x + p->vel.x;
    s.vel.y = v.y + p->vel.y;
    s.vel.z = v.z + p->vel.z;
    s.coll_ground_or_air = 1;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    return wnCreate(&s);
}

struct HSD_GObj;

void Rider_ThrowBomb(struct HSD_GObj* g, Vec3* a, Vec3* b) {
    wnBomb_Throw(g, a, b);
}

void Rider_CreatePlasmaShot(RdWork* p, s32 kind, Vec3* offset) {
    Vec3 v;
    BulletSpawn s;
    HSD_JObj* jobj;
    RdKirbyAttr* attr;
    f32 (*m)[4];
    f32 f;
    f32 t;
    Vec3* a;
    Vec3* b;

    jobj = p->parts[18].jobj;
    s.kind = kind;
    s.owner = p->gobj;
    s.owner2 = p->gobj;
    s.uses_hitlag = 0;
    JObj_GetWorldPosition(jobj, offset, &s.pos);
    jobj = p->parts[0].jobj;
    m = HSD_JObjGetMtxPtr(jobj);
    a = &s.dir_a;
    a->x = m[0][2];
    a->y = m[1][2];
    a->z = m[2][2];
    lbvector_NormalizeWithAxisFallback(a, a);
    b = &s.dir_b;
    b->x = m[0][1];
    b->y = m[1][1];
    b->z = m[2][1];
    lbvector_NormalizeWithAxisFallback(b, b);
    if (kind == 6) {
        attr = p->attr.kirby;
        t = HSD_Randf() - 0.5f;
        t = 2.0f * t;
        f = t * attr->plasma_shot2_spread;
        if (f > 0.0f) {
            if ((f32)p->ability.plasma.shot_side > 0.0f) {
                p->ability.plasma.shot_side = -1;
                f *= -1.0f;
            } else {
                p->ability.plasma.shot_side = 1;
            }
        } else if (f < 0.0f) {
            if ((f32)p->ability.plasma.shot_side < 0.0f) {
                p->ability.plasma.shot_side = 1;
                f *= -1.0f;
            } else {
                p->ability.plasma.shot_side = -1;
            }
        }
        lbvector_RotateAboutAxisAndScale(a, b, 0.017453292f * f, 1.0f);
        Rider_PlaySFX(p, SFX_cp_plasma_shot2, 1.0f);
    } else if (kind == 5) {
        Rider_PlaySFX(p, SFX_cp_plasma_shot1, 1.0f);
    } else if (kind == 9) {
        Rider_PlaySFX(p, SFX_cp_plasma_shot4, 1.0f);
    } else if (kind == 10) {
        Rider_PlaySFX(p, SFX_cp_plasma_shot5, 1.0f);
    }
    s.scale = 1.0f;
    Rider_GetMachinePosDelta(p, &v);
    s.vel.x = v.x + p->vel.x;
    s.vel.y = v.y + p->vel.y;
    s.vel.z = v.z + p->vel.z;
    s.coll_ground_or_air = 1;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    wnCreate(&s);
}

void Rider_CreatePlasmaShot3(RdWork* p, s32 mode, Vec3* offset) {
    BulletSpawn s;
    Vec3 v;
    f32 (*m)[4];
    HSD_JObj* wj;
    f32 r;

    wj = p->parts[18].jobj;
    s.owner = p->gobj;
    s.owner2 = p->gobj;
    s.uses_hitlag = 0;
    s.scale = 1.0f;
    JObj_GetWorldPosition(wj, offset, &s.pos);
    m = HSD_JObjGetMtxPtr(p->parts[0].jobj);
    s.dir_a.x = m[0][2];
    s.dir_a.y = m[1][2];
    s.dir_a.z = m[2][2];
    lbvector_NormalizeWithAxisFallback(&s.dir_a, &s.dir_a);
    s.dir_b.x = m[0][1];
    s.dir_b.y = m[1][1];
    s.dir_b.z = m[2][1];
    lbvector_NormalizeWithAxisFallback(&s.dir_b, &s.dir_b);
    Rider_GetMachinePosDelta(p, &v);
    s.vel.x = v.x + p->vel.x;
    s.vel.y = v.y + p->vel.y;
    s.vel.z = v.z + p->vel.z;
    s.coll_ground_or_air = 1;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    if (mode == 0) {
        s.kind = 7;
        Rider_PlaySFX(p, SFX_cp_plasma_shot3, 1.0f);
    } else {
        s.kind = 8;
        r = 0.017453292f * p->attr.kirby->plasma_shot3_side_angle;
        if (mode == 1) {
            lbvector_RotateAboutAxisAndScale(&s.dir_a, &s.dir_b, r, 1.0f);
        } else {
            lbvector_RotateAboutAxisAndScale(&s.dir_a, &s.dir_b, -r, 1.0f);
        }
    }
    wnCreate(&s);
}

struct HSD_GObj* Rider_CreateNeedle(RdWork* p) {
    BulletSpawn s;

    s.kind = 0xC;
    s.owner = *(void**)p;
    s.owner2 = *(void**)p;
    s.uses_hitlag = 1;
    s.pos = p->center;
    s.dir_a = p->forward;
    s.dir_b = p->up;
    s.scale = 1.0f;
    s.vel.x = s.vel.y = s.vel.z = 0.0f;
    s.coll_ground_or_air = 0;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    return wnCreate(&s);
}

void Rider_StartNeedle(RdWork* p) {
    wnNeedle_StartAttack(p->ability_gobj);
    Rider_ApplyColAnim(p, 0x27, 0);
}

void Rider_EndNeedle(RdWork* p) {
    wnNeedle_OnOwnerRecover(p->ability_gobj);
    Rider_ResetColAnim(p, 0x27);
}

struct HSD_GObj* Rider_CreateIce(RdWork* p) {
    BulletSpawn s;

    s.kind = 0xD;
    s.owner = *(void**)p;
    s.owner2 = *(void**)p;
    s.uses_hitlag = 1;
    s.pos = p->center;
    s.dir_a = p->forward;
    s.dir_b = p->up;
    s.scale = 1.0f;
    s.vel.x = s.vel.y = s.vel.z = 0.0f;
    s.coll_ground_or_air = 0;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    return wnCreate(&s);
}

void Rider_StartIce(RdWork* p) {
    fn_wnIce_StartAttack(p->ability_gobj);
    Rider_ApplyColAnim(p, 0x29, 0);
}

void Rider_EndIce(RdWork* p) {
    wnIce_OnOwnerRecover(p->ability_gobj);
    Rider_ResetColAnim(p, 0x29);
}

void Rider_CreateCracker(RdWork* p, Vec3* pos, Vec3* up, Vec3* dir_in) {
    BulletSpawn s;
    Vec3 dir;
    Vec3 axis;
    Vec3 off;
    Vec3 v;
    Vec3 tmp;
    f32 angle;

    dir = *dir_in;
    if (lbvector_AngleBetween(&dir, up) < 1e-05f) {
        lbvector_GetNonParallel(&dir, &dir);
    }
    lbvector_CrossNormalize(up, &dir, &axis);
    lbvector_CrossNormalize(&axis, up, &dir);
    s.kind = 0xE;
    s.owner = *(void**)p;
    s.owner2 = *(void**)p;
    s.uses_hitlag = 0;
    tmp = dir;
    s.pos = *pos;
    s.dir_a = tmp;
    s.dir_b = *up;
    s.scale = 1.0f;
    s.vel.x = s.vel.y = s.vel.z = 0.0f;
    angle = 0.017453292f * -p->attr.kirby->cracker_angle;
    off = tmp;
    lbvector_RotateAboutAxisAndScale(&off, &axis, angle, p->attr.kirby->cracker_speed);
    s.vel = off;
    Rider_GetMachinePosDelta(p, &v);
    s.vel.x = v.x + s.vel.x;
    s.vel.y = v.y + s.vel.y;
    s.vel.z = v.z + s.vel.z;
    s.coll_ground_or_air = 1;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    wnCreate(&s);
}

void* Rider_CreateTimeBomb(RdWork* p) {
    BulletSpawn s;
    Vec3 v;
    HSD_JObj* jobj;
    f32 (*m)[4];
    HSD_JObj* wj;

    wj = p->parts[18].jobj;
    s.kind = 0xF;
    s.owner = p->gobj;
    s.owner2 = p->gobj;
    s.uses_hitlag = 0;
    JObj_GetWorldPosition(wj, NULL, &s.pos);
    jobj = p->parts[0].jobj;
    m = HSD_JObjGetMtxPtr(jobj);
    s.dir_a.x = m[0][2];
    s.dir_a.y = m[1][2];
    s.dir_a.z = m[2][2];
    lbvector_NormalizeWithAxisFallback(&s.dir_a, &s.dir_a);
    s.dir_b.x = m[0][1];
    s.dir_b.y = m[1][1];
    s.dir_b.z = m[2][1];
    lbvector_NormalizeWithAxisFallback(&s.dir_b, &s.dir_b);
    s.scale = 1.0f;
    Rider_GetMachinePosDelta(p, &v);
    s.vel.x = v.x + p->vel.x;
    s.vel.y = v.y + p->vel.y;
    s.vel.z = v.z + p->vel.z;
    s.coll_ground_or_air = 1;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    return wnCreate(&s);
}

void Rider_ThrowTimeBomb(struct HSD_GObj* p, Vec3* a) {
    wnTimeBomb_Throw(p, a);
}

BOOL Rider_IsTimeBombBlastAttached(struct HSD_GObj* g) {
    return wnTimeBomb_IsBlastAttached(g);
}

void* Rider_CreateGordo(RdWork* p) {
    BulletSpawn s;
    Vec3 v;
    HSD_JObj* jobj;
    f32 (*m)[4];
    HSD_JObj* wj;

    wj = p->parts[18].jobj;
    s.kind = 0x10;
    s.owner = p->gobj;
    s.owner2 = p->gobj;
    s.uses_hitlag = 0;
    JObj_GetWorldPosition(wj, NULL, &s.pos);
    jobj = p->parts[0].jobj;
    m = HSD_JObjGetMtxPtr(jobj);
    s.dir_a.x = m[0][2];
    s.dir_a.y = m[1][2];
    s.dir_a.z = m[2][2];
    lbvector_NormalizeWithAxisFallback(&s.dir_a, &s.dir_a);
    s.dir_b.x = m[0][1];
    s.dir_b.y = m[1][1];
    s.dir_b.z = m[2][1];
    lbvector_NormalizeWithAxisFallback(&s.dir_b, &s.dir_b);
    s.scale = 1.0f;
    Rider_GetMachinePosDelta(p, &v);
    s.vel.x = v.x + p->vel.x;
    s.vel.y = v.y + p->vel.y;
    s.vel.z = v.z + p->vel.z;
    s.coll_ground_or_air = 1;
    s.offense = MachineGObj_GetOffense(p->machine_gobj);
    return wnCreate(&s);
}

void Rider_ThrowGordo(struct HSD_GObj* p, Vec3* a, Vec3* b) {
    wnGordo_Throw(p, a, b);
}

void Rider_LoadSecondModel(RdWork* p, RdModelBranchDesc* desc) {
    p->model2_dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
    p->model2_root = HSD_JObjLoadJoint(desc->joint);
    p->model2_visible = 1;
    Rider_SetupSecondModelJoints(p);
    Rider_ListSecondaryModelDObjs(p, p->model2_root, &p->model2_dobjs);
    rdInitModelGroups(&desc->groups, &p->model2_groups, &p->model2_dobjs);
    if (desc->matanim != NULL) {
        HSD_JObjAddAnimAll(p->model2_root, NULL, desc->matanim, NULL);
        HSD_JObjReqAnimAll(p->model2_root, 0.0f);
        JObj_SetAllAOBJLoopByFlags(p->model2_root, 0xFFFF);
        HSD_JObjAnimAll(p->model2_root);
    }
}

void Rider_ListSecondaryModelDObjs(RdWork* r, HSD_JObj* jobj, RdModelDObjs* out) {
    s32 i;
    HSD_DObj* d;

    i = 0;
    while (jobj != NULL) {
        d = HSD_JObjGetDObj(jobj);
        while (1) {
            if (d == NULL) {
                break;
            }
            out->list[i] = d;
            d = HSD_DObjGetNext(d);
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
}

void Rider_SetPowerupKind(RdWork* p, s32 powerup_kind) {
    p->powerup_kind = powerup_kind;
}

void Rider_ClearPowerup(RdWork* p) {
    p->powerup_kind = -1;
    Rider_ClearPickupBlock(p);
}
