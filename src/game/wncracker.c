#include "types.h"
#include "game/sfxid.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/efrequest.h"
#include "sysdolphin/baselib/random.h"
#include "game/efdata.h"
#include "game/grlib.h"
#include "game/wnwork.h"
#include "sysdolphin/baselib/jobj.h"

/* wnCracker_Hit's two sound ids (wnPlaySFX), one picked at random */
SfxId wnCracker_HitSfxTable[2] = { SFX_city_item_hanabi_hit1, SFX_city_item_hanabi_hit2 };

/* the kind's state rows and its WnKindDesc
 (wnKindDescTable[kind] points here) */
WnStateDesc wnCracker_StateTable[] = {
    { 0, 0x111, { wnCrackerFly_Anim, wnCrackerFly_Phys, wnCrackerFly_Coll, wnCrackerFly_PostColl } },
    { 1, 0x111, { wnCrackerBurst_Anim, wnCrackerBurst_Phys, wnCrackerBurst_Coll, wnCrackerBurst_PostColl } },
};

WnKindDesc wnCracker_KindDesc = {
    wnCracker_StateTable, NULL, NULL, wnCracker_CopyAttr, wnCracker_ReloadParam, NULL, wnCracker_Enter, wnCracker_Hit, NULL,
};

void wnCracker_CopyAttr(WnWork* p) {
    *p->params.cracker = *p->data->params.cracker;
}

void wnCracker_ReloadParam(WnWork* p) {
    *p->params.cracker = *p->data->params.cracker;
}

void wnCracker_Enter(WnWork* p) {
    p->vel = p->spawn_vel;
    wnSetState(p, 0, 1, 0.0f, 1.0f, 0.0f);
    p->kind_tail.cracker.burst_timer = p->params.cracker->burst_frames;
}

void wnCrackerFly_Anim(WnWork* p) {
    p->kind_tail.cracker.burst_timer -= 1;
    if (p->kind_tail.cracker.burst_timer == 0) {
        wnCrackerBurst_Enter(p);
    }
}

void wnCrackerFly_Phys(WnWork* p) {
    Vec3 v;
    f32 s = grGetGravity(&p->pos, &v);
    f32 x = v.x * s;
    f32 y = v.y * s;
    f32 z = v.z * s;
    p->accel.x += x;
    p->accel.y += y;
    p->accel.z += z;
}

void wnCrackerFly_Coll(WnWork* p) {
    wnUpdateEnvCollFirstHit(p);
    if (p->env_contact) {
        wnCrackerBurst_Enter(p);
    }
}

void wnCrackerFly_PostColl(WnWork* p) {
    Vec3 a;
    Vec3 b;
    f32 ang;
    lbvector_NormalizeWithAxisFallback(&p->forward, &a);
    lbvector_NormalizeWithAxisFallback(&p->vel, &b);
    ang = lbvector_AngleBetweenUnit(&a, &b);
    if (b.y < 0.0f) {
        HSD_JObjSetRotationX(p->joints[3], ang);
    } else {
        HSD_JObjSetRotationX(p->joints[3], -ang);
    }
}

void wnCrackerBurst_Enter(WnWork* p) {
    wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
    wnClearAccelVel(p);
    p->model_hidden = 1;
    p->kind_tail.cracker.effect_key = efRequest(p->gobj, EfKind_P_yakumono_FireWorksAll, p->ef_group[0], 0xCC, p->joints[5]);
    {
        s32 i = HSD_Randi(2);
        wnPlaySFX(p, wnCracker_HitSfxTable[i], 1);
    }
}

void wnCrackerBurst_Anim(WnWork* p) {
    if (efIsEffectKeyActive(p->kind_tail.cracker.effect_key) == 0) {
        HSD_GObjFree(p->gobj);
    }
}

void wnCrackerBurst_Phys(WnWork* p)
{
}

void wnCrackerBurst_Coll(WnWork* p)
{
}

void wnCrackerBurst_PostColl(WnWork* p)
{
}

s32 wnCracker_Hit(WnWork* p, HitDealt* hit) {
    if (p->state == 0) {
        wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
        wnClearAccelVel(p);
        p->model_hidden = 1;
        p->kind_tail.cracker.effect_key = efRequest(p->gobj, EfKind_P_yakumono_FireWorksAll, p->ef_group[0], 0xCC, p->joints[5]);
        {
            s32 i = HSD_Randi(2);
            wnPlaySFX(p, wnCracker_HitSfxTable[i], 1);
        }
    }
    return 0;
}

