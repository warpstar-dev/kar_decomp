#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/random.h"
#include "game/itdata.h"
#include "game/hitcoll.h"
#include "game/itwork.h"
#include "game/rider.h"
#include "game/lbvector.h"
#include "game/rddata.h"
#include "game/rdwork.h"
#include "game/plclearchecker.h"
#include "game/plclearcheckerlib.h"
#include "game/machine.h"

s32 Rider_CheckItemOverlap(RdWork* p, HitCapsule* pos, void (*cb)(RdWork*)) {
    HSD_GObj* gobj;
    for (gobj = HSD_GObjPLinkHead[13]; gobj != NULL; gobj = gobj->next) {
        if (clobject_SlotOverlapsObject(pos, ((ItWork*)gobj->user_data)->coll) && !ItemGObj_GetKindGroup(gobj) && Item_IsModelVisible(gobj)) {
            cb(p);
            return 1;
        }
    }
    return 0;
}

static inline f32 randRange(f32 lo, f32 hi) { f32 r = HSD_Randf(); f32 d = hi - lo; return d * r + lo; }
static void aimDrop(RdWork* a, Vec3* dir, s32 type, f32* f30, f32* f31, f32* f28) {
    s32 cnt;
    f32* range;
    f32 ang;

    *f28 = 0.0f;
    *f31 = *f28;
    *f30 = *f28;
    switch (type) {
    case 2:
        range = stc_rdCommonParam->patch_drop_mode2_range;
        break;
    case 1:
        range = stc_rdCommonParam->patch_drop_mode1_range;
        break;
    case 0:
        range = stc_rdCommonParam->patch_drop_mode0_range;
        break;
    default:
        range = NULL;
        break;
    }
    cnt = a->patch_drop_count;
    ang = 0.017453292f * stc_rdCommonParam->patch_drop_spread * HSD_Randf();
    if (cnt & 1) {
        ang = -ang;
    }
    lbVector_Rotate(dir, 2, ang);
    if (range != NULL) {
        *f30 = 0.017453292f * randRange(range[2], range[3]);
        *f31 = randRange(range[0], range[1]);
        *f28 = randRange(range[4], range[5]);
    }
}

void Rider_DropPatchesByDamage(RdWork* p, Vec3* pos, Vec3* dir, f32* stats, s32 n) {
    if (stc_rdCommonParam->patch_drop_min_damage < (f32)n) {
        Rider_DropPatches(p, stats, 0);
    }
}

static inline BOOL spawnDroppedPatch(RdWork* a, s32 kind, Vec3* pos, Vec3* dir, s32 x, f32 f1, f32 f2)
{
    Vec3 p2;
    p2 = *pos;
    p2.y += stc_rdCommonParam->patch_drop_y_offset;
    if (itlib_SpawnThrowItemWithPickupWait(kind, 3, &p2, dir, x, f1, f2)) {
        plDecrementItemCollectNum(a->player, kind);
        a->item_count++;
        return TRUE;
    }
    return FALSE;
}
s32 var_rdDropStatItemKinds[10] = { 17, 3, 5, 11, 15, 13, 7, 9, 19, 20 };

s32 Rider_SpawnDropPatch(RdWork* a, f32* org, Vec3* d0, f32* b, s32 type, s32* out)
{
    s32 ret;
    Vec3 pos;
    Vec3 dir;
    s32 idx[9];
    f32 f31;
    f32 f30;
    f32 f28;
    f32 ang;
    f32 hi;
    f32 lo;
    s32 i;
    s32 n;
    BOOL ok;
    s32 sel;
    s32 kind;
    s32 kind2;

    dir = *d0;
    ret = 0;
    aimDrop(a, &dir, type, &f30, &f31, &f28);
    ang = PSVECMag(&dir);
    if (ang) {
        lbvector_NormalizeWithAxisFallback(&dir, &pos);
        pos.x *= f28;
        pos.y *= f28;
        pos.z *= f28;
        pos.x += org[0];
        pos.y += org[1];
        pos.z += org[2];
    }
    if (Rider_CanDropAllUp(a, b)) {
        kind = var_rdDropStatItemKinds[9];
        if (spawnDroppedPatch(a, kind, &pos, &dir, stc_rdCommonParam->patch_drop_respawn_frames, f30, f31)) {
            Rider_GiveAllStats(b, a->player, -1);
            ret |= 1;
            *out = a->patch_drop_count - 9;
        }
    } else {
        idx[0] = -1;
        idx[1] = -1;
        idx[2] = -1;
        idx[3] = -1;
        idx[4] = -1;
        idx[5] = -1;
        idx[6] = -1;
        idx[7] = -1;
        idx[8] = -1;
        for (n = i = 0; i < 9; i++) {
            if (b[i] > 0.0f) {
                idx[n] = i;
                n++;
            }
        }
        if (n != 0) {
            sel = idx[HSD_Randi(n)];
            Stat_AddClamped(b, sel, -1);
        } else {
            sel = -1;
        }
        ok = (sel != -1) ? (kind2 = var_rdDropStatItemKinds[sel], spawnDroppedPatch(a, kind2, &pos, &dir, stc_rdCommonParam->patch_drop_respawn_frames, f30, f31)) : FALSE;
        if (ok) {
            ret |= 1;
            *out = a->patch_drop_count - 1;
        }
    }
    return ret;
}

s32 Rider_CanDropAllUp(RdWork* p, f32* stats) {
    s32 i;
    s32 n;

    if (p->patch_drop_count >= 9) {
        for (n = i = 0; i < 9; i++) {
            if (stats[i] > 0.0f) {
                n++;
            }
        }
        if (n >= 9) {
            return 1;
        }
    }
    return 0;
}

void Rider_DropPatches(RdWork* a, f32* stats, s32 patch_drop_mode) {
    s32 add;
    s32 k;
    s32 i;
    s32 n;
    f32* p;
    s32 b;

    if (Rider_IsInCity() == 0) {
        return;
    }
    if (patch_drop_mode == 0) {
        b = stc_rdCommonParam->patch_drop_mode0_count;
    } else {
        p = stats;
        for (i = 0, n = 0; i < 9; p++, i++) {
            if (*p > 0.0f) {
                n += *p;
            }
        }
        if (patch_drop_mode == 2) {
            b = n * stc_rdCommonParam->patch_drop_mode2_factor;
        } else {
            b = n * stc_rdCommonParam->patch_drop_mode1_factor;
        }
    }
    if (patch_drop_mode != 1) {
        add = 0;
        k = plGetHydraCollection(a->player);
        k += plGetDragoonCollection(a->player);
        k -= a->piece_drop_count;
        if (patch_drop_mode == 2) {
            if (k > 0) {
                add = k;
            }
        } else if (k > 0) {
            if (HSD_Randi(stc_rdCommonParam->piece_drop_roll_max) < k) {
                add = 1;
            }
        }
        b += add;
        a->piece_drop_count += add;
    }
    if (a->patch_drop_count != 0) {
        a->patch_drop_count += b;
        a->patch_drop_mode = patch_drop_mode;
    } else {
        a->patch_drop_count = b;
        a->item_count = 0;
        a->patch_drop_cooldown = 0;
        a->patch_drop_mode = patch_drop_mode;
    }
}

/* counts with inline locals: both start from one zero */
static inline s32 collectSlots(s32* idx, s32 bits1, s32 bits2)
{
    s32 i; s32 j; s32 n;
    n = j = i = 0;
    for (; i < 3; i++) {
        if (bits1 & (1 << i)) {
            idx[j] = i;
            j++;
            n++;
        }
    }
    for (i = 0; i < 3; i++) {
        if (bits2 & (1 << i)) {
            idx[j] = i + 3;
            j++;
            n++;
        }
    }
    return n;
}
s32 Rider_TickDropPiece(RdWork* p, f32* b)
{
    RdWork* a = p;
    s32 ret;
    Vec3 v;
    Vec3 pos;
    Vec3 dir;
    s32 idx[6];
    f32 f31;
    f32 f30;
    f32 f28;
    f32 ang;
    s32 bits1;
    s32 bits2;
    s32 kind;

    ret = 0;
    v = a->forward;
    if (a->patch_drop_mode == 1) {
        v.x = -a->forward.x;
        v.y = -a->forward.y;
        v.z = -a->forward.z;
    }
    dir = v;
    aimDrop(a, &dir, a->patch_drop_mode, &f30, &f31, &f28);
    ang = PSVECMag(&dir);
    if (ang) {
        lbvector_NormalizeWithAxisFallback(&dir, &pos);
        pos.x *= f28;
        pos.y *= f28;
        pos.z *= f28;
        pos.x += a->center.x;
        pos.y += a->center.y;
        pos.z += a->center.z;
    }
    bits1 = plGetHydraBits(a->player);
    bits2 = plGetDragoonBits(a->player);
    idx[0] = -1;
    idx[1] = -1;
    idx[2] = -1;
    idx[3] = -1;
    idx[4] = -1;
    idx[5] = -1;
    a->piece_kind = idx[HSD_Randi(collectSlots(idx, bits1, bits2))] + 0x37;
    kind = a->piece_kind;
    if (kind != -1) {
        if (spawnDroppedPatch(a, kind, &pos, &dir, stc_rdCommonParam->patch_drop_respawn_frames, f30, f31)) {
            if (a->piece_kind >= 0x3a) {
                bits2 = plGetDragoonBits(a->player);
                bits2 ^= 1 << (a->piece_kind - 0x3a);
                plSetDragoonBits(a->player, bits2);
            } else {
                bits1 = plGetHydraBits(a->player);
                bits1 ^= 1 << (a->piece_kind - 0x37);
                plSetHydraBits(a->player, bits1);
            }
            a->patch_drop_cooldown = stc_rdCommonParam->patch_drop_cooldown;
            ret = a->patch_drop_count - 1;
            a->piece_drop_count--;
        }
    }
    return ret;
}

static inline void finishPatchDrop(RdWork* a)
{
    if (a->machine_gobj != NULL) {
        Rider_UpdateRaceStats(a);
    }
    Rider_ReloadParam(a);
    a->patch_drop_cooldown = stc_rdCommonParam->patch_drop_cooldown;
}

s32 Rider_TickDropPatch(RdWork* a, f32* b)
{
    Vec3 v;
    s32 ret;

    v = a->forward;
    ret = 0;
    if (a->item_count >= stc_rdCommonParam->patch_drop_burst_threshold) {
        if (Rider_CanDropAllUp(a, b)) {
            Rider_GiveAllStats(b, a->player, -1);
        } else {
            s32 i;
            s32 n;
            s32 idx[9];
            idx[0] = -1;
            idx[1] = -1;
            idx[2] = -1;
            idx[3] = -1;
            idx[4] = -1;
            idx[5] = -1;
            idx[6] = -1;
            idx[7] = -1;
            idx[8] = -1;
            for (n = i = 0; i < 9; i++) {
                if (b[i] > 0.0f) {
                    idx[n] = i;
                    n++;
                }
            }
            if (n != 0) {
                i = HSD_Randi(n);
                Stat_AddClamped(b, idx[i], -1);
            }
        }
        finishPatchDrop(a);
        ret = a->patch_drop_count - 1;
    } else {
        if (a->patch_drop_mode == 1) {
            v.x = -a->forward.x;
            v.y = -a->forward.y;
            v.z = -a->forward.z;
        }
        if (Rider_SpawnDropPatch(a, &a->center.x, (Vec3*)&v, b, a->patch_drop_mode, &ret)) {
            finishPatchDrop(a);
        }
    }
    return ret;
}

void Rider_TickDropPatches(RdWork* a, f32* stats) {
    s32 i;
    s32 r;
    s32 n;
    f32* p;

    r = a->patch_drop_count;
    if (a->patch_drop_count) {
        if (a->patch_drop_cooldown == 0) {
            if (a->piece_drop_count != 0) {
                r = Rider_TickDropPiece(a, stats);
            } else {
                p = stats;
                for (i = 0, n = 0; i < 9; p++, i++) {
                    if (*p > 0.0f) {
                        n += *p;
                    }
                }
                if (n != 0) {
                    r = Rider_TickDropPatch(a, stats);
                } else {
                    r = 0;
                }
            }
        }
        a->patch_drop_cooldown -= 1;
    }
    a->patch_drop_count = r;
}

void Rider_ClearTempEffects(RdWork* p) {
    s32 i;
    for (i = 0; i < 3; i++) {
        Rider_ClearTempEffect(p, i);
    }
}

void Rider_ClearTempEffect(RdWork* p, s32 i) {
    p->temp_effect_stats[i][0] = 0;
    p->temp_effect_stats[i][1] = 0;
    p->temp_effect_stats[i][2] = 0;
    p->temp_effect_stats[i][3] = 0;
    p->temp_effect_stats[i][4] = 0;
    p->temp_effect_stats[i][5] = 0;
    p->temp_effect_stats[i][6] = 0;
    p->temp_effect_stats[i][7] = 0;
    p->temp_effect_stats[i][8] = 0;
    p->temp_effect_timer[i] = 0;
    p->temp_effect_kind[i] = 0;
}

void Rider_SetTempEffectStats(RdWork* p, s32 i, s32* src) {
    p->temp_effect_stats[i][0] = src[0];
    p->temp_effect_stats[i][1] = src[1];
    p->temp_effect_stats[i][2] = src[2];
    p->temp_effect_stats[i][3] = src[3];
    p->temp_effect_stats[i][4] = src[4];
    p->temp_effect_stats[i][5] = src[5];
    p->temp_effect_stats[i][6] = src[6];
    p->temp_effect_stats[i][7] = src[7];
    p->temp_effect_stats[i][8] = src[8];
}

void Rider_StartTempEffectSFX(RdWork* p, s32 kind) {
    s32 anim;
    s32 idx;

    idx = -1;
    anim = -1;

    switch (kind) {
    case 23:
        idx = 0;
        anim = 0x36;
        break;
    case 24:
        idx = 0;
        anim = 0x37;
        break;
    case 21:
        idx = 1;
        anim = 0x38;
        break;
    case 22:
        idx = 1;
        anim = 0x32;
        break;
    case 25:
        idx = 2;
        anim = 0x30;
        break;
    case 26:
        idx = 2;
        break;
    }
    if (idx != -1) {
        Rider_StopTrack(p, p->temp_effect_sfx[idx]);
        if (anim != -1) {
            Rider_PlaySFXOnTrack(p, p->temp_effect_sfx[idx], anim, 1.0f);
        }
    }
}

void Rider_StopTempEffectSfx(RdWork* p) {
    s32 i;
    for (i = 0; i < 3; i++) {
        Rider_StopTrack(p, p->temp_effect_sfx[i]);
    }
    Rider_StopTrack(p, p->candy_sfx);
}

void Rider_TickTempEffectTimers(RdWork* p) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (p->temp_effect_timer[i] != 0) {
            p->temp_effect_timer[i]--;
            if (p->temp_effect_timer[i] == 0) {
                Rider_ClearTempEffect(p, i);
                Rider_StopTrack(p, p->temp_effect_sfx[i]);
                if (p->machine_gobj != NULL) {
                    MachineGObj_ClearTempEffect(p->machine_gobj, i);
                }
            }
        }
    }
}

void Rider_TickCandyTimer(RdWork* p) {
    if (p->candy_timer != 0) {
        (p->candy_timer)--;
        if (p->candy_timer <= 0) {
            Rider_StopTrack(p, p->candy_sfx);
            if (p->machine_gobj != NULL) {
                MachineGObj_EndCandy(p->machine_gobj);
            }
        }
    }
}

void Rider_StartRunAmok(RdWork* p, s32 arg) {
    ItKindPairs* t = itdata_GetKindPairs(0x19);
    s32 i;
    s32 id;

    p->temp_effect_stats[2][0] = 0;
    p->temp_effect_stats[2][1] = 0;
    p->temp_effect_stats[2][2] = 0;
    for (i = 0; i < t->count; i++) {
        id = t->pairs[i].kind;
        switch (id) {
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
            p->temp_effect_stats[2][id - 13] = (s8)t->pairs[i].val;
            break;
        }
    }
    p->temp_effect_timer[2] = arg;
    p->temp_effect_kind[2] = 0x19;
}
