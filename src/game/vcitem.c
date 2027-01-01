#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/random.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/legendarymachine.h"
#include "game/plclearcheckerlib.h"
#include "game/efrequest.h"
#include "game/plclearchecker.h"
#include "game/itwork.h"
#include "game/itmap.h"
#include "game/lbaudio.h"
#include "game/gmglobal.h"
#include "game/itdata.h"
#include "game/rider.h"
#include "game/cpdata.h"
#include "game/flagbits.h"
#include "game/vcdata.h"
#include "sysdolphin/baselib/gobj.h"

void vcStartLegendaryAssembly(VcWork* p, s32 machine, s32 player) {
    LegendaryMachineAssemblyArg m;
    plMarkLegendaryMachineAssembled(player, machine);
    m.pos = p->pos;
    m.up = p->up;
    m.forward = p->forward;
    m.player = player;
    m.machine = machine;
    vcResetAllColAnim(p);
    LegendaryMachine_StartAssembly(&m);
}

void vcUpdatePatchTimers(VcWork* p) {
    if (p->plus_patch_timer < 20) {
        (p->plus_patch_timer)++;
    }
    if (p->minus_patch_timer < 20) {
        (p->minus_patch_timer)++;
    }
}

void Machine_OnTouchItem(VcWork* o, ItWork* it)
{
    f32 lo;
    f32 hi;
    s32 n;
    s32 i;
    s32 slot;
    s32 pl;
    s32 ok;
    s32 kind;
    s32 eff;
    s32 p;
    s32 snd;
    s32 before;
    s32 after;
    s32 bit;
    s64 s1;
    s64 s2;
    ItKindPair ents[10];
    HitInit buf;
    Vec3 pos;

    lo = 0.0f;
    ok = 1;
    hi = lo;
    pl = vcGetRiderPly(o);
    n = Item_CopyKindPairs(it->gobj, ents);
    kind = it->kind;
    eff = 0x11;
    s1 = -1;
    s2 = -1;
    snd = 0x22;
    slot = -1;
    if (kind >= 0x15 && kind <= 0x1A) {
        switch (kind) {
        case 0x17:
        case 0x18:
            slot = 0;
            break;
        case 0x16:
            eff = 0x12;
        case 0x15:
            slot = 1;
            break;
        case 0x1A:
            eff = 0x12;
        case 0x19:
            if (plIsRunAmok(pl) == 0) {
                slot = 2;
            }
            break;
        }
        vcClearTempEffect(o, slot);
    }

    for (i = 0; i < n; i++) {
        s32 t = ents[i].kind;
        if (t < 9 || t == 9) {
            if (t < 9) {
                Machine_GivePatch(o, t, (s32)ents[i].val);
                o->last_patch_stat = ents[i].kind;
            } else {
                vcGiveAllUp(o, (s32)ents[i].val);
            }
            if (CityItem_IsGoodPatch(it->kind) == 1) {
                s32 r;
                s1 = EfKind_P_1_ItemGetPlusAll;
                s2 = EfKind_Powerup;
                snd = 0x23;
                if (o->plus_patch_timer < 0x14) {
                    o->plus_patch_timer = 0x14;
                    r = 1;
                } else {
                    o->plus_patch_timer = r = 0;
                }
                if (r) {
                    cpCheerPatchGet(pl, 1);
                }
            } else {
                s32 r;
                s1 = EfKind_P_1_ItemGetMinusAll;
                snd = 0x24;
                eff = 0x12;
                if (o->minus_patch_timer < 0x14) {
                    o->minus_patch_timer = 0x14;
                    r = 1;
                } else {
                    o->minus_patch_timer = r = 0;
                }
                if (r) {
                    cpCheerPatchGet(pl, 0);
                }
            }
            continue;
        }
        switch (ents[i].kind) {
        case 0x18:
            vcStartHeal(o, ents[i].val, 0);
            eff = 0x13;
            break;
        case 0x19:
            if (vcIsHPLow(o)) {
                cpCheerFullHeal(pl);
            }
            vcStartFullHeal(o);
            eff = 0x13;
            break;
        case 0x1A:
            if (RiderGObj_CanPickUpCopy(o->rider_gobj)) {
                RiderGObj_GiveAbility(o->rider_gobj, (s32)ents[i].val);
                eff = 0x14;
                break;
            }
            return;
        case 0xB:
            lo = ents[i].val;
            break;
        case 0xC:
            hi = ents[i].val;
            break;
        case 0xD:
        case 0xE:
        case 0xF:
        case 0x10:
        case 0x11:
        case 0x12:
        case 0x13:
        case 0x14:
            if (slot != -1) {
                o->temp_effect_stats[slot][ents[i].kind - 0xD] = (s8)ents[i].val;
            }
            break;
        case 0x16:
            if (slot != -1) {
                vcSetChargeItemFlags(o, it->kind);
            }
            break;
        case 0x17:
            o->candy = 1;
            break;
        case 0x1B:
        case 0x1C:
        case 0x1D:
            if (gmIsLegendaryAssembling() == 0) {
                bit = 1 << (ents[i].kind - 0x1B);
                p = vcGetRiderPly(o);
                before = plGetDragoonCollection(p);
                plUpdateDragoonCollection(p, bit);
                after = plGetDragoonCollection(p);
                if (before != after) {
                    cpCheerLegendaryMachine(p, after);
                    if (after == 3) {
                        vcStartLegendaryAssembly(o, 0, p);
                    }
                }
                snd = 0x26;
                eff = 0x15;
            } else {
                ok = 0;
            }
            break;
        case 0x1E:
        case 0x1F:
        case 0x20:
            if (gmIsLegendaryAssembling() == 0) {
                bit = 1 << (ents[i].kind - 0x1E);
                p = vcGetRiderPly(o);
                before = plGetHydraCollection(p);
                plUpdateHydraCollection(p, bit);
                after = plGetHydraCollection(p);
                if (before != after) {
                    cpCheerLegendaryMachine(p, after);
                    if (after == 3) {
                        vcStartLegendaryAssembly(o, 1, p);
                    }
                }
                snd = 0x26;
                eff = 0x15;
            } else {
                ok = 0;
            }
            break;
        case 0x21:
            if (RiderGObj_CanPickUpPowerup(o->rider_gobj)) {
                RiderGObj_GivePowerup(o->rider_gobj, 0);
                break;
            }
            return;
        case 0x23:
            if (RiderGObj_CanPickUpPowerup(o->rider_gobj)) {
                RiderGObj_GivePowerup(o->rider_gobj, 1);
                break;
            }
            return;
        case 0x24:
            if (RiderGObj_CanPickUpPowerup(o->rider_gobj)) {
                RiderGObj_GivePowerup(o->rider_gobj, 2);
                break;
            }
            return;
        case 0x22:
            if (RiderGObj_CanPickUpPowerup(o->rider_gobj)) {
                RiderGObj_GivePowerup(o->rider_gobj, 3);
                break;
            }
            return;
        case 0x25: {
            Trigger_ClearParameterStruct(&buf);
            if (Item_GetFakeItemHitInit(it->gobj, &buf)) {
                eff = 0x16;
                coApplyHitInit(o->coll, 0, &buf);
            }
            break;
        }
        }
    }

    if (slot != -1 || it->kind == 0x1B) {
        vcStartTempEffect(o, it->kind, (hi - lo) * HSD_Randf() + lo);
    }
    plIncrementItemCollectNum(pl, it->kind, it->spawn_tag);
    switch (eff) {
    case 0x14:
        fn_vcPlaySFXUntracked(o, eff, 1);
        break;
    case 0x15:
        lbaudio_PlaySFXFullVolume(eff);
        break;
    default:
        vcPlaySFXOnTrack(o, o->patch_track, eff, 1.0f);
        break;
    }
    cpCheerItemGet(pl, it->kind, it->spawn_tag, it->kind_group);
    if (s1 != -1) {
        fn_Item_GetPrimaryJobjPosition(it->gobj, &pos);
        efRequest(o->gobj, s1, o->ef_group[0], 0x64, &pos);
    }
    if (s2 != -1) {
        f32 f = o->param.patch_ef_scale;
        VcJoint* t = o->joints;
        efRequest(o->gobj, s2, o->ef_group[0], 0xD5,
                    t[stc_vcDataKind[o->kind]->param->center_joint].jobj, &f);
    }
    vcApplyColAnim(o, snd, 0);
    if (ok) {
        Item_AttachToOwner(it->gobj, o->gobj, 1);
    }
}

void vcCheckItemPickup(VcWork* p) {
    HSD_GObj* n;
    ItWork* q;
    if (p->no_item_pickup == 0 && p->rider_gobj != NULL) {
        for (n = HSD_GObjPLinkHead[13]; n != NULL; n = n->next) {
            if (Item_IsPickupEnabled(n) != 0) {
                q = n->user_data;
                if (Trigger_CheckColl(&p->hit_trigger, &q->hit_trigger) != 0) {
                    vcSetExtraHitlag(p, stc_vcCommonParam->powerup_hitlag);
                    vcStartRumble(p, 0, 0);
                    Machine_OnTouchItem(p, q);
                }
            }
        }
    }
}
