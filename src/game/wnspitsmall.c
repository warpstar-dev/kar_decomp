#include "types.h"
#include "game/sfxid.h"
#include "game/wnlib.h"
#include "game/wnwork.h"
#include "game/lbvector.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/efrequest.h"
#include "game/rider.h"
#include "game/emwork.h"
#include "sysdolphin/baselib/gobj.h"

static void wnSpitSmall_Create(WnWork* p) {
    p->guided = wnAllocGuided(p->owner, &p->params.spitSmall->guided);
}

static void wnSpitSmall_CopyAttr(WnWork* p) {
    *p->params.spitSmall = *p->data->params.spitSmall;
}

static void wnSpitSmall_ReloadParam(WnWork* p) {
    *p->params.spitSmall = *p->data->params.spitSmall;
}

static void wnSpitSmall_Enter(WnWork* p) {
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
}

static void wnSpitSmallFly_Anim(WnWork* p)
{
}

static void wnSpitSmallFly_Phys(WnWork* p) {
    wnUpdateGuided(p);
    wnTurnTowardTarget(p, p->params.spitSmall->turn_max, p->params.spitSmall->speed);
}

static void wnSpitSmallFly_Coll(WnWork* p) {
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
            if (lbvector_AngleBetween(&p->vel, &v) >= 0.017453292f * p->params.spitSmall->contact_angle) {
                r = 1;
            }
        }
        if (r) {
            z.x = z.y = z.z = 0.0f;
            wnSpitSmall_RequestBrokenEffect(p, &z);
            wnPlaySFXAtEmitter(p, SFX_kirby_star_tyak, 0xFF);
            HSD_GObjFree(p->gobj);
        }
    }
}

static void wnSpitSmallFly_PostColl(WnWork* p)
{
}

static void wnSpitSmall_Free(WnWork* p) {
    wnFreeGuided(p->guided);
}

void wnSpitSmall_RequestBrokenEffect(WnWork* p, Vec3* v) {
    efRequest(0, EfKind_Starshotbroken, 0, 0x68, &p->pos, v);
}

static s32 wnSpitSmall_Hit(WnWork* p, HitDealt* a) {
    Vec3 v;
    HSD_GObj* q = a->victim;
    switch (HSD_GObjGetId(q)) {
    case 0x11:
        RiderGObj_GetMachinePosDelta(q, &v);
        break;
    case 0x15:
        Enemy_GetVel(q, &v);
        break;
    default:
        v.x = v.y = v.z = 0.0f;
        break;
    }
    efRequest(0, EfKind_Starshotbroken, 0, 0x68, &p->pos, &v);

    return 1;
}

static void wnSpitSmall_Expire(WnWork* p) {
    efRequest(0, EfKind_Starshotbroken, 0, 0x68, &p->pos, &p->pos_delta);
    HSD_GObjFree(p->gobj);
}

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnSpitSmall_StateTable[] = {
    { 0, 0x10F, { wnSpitSmallFly_Anim, wnSpitSmallFly_Phys, wnSpitSmallFly_Coll, wnSpitSmallFly_PostColl } },
};

WnKindDesc wnSpitSmall_KindDesc = {
    wnSpitSmall_StateTable, NULL, wnSpitSmall_Create, wnSpitSmall_CopyAttr, wnSpitSmall_ReloadParam, wnSpitSmall_Free, wnSpitSmall_Enter, wnSpitSmall_Hit, wnSpitSmall_Expire,
};

