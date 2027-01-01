#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grwork.h"
#include "game/efdata.h"
#include "game/gryakuanim.h"
#include "game/efrequest.h"
#include "game/lbvector.h"
#include "game/grlib.h"
#include "game/gryakulib.h"
#include "game/gryakucommon.h"
#include "game/vecinline.h"
#include "game/gryakueffect.h"

void gryakuanim_AllocEfGroup(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    gyp->ef_group = efAllocGroup();
    gyp->var_effect_key = 0;
}

void gryakuanim_FreeEfGroup(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    efKillGroup(gyp->ef_group);
    efFreeGroup(gyp->ef_group);
}

void gryakueffect_RequestAnimlistEffect(HSD_GObj* gobj, s32 id, s32 part, s32 flag, Vec3* pos, Vec3* range, s32 which, f32 f) {
    GroundYaku* gyp = gobj->user_data;
    u16 handle;

    if (flag) {
        __assert("gryakueffect.c", 0x41, "0");
    } else {
        handle = gyp->ef_group;
    }
    switch (id) {
    case EfKind_Change:
    case EfKind_Swordattack1:
    case EfKind_Swordattack2:
    case EfKind_Swordattack3:
    case EfKind_DamageFire:
    case EfKind_DamageFireSmoke:
        efRequest(gyp->gobj, id, handle, 200, gryakucommon_GetJobjByAnchorScope(gyp, part, which));
        break;
    default:
        OSReport("no effect from animlist %d\n", id);
        __assert("gryakueffect.c", 0x4F, "0");
        break;
    }
}

u64 gryakueffect_RequestOrientedWorldEffect(struct HSD_GObj* gobj, struct GroundYakuEffectEntry* eff, struct Vec3* in, struct Vec3* alt, struct Vec3* axis)
{
    GroundYaku* gp = gobj->user_data;
    Vec3 pos;
    Vec3 side;
    Vec3 dir;
    Vec3 tmpVec;

    pos.x = in->x + eff->offset.x;
    pos.y = in->y + eff->offset.y;
    pos.z = in->z + eff->offset.z;
    grGetGravity(&pos, &dir);
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    tmpVec = vecCross(&dir, axis);
    if (lbEqZeroVec(tmpVec) && alt != NULL) {
        tmpVec = vecCross(alt, &dir);
    }
    if (lbEqZeroVec(tmpVec)) {
        side.x = 1.0f;
        side.y = 0.0f;
        side.z = 0.0f;
        tmpVec = vecCross(&side, &dir);
        if (lbEqZeroVec(tmpVec)) {
            __assert("gryakueffect.c", 0xB4, "!lbEqZeroVec(tmpVec)");
        }
    } else {
        lbvector_NormalizeWithAxisFallback(&tmpVec, &tmpVec);
        side = vecCross(&tmpVec, &dir);
        lbvector_NormalizeWithAxisFallback(&side, &side);
    }
    {
        f32 s = eff->axis_scale;
        tmpVec.x = axis->x * s;
        tmpVec.y = axis->y * s;
        tmpVec.z = axis->z * s;
    }
    return efRequest(gobj, eff->id, gp->ef_group, 0x6E, &pos, &dir, &side, &tmpVec);
}

u64 gryakueffect_RequestOrientedModelEffect(struct HSD_GObj* gobj, struct GroundYakuEffectEntry* eff, s32 idx, struct Vec3* alt, struct Vec3* axis, s32 flag)
{
    GroundYaku* gp = gobj->user_data;
    Vec3 pos;
    Vec3 side;
    Vec3 dir;
    Vec3 up;

    if (flag) {
        gryakulib_GetAnchorWorldTranslate(gobj, idx, &pos);
    } else {
        grGetPartsTranslate(idx, &pos);
    }
    pos.x += eff->offset.x;
    pos.y += eff->offset.y;
    pos.z += eff->offset.z;
    grGetGravity(&pos, &dir);
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    up = vecCross(axis, &dir);
    if (lbEqZeroVec(up) && alt != NULL) {
        up = vecCross(alt, &dir);
    }
    if (lbEqZeroVec(up)) {
        if (flag) {
            gryakulib_GetAnchorWorldAxisZ(gobj, idx, &side);
        } else {
            grGetPartsAxisZ(idx, &side);
        }
        up = vecCross(&side, &dir);
        if (lbEqZeroVec(up)) {
            if (flag) {
                gryakulib_GetAnchorWorldAxisX(gobj, idx, &side);
            } else {
                grGetPartsAxisX(idx, &side);
            }
        }
    } else {
        lbvector_NormalizeWithAxisFallback(&up, &up);
        side = vecCross(&dir, &up);
        lbvector_NormalizeWithAxisFallback(&side, &side);
    }
    {
        f32 s = eff->axis_scale;
        up.x = axis->x * s;
        up.y = axis->y * s;
        up.z = axis->z * s;
    }
    return efRequest(gobj, eff->id, gp->ef_group, 0x6E, &pos, &dir, &side, &up);
}

u64 gryakueffect_RequestByEntryMode(HSD_GObj* gobj, GroundYakuEffectEntry* desc, s32 part, Vec3* pos, Vec3* alt, Vec3* axis, s32 flag) {
    f32 f4;
    Vec3 v0;
    Vec3 p1;
    Vec3 v4;
    Vec3 p5;
    Vec3 v1;
    f32 f5;
    GroundYaku* d;
    Vec3 v5;
    switch (desc->kind) {
    case 0:
        d = gobj->user_data;
        v0.x = pos->x + desc->offset.x;
        v0.y = pos->y + desc->offset.y;
        v0.z = pos->z + desc->offset.z;
        return efRequest(gobj, desc->id, d->ef_group, 0x64, &v0);
    case 1:
        if (flag != 0) {
            gryakulib_GetAnchorWorldTranslate(gobj, part, &p1);
        } else {
            grGetPartsTranslate(part, &p1);
        }
        d = gobj->user_data;
        v1.x = p1.x + desc->offset.x;
        v1.y = p1.y + desc->offset.y;
        v1.z = p1.z + desc->offset.z;
        return efRequest(gobj, desc->id, d->ef_group, 0x64, &v1);
    case 2:
        return gryakueffect_RequestOrientedWorldEffect(gobj, desc, pos, alt, axis);
    case 3:
        return gryakueffect_RequestOrientedModelEffect(gobj, desc, part, alt, axis, flag);
    case 4:
        d = gobj->user_data;
        v4.x = pos->x + desc->offset.x;
        v4.y = pos->y + desc->offset.y;
        v4.z = pos->z + desc->offset.z;
        f4 = desc->scale;
        return efRequest(gobj, desc->id, d->ef_group, 0x67, &v4, &f4);
    case 5:
        if (flag != 0) {
            gryakulib_GetAnchorWorldTranslate(gobj, part, &p5);
        } else {
            grGetPartsTranslate(part, &p5);
        }
        d = gobj->user_data;
        v5.x = p5.x + desc->offset.x;
        v5.y = p5.y + desc->offset.y;
        v5.z = p5.z + desc->offset.z;
        f5 = desc->scale;
        return efRequest(gobj, desc->id, d->ef_group, 0x67, &v5, &f5);
    }
    return 0;
}

s32 gryakueffect_IsEffectKeyActive(u64 id) {
    return efIsEffectKeyActive(id);
}

void fn_gryakueffect_DestroyEffectByKey(u64 key) {
    efDestroyByKey(key);
}
