#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/trig_inline.h"
#include "msl/math_inline.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/plclearchecker.h"
#include "game/grlib.h"
#include "game/gmlib.h"
#include "game/itdata.h"
#include "game/mpcoll.h"
#include "game/grcolltypes.h"
#include "game/gryakubreakcommon.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/gryakulib.h"
#include "game/grcommon.h"
#include "game/wnlib.h"
#include "game/vecinline.h"
#include "game/lbvector.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/plclearcheckerlib.h"
#include "game/gryakulasergate.h"

static inline f32 calcHitDamage(MpColl* mcp, GrColl* coll, s32 face, Vec3* pos)
{
    f32 k = mcp->weight;
    f32 d = grGetImpactSpeed(0.017453292f * grDataCommon->impactAngle, &mcp->vel, coll, face, pos);
    return k * (d * d);
}

static inline f32 calcBreakSpeedLoss(GrYakuDamageFalloff* p, f32 e)
{
    f32 f = 0.0f;
    if (p->var_speed_loss_range > 0.0f) {
        f = p->speed_loss * (1.0f - e / p->var_speed_loss_range);
        if (f < 0.0f) {
            f = 0.0f;
        }
    }
    return f;
}

s32 gryakubreakcommon_ApplyDamageFalloffToBreakGauge(void* falloff, MpColl* mcp, GrColl* coll, s32 face, Vec3* pos, f32* hp)
{
    GrYakuDamageFalloff* p = falloff;
    f32 dmg = calcHitDamage(mcp, coll, face, pos);

    *hp -= dmg;
    if (*hp <= 0.0f) {
        mcp->break_speed_loss = calcBreakSpeedLoss(p, -*hp);
        mcp->var_broke_yaku = 1;
        return 1;
    }
    return 0;
}

s32 gryakubreakcommon_TestDamageFalloffThreshold(GrYakuDamageFalloff* falloff, MpColl* mcp, GrColl* coll, s32 face, Vec3* pos)
{
    GrYakuDamageFalloff* p = falloff;
    f32 dmg = calcHitDamage(mcp, coll, face, pos);
    f32 e;

    e = dmg - p->hp;
    if (e >= 0.0f) {
        mcp->break_speed_loss = calcBreakSpeedLoss(p, e);
        mcp->var_broke_yaku = 1;
        return 1;
    }
    return 0;
}

void gryakubreakcommon_SpawnItems(GroundYaku* gyp, GrYakuBreakPowerUp* desc, Vec3* pos, s32 flag)
{
    switch (desc->kind) {
    case 0:
        gryakubreakcommon_SpawnRingItems(gyp, desc, flag);
        break;
    case 1:
        gryakubreakcommon_SpawnDirectedItems(gyp, desc, pos, flag);
        break;
    default:
        __assert("gryakubreakcommon.c", 0xAF, "0");
        break;
    }
}

static inline f32 rnd_3(void) { return HSD_Randf(); }

void gryakubreakcommon_SpawnRingItems(GroundYaku* gyp, GrYakuBreakPowerUp* desc, s32 flag)
{
    Vec3 pos;
    Vec3 v;
    GrYakuBreakRingParam* ringParam = desc->ring;
    s32 i;

    if (flag != 0) {
        gryakulib_GetAnchorWorldTranslate(gyp->gobj, desc->anchor_joint, &pos);
    } else {
        grGetPartsTranslate(desc->anchor_joint, &pos);
    }
    pos.x += desc->offset.x;
    pos.y += desc->offset.y;
    pos.z += desc->offset.z;
    for (i = 0; i < desc->num; i++) {
        f32 ang;
        f32 r;
        s32 id;
        HSD_GObj* p;

        ang = 6.283185307179586 * ((f32)i + rnd_3()) / desc->num;
        if (!(ringParam->rangeOut >= ringParam->rangeIn)) {
            __assert("gryakubreakcommon.c", 0xD9, "ringParam->rangeOut >= ringParam->rangeIn");
        }
        { f32 f = HSD_Randf(); f32 d = ringParam->rangeOut - ringParam->rangeIn; r = d * f + ringParam->rangeIn; }
        v.x = r * gryakubreakcommon_cos(ang) + pos.x;
        v.y = pos.y;
        v.z = r * gryakubreakcommon_sin(ang) + pos.z;
        if (desc->event_item != -1) {
            id = CityItem_GetEventItem(desc->event_item);
        } else {
            id = CityItemSpawn_GetRandomBreakItem(desc->gene_group, desc->item_group);
        }
        if (id != -1 && (p = itlib_SpawnArcedThrowItem(id, desc->spawn_tag, &pos, &v, 0, 0.017453292f * ringParam->angle)) != NULL) {
            Item_SetPickupWait(p, desc->respawn_timer);
        }
    }
}

#define TWO_PI 6.283185307179586
#define PI 3.141592653589793
#define HALF_PI 1.5707963267948966
#define QUARTER_PI 0.7853981633974483

f32 gryakubreakcommon_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

f32 gryakubreakcommon_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

static inline f32 lerpf(f32 a, f32 b, f32 t)
{
    f32 d = b - a; return d * t + a;
}

void gryakubreakcommon_SpawnDirectedItems(GroundYaku* gyp, GrYakuBreakPowerUp* shot, Vec3* dir, s32 flag)
{
    Vec3 pos;
    Vec3 side;
    Vec3 n;
    Vec3 perp;
    Mtx mtx;
    GrYakuBreakRingParam* p = shot->ring;
    u8 straight = 0;
    f32 step = (2.0f * (0.017453292f * p->angle)) / (f32)shot->num;
    f32 len;
    f64 a;
    f32 d;
    s32 i;

    if (flag != 0) {
        gryakulib_GetAnchorWorldTranslate(gyp->gobj, shot->anchor_joint, &pos);
    } else {
        grGetPartsTranslate(shot->anchor_joint, &pos);
    }
    pos.x += shot->offset.x;
    pos.y += shot->offset.y;
    pos.z += shot->offset.z;
    grGetGravity(&pos, &n);
    lbvector_NormalizeWithAxisFallback((Vec3*)&n, (Vec3*)&n);
    d = vlInner(dir, &n);
    perp.x = n.x * d;
    perp.y = n.y * d;
    perp.z = n.z * d;
    side.x = dir->x - perp.x;
    side.y = dir->y - perp.y;
    side.z = dir->z - perp.z;
    if (lbEqZeroVec(side)) {
        len = PSVECMag((Vec3*)dir);
        straight = 1;
    } else {
        len = PSVECMag((Vec3*)&side);
        lbvector_NormalizeWithAxisFallback((Vec3*)&side, (Vec3*)&side);
    }
    lbvector_NormalizeWithAxisFallback((Vec3*)dir, (Vec3*)&perp);
    if (straight || (a = fabs(perp.x * side.x + perp.y * side.y + perp.z * side.z), a <= gryakubreakcommon_cos(0.017453292f * p->var_full_ring_tilt)))
    {
        step = 6.283185307179586 / shot->num;
        side.x = 1.0f;
        side.y = 0.0f;
        side.z = 0.0f;
    }
    PSMTXRotAxisRad((MtxPtr)mtx, (Vec3*)&n, -(0.017453292f * p->angle));
    PSMTXMultVec((MtxPtr)mtx, (Vec3*)&side, (Vec3*)&side);
    for (i = 0; i < shot->num; i++) {
        f32 r = HSD_Randf();
        f32 speed = lerpf(p->rangeIn, p->rangeOut, HSD_Randf());
        f32 size = len * lerpf(p->speed_min, p->speed_max, HSD_Randf());
        s32 id;
        HSD_GObj* obj;
        PSMTXRotAxisRad((MtxPtr)mtx, (Vec3*)&n, step * ((f32)i + r));
        PSMTXMultVec((MtxPtr)mtx, (Vec3*)&side, (Vec3*)&perp);
        if (shot->event_item != -1) {
            id = CityItem_GetEventItem(shot->event_item);
        } else {
            id = CityItemSpawn_GetRandomBreakItem(shot->gene_group, shot->item_group);
        }
        if (id != -1 && (obj = itlib_SpawnThrowItem(id, shot->spawn_tag, &pos, &perp, 0.017453292f * speed, size)) != NULL) {
            Item_SetPickupWait(obj, shot->respawn_timer);
        }
    }
}

s32 gryakubreakcommon_ResolveBreakCreditPlayer(MpColl* mcp)
{
    s32 player = 5;
    HSD_GObj* owner = mcp->owner;
    if (owner != NULL) {
        switch (HSD_GObjGetId(owner)) {
        case 17:
            player = RiderGObj_GetPly(owner);
            break;
        case 16:
            player = MachineGObj_GetRiderPly(owner);
            break;
        case 23:
            player = WeaponGObj_GetOwnerPly(owner);
            break;
        default:
            player = 5;
            break;
        }
    }
    if (player == 5) {
        for (player = 0; player < 5; player++) {
            if (plGetPKind(player) != 4) {
                break;
            }
        }
    }
    if (player == Gm_Player_None) {
        __assert("gryakubreakcommon.c", 0x1A5, "player != Gm_Player_None");
    }
    return player;
}

void grYakuIncrementBreakNum(struct HSD_GObj* gobj, s32 ply)
{
    plIncrementYakuBreakNumKind(ply, grYakuGetKind(gobj));
}
