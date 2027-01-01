#include "types.h"
#include "game/sfxid.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "game/efrequest.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbvector.h"
#include "game/wnwork.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnlib.h"
#include "game/lbairride.h"

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnSpitLarge_StateTable[] = {
    { 0, 0x115, { wnSpitLargeFly_Anim, wnSpitLargeFly_Phys, wnSpitLargeFly_Coll, wnSpitLargeFly_PostColl } },
};

WnKindDesc wnSpitLarge_KindDesc = {
    wnSpitLarge_StateTable, NULL, wnSpitLarge_Create, wnSpitLarge_CopyAttr, wnSpitLarge_ReloadParam, wnSpitLarge_Free, wnSpitLarge_Enter, wnSpitLarge_Hit, wnSpitLarge_Expire,
};

void wnSpitLarge_Create(WnWork* p) {
    p->guided = wnAllocGuided(p->owner, &p->params.spitLarge->guided);
    p->kind_tail.spitLarge.effect_timer = p->params.spitLarge->effect_interval;
}

void wnSpitLarge_CopyAttr(WnWork* p) {
    *p->params.spitLarge = *p->data->params.spitLarge;
}

void wnSpitLarge_ReloadParam(WnWork* p) {
    *p->params.spitLarge = *p->data->params.spitLarge;
}

void wnSpitLarge_Enter(WnWork* p) {
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
}

void wnSpitLargeFly_Anim(WnWork* p) {
    if (p->kind_tail.spitLarge.effect_timer <= 0) {
        efRequest(0, EfKind_Starshot, 0, 0x68, &p->pos, &p->forward);
        p->kind_tail.spitLarge.effect_timer = p->params.spitLarge->effect_interval;
    }
    p->kind_tail.spitLarge.effect_timer--;
}

void wnSpitLargeFly_Phys(WnWork* p) {
    WnSpitLargeParams* q;
    wnUpdateGuided(p);
    q = p->params.spitLarge;
    wnTurnTowardTarget(p, q->turn_max, q->speed);
}

void wnSpitLargeFly_Coll(WnWork* p) {
    Vec3 v;
    Vec3 z;
    s32 r;
    wnUpdateEnvColl(p);
    if (p->env_contact) {
        r = 0;
        if (wnHasUnderContact(p) == 0) {
            r = 1;
        } else {
            wnGetUnderContactNormal(p, &v);
            if (lbvector_AngleBetween(&p->vel, (Vec3*)&v) >= 0.017453292f * p->params.spitLarge->contact_angle) {
                r = 1;
            }
        }
        if (r) {
            z.x = z.y = z.z = 0.0f;
            wnSpitLarge_RequestBrokenEffect(p, &z);
            wnPlaySFXAtEmitter(p, SFX_kirby_star_tyak, 0xFF);
            HSD_GObjFree(p->gobj);
        }
    }
}

void wnSpitLargeFly_PostColl(WnWork* p)
{
}

void wnSpitLarge_Free(WnWork* p) {
    wnFreeGuided(p->guided);
}

void wnSpitLarge_RequestBrokenEffect(WnWork* p, Vec3* v) {
    efRequest(0, EfKind_Starshotbroken, 0, 0x68, &p->pos, v);
}

s32 wnSpitLarge_Hit(WnWork* p, HitDealt* hit) { return 0; }

void wnSpitLarge_Expire(WnWork* p) {
    efRequest(0, EfKind_Starshotbroken, 0, 0x68, &p->pos, &p->pos_delta);
    HSD_GObjFree(p->gobj);
}
