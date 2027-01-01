#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "game/wnwork.h"
#include "game/lbvector.h"
#include "game/efrequest.h"
#include "game/lbairride.h"
#include "game/hitcoll.h"
#include "game/efdata.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnlib.h"
#include "sysdolphin/baselib/gobj.h"
#include "dolphin/mtx.h"
#include <sysdolphin/baselib/jobj.h>
#include "game/emwork.h"
#include "game/rider.h"

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnPlasmaShot4_StateTable[] = {
    { 0, 0x109, { wnPlasmaShot4Fly_Anim, wnPlasmaShot4Fly_Phys, wnPlasmaShot4Fly_Coll, wnPlasmaShot4Fly_PostColl } },
    { 1, 0, { wnPlasmaShot4Vanish_Anim, wnPlasmaShot4Vanish_Phys, wnPlasmaShot4Vanish_Coll, wnPlasmaShot4Vanish_PostColl } },
};

WnKindDesc wnPlasmaShot4_KindDesc = {
    wnPlasmaShot4_StateTable, NULL, wnPlasmaShot4_Create, wnPlasmaShot4_CopyAttr, wnPlasmaShot4_ReloadParam, wnPlasmaShot4_Free, wnPlasmaShot4_Enter, wnPlasmaShot4_Hit, wnPlasmaShot4_Expire,
};

void wnPlasmaShot4_Create(WnWork* p) {
    p->guided = wnAllocGuided(p->owner, &p->params.plasmaShot4->guided);
}

void wnPlasmaShot4_CopyAttr(WnWork* p) {
    *p->params.plasmaShot4 = *p->data->params.plasmaShot4;
}

void wnPlasmaShot4_ReloadParam(WnWork* p) {
    *p->params.plasmaShot4 = *p->data->params.plasmaShot4;
}

void wnPlasmaShot4_Enter(WnWork* p) {
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    p->kind_tail.plasmaShot4.effect_key = 0;
    wnPlasmaShot4_InitChain(p);
    p->trigger_cb = wnPlasmaShot4_OnTrigger;
}

void wnPlasmaShot4Fly_Anim(WnWork* p)
{
}

void wnPlasmaShot4Fly_Phys(WnWork* p) {
    WnPlasmaShot4Params* q;
    wnUpdateGuided(p);
    q = p->params.plasmaShot4;
    wnTurnTowardTarget(p, q->turn_max, q->speed);
}

void wnPlasmaShot4Fly_Coll(WnWork* p) {
    Vec3 t;
    s32 done;
    wnUpdateUnderEnvColl(p);
    if (p->env_contact) {
        done = 0;
        if (wnHasUnderContact(p) == 0) {
            done = 1;
        } else {
            wnGetUnderContactNormal(p, &t);
            if (lbvector_AngleBetween(&p->vel, &t) >= 0.017453292f * p->params.plasmaShot4->contact_angle) {
                done = 1;
            }
        }
        if (done) {
            wnPlasmaShot4_Expire(p);
        }
    }
}

void wnPlasmaShot4Fly_PostColl(WnWork* p)
{
}

static inline s32 testClear(WnWork* p) {
    if (p->script_signals.frame_signal) {
        p->script_signals.frame_signal = 0;
        return 1;
    }
    return 0;
}

void wnPlasmaShot4_OnTrigger(WnWork* p) {
    Vec3 v;
    if (testClear(p)) {
        JObj_GetWorldPosition(p->joints[8], NULL, &v);
        p->kind_tail.plasmaShot4.effect_key = efRequest(p->gobj, 0x3A9A1, p->ef_group[0], 0x69, &v, &p->forward, &p->up);
    }
    wnPlasmaShot4_UpdateChain(p);
}

void wnPlasmaShot4_Expire(WnWork* p) {
    wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
    wnClearAccelVel(p);
    p->model_hidden = 1;
    clobject_DisableAllHitSlots(p->coll);
}

void wnPlasmaShot4Vanish_Anim(WnWork* p) {
    if (efIsEffectKeyActive(p->kind_tail.plasmaShot4.effect_key) == 0) {
        fn_wnPlasmaShot4_RequestBrokenEffect(p, &p->pos_delta);
        HSD_GObjFree(p->gobj);
    }
}

void wnPlasmaShot4Vanish_Phys(WnWork* p)
{
}

void wnPlasmaShot4Vanish_Coll(WnWork* p)
{
}

void wnPlasmaShot4Vanish_PostColl(WnWork* p)
{
}

void wnPlasmaShot4_Free(WnWork* p) {
    wnFreeGuided(p->guided);
}

void fn_wnPlasmaShot4_RequestBrokenEffect(WnWork* p, Vec3* v)
{
}

s32 wnPlasmaShot4_Hit(WnWork* p, HitDealt* hit) {
    Vec3 v;
    HSD_GObj* e = hit->victim;
    s32 t = HSD_GObjGetId(e);
    if (t == 0x11) {
        RiderGObj_GetMachinePosDelta(e, &v);
        if (p->state != 1) {
            wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
            wnClearAccelVel(p);
            p->model_hidden = 1;
            clobject_DisableAllHitSlots(p->coll);
        }
    } else if (t == 0x10) {
        if (p->state != 1) {
            wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
            wnClearAccelVel(p);
            p->model_hidden = 1;
            clobject_DisableAllHitSlots(p->coll);
        }
    } else if (t == 0x15) {
        Enemy_GetVel(e, &v);
    }
    return 0;
}

void wnPlasmaShot4_InitChain(WnWork* p) {
    HSD_JObj* j0;
    Vec3 a, b, c, d, e;
    j0 = p->joints[1];
    HSD_JObjGetTranslation(p->joints[2], &p->kind_tail.plasmaShot4.base_translate);
    HSD_JObjGetTranslation(p->joints[3], &a);
    HSD_JObjGetTranslation(p->joints[4], &b);
    HSD_JObjGetTranslation(p->joints[5], &c);
    HSD_JObjGetTranslation(p->joints[6], &d);
    HSD_JObjGetTranslation(p->joints[7], &e);
    JObj_GetWorldPosition(j0, &p->kind_tail.plasmaShot4.base_translate, &p->kind_tail.plasmaShot4.joint_world[0]);
    JObj_GetWorldPosition(j0, &a, &p->kind_tail.plasmaShot4.joint_world[1]);
    JObj_GetWorldPosition(j0, &b, &p->kind_tail.plasmaShot4.joint_world[2]);
    JObj_GetWorldPosition(j0, &c, &p->kind_tail.plasmaShot4.joint_world[3]);
    JObj_GetWorldPosition(j0, &d, &p->kind_tail.plasmaShot4.joint_world[4]);
    JObj_GetWorldPosition(j0, &e, &p->kind_tail.plasmaShot4.joint_world[5]);
    p->kind_tail.plasmaShot4.link_len = PSVECDistance(&p->kind_tail.plasmaShot4.base_translate, &a);
}

static inline void seg(f32 (*inv)[4], Vec3* world, Vec3* prev, f32 len, Vec3* out)
{
    Vec3 tmp;
    Vec3 d;
    f32 m;
    PSMTXMultVec(inv, world, &tmp);
    d.x = tmp.x - prev->x;
    d.y = tmp.y - prev->y;
    d.z = tmp.z - prev->z;
    m = PSVECMag(&d);
    if (m) {
        lbvector_NormalizeWithAxisFallback(&d, &d);
        out->x = d.x * len;
        out->y = d.y * len;
        out->z = d.z * len;
        out->x = prev->x + out->x;
        out->y = prev->y + out->y;
        out->z = prev->z + out->z;
    }
}

void wnPlasmaShot4_UpdateChain(WnWork* p)
{
    Mtx inv;
    Vec3 v;
    Vec3 p1;
    Vec3 p2;
    Vec3 p3;
    Vec3 p4;
    Vec3 p5;
    HSD_JObj* jobj;
    f32 m;

    jobj = p->joints[1];
    PSMTXInverse(HSD_JObjGetMtxPtr(jobj), inv);
    PSMTXMultVec(inv, &p->kind_tail.plasmaShot4.joint_world[0], &v);
    m = PSVECMag(&v);
    if (m) {
        seg(inv, &p->kind_tail.plasmaShot4.joint_world[1], &p->kind_tail.plasmaShot4.base_translate, p->kind_tail.plasmaShot4.link_len, &p1);
        seg(inv, &p->kind_tail.plasmaShot4.joint_world[2], &p1, p->kind_tail.plasmaShot4.link_len, &p2);
        seg(inv, &p->kind_tail.plasmaShot4.joint_world[3], &p2, p->kind_tail.plasmaShot4.link_len, &p3);
        seg(inv, &p->kind_tail.plasmaShot4.joint_world[4], &p3, p->kind_tail.plasmaShot4.link_len, &p4);
        seg(inv, &p->kind_tail.plasmaShot4.joint_world[5], &p4, p->kind_tail.plasmaShot4.link_len, &p5);
        HSD_JObjSetTranslate(p->joints[3], &p1);
        HSD_JObjSetTranslate(p->joints[4], &p2);
        HSD_JObjSetTranslate(p->joints[5], &p3);
        HSD_JObjSetTranslate(p->joints[6], &p4);
        HSD_JObjSetTranslate(p->joints[7], &p5);
    } else {
        HSD_JObjGetTranslation(p->joints[3], &p1);
        HSD_JObjGetTranslation(p->joints[4], &p2);
        HSD_JObjGetTranslation(p->joints[5], &p3);
        HSD_JObjGetTranslation(p->joints[6], &p4);
        HSD_JObjGetTranslation(p->joints[7], &p5);
    }
    JObj_GetWorldPosition(jobj, &p->kind_tail.plasmaShot4.base_translate, &p->kind_tail.plasmaShot4.joint_world[0]);
    JObj_GetWorldPosition(jobj, &p1, &p->kind_tail.plasmaShot4.joint_world[1]);
    JObj_GetWorldPosition(jobj, &p2, &p->kind_tail.plasmaShot4.joint_world[2]);
    JObj_GetWorldPosition(jobj, &p3, &p->kind_tail.plasmaShot4.joint_world[3]);
    JObj_GetWorldPosition(jobj, &p4, &p->kind_tail.plasmaShot4.joint_world[4]);
    JObj_GetWorldPosition(jobj, &p5, &p->kind_tail.plasmaShot4.joint_world[5]);
}
