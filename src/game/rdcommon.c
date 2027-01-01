#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/plclearchecker.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/lbrumble.h"
#include "game/lbvector.h"
#include "game/lbairride.h"
#include "game/rddata.h"
#include "game/lbkdcoll.h"
#include "game/machine.h"
#include "game/rdmash.h"
#include "game/lbcblist.h"
#include "game/plwork.h"
#include "game/gmglobal.h"
#include "game/grlib.h"
#include "game/mnlib.h"
#include "game/wnlib.h"

void Rider_ClearAllVel(RdWork* p) {
    p->vel.x = p->vel.y = p->vel.z = 0.0f;
    p->knockback_vel.x = p->knockback_vel.y = p->knockback_vel.z = 0.0f;
    Rider_ClearAccel(p);
    Rider_ClearPush(p);
    Rider_ClearMoveVel(p);
}

void Rider_ClearAccel(RdWork* p) {
    p->accel.x = p->accel.y = p->accel.z = 0.0f;
}

void Rider_ResetGroundVelMax(RdWork* p) {
    p->ground_vel_max = p->ground_vel_max_default;
    p->move_vel_max = p->air_vel_max;
}

void Rider_ResetAirVelMax(RdWork* p) {
    p->air_vel_max = p->air_vel_max_default;
    p->move_vel_max = p->air_vel_max;
}

void Rider_ClearMoveVel(RdWork* p) {
    p->move_vel.x = p->move_vel.y = p->move_vel.z = 0.0f;
    p->move_accel.x = p->move_accel.y = p->move_accel.z = 0.0f;
}

void Rider_ClearPush(RdWork* p) {
    p->ground_push.push.x = p->ground_push.push.y = p->ground_push.push.z = 0.0f;
    p->ground_push.id = -1;
    p->conveyor_push.push.x = p->conveyor_push.push.y = p->conveyor_push.push.z = 0.0f;
    p->conveyor_push.id = -1;
}

void Rider_UpdateGroundedMovementVectors(RdWork* p, struct Vec3* b, struct Vec3* c) {
    lbvector_NormalizeWithAxisFallback(c, &p->up);
    lbvector_CrossNormalize(&p->up, b, &p->side);
    lbvector_CrossNormalize(&p->side, &p->up, &p->forward);
}

void Rider_ApplyModelMatrix(RdWork* p) {
    JObj_SetOrientationMtx(p->parts[0].jobj, &p->forward, &p->up, &p->pos, p->base_scale * p->model_scale);
}

void Rider_ClearAllInput(RdWork* p) {
    p->stickX = p->stickY = 0;
    p->saved_nml_stickX = p->saved_nml_stickY = 0.0f;
    p->saved_nml_subStickX = p->saved_nml_subStickY = 0.0f;
    p->saved_nml_analog = 0.0f;
    p->saved_button = 0;
    p->var_saved_input_used = 0;
    p->var_save_input = 0;
    Rider_ClearInput(p);
}

void Rider_ClearInput(RdWork* p) {
    p->nml_stickX = p->nml_stickY = p->last_nml_stickX = p->last_nml_stickY = 0.0f;
    p->nml_subStickX = p->nml_subStickY = p->last_nml_subStickX = p->last_nml_subStickY = 0.0f;
    p->nml_analog = p->last_nml_analog = 0.0f;
    p->last_button = 0;
    p->trigger = p->release = 0;
    p->button = 0;
    p->stick_frames_right = p->stick_frames_left = p->stick_frames_up = p->stick_frames_down = 0xFE;
    p->dpad_stickX = p->dpad_stickY = 0.0f;
}

static inline f32 myabs(f32 v) {
    if (v < 0.0f) {
        return -v;
    }
    return v;
}
static inline f32 norm(f32 y, f32 z) {
    f32 off;
    if (y < z) {
        off = stc_rdCommonParam->dzy;
    } else {
        off = -stc_rdCommonParam->dzy;
    }
    return (y + off) / (stc_rdCommonParam->stick_max_y - stc_rdCommonParam->dzy);
}
void Rider_ApplyStickCurves(RdWork* p, f32* outx, f32* outy) {
    f32 x = p->nml_stickX;
    f32 y = p->nml_stickY;
    f32 r;
    f32 off;
    f32 ay;
    f32 z;
    if (x) {
        RdCommonParam* d = stc_rdCommonParam;
        r = lbvector_LerpFloatTableSample(d->curveX, 0.1f,
                        (__fabs(x) - d->dzx) / (d->stick_max_x - d->dzx));
        if (x < 0.0f) {
            x = -r;
        } else {
            x = r;
        }
    }
    z = 0.0f;
    if (y != z) {
        y = norm(y, z);
        ay = myabs(y);
        if (1.0f != ay) {
            r = lbvector_LerpFloatTableSample(stc_rdCommonParam->curveY, 0.1f, ay);
            if (y < 0.0f) {
                y = -r;
            } else {
                y = r;
            }
        }
    }
    *outx = x;
    *outy = y;
}

void Rider_RunInterruptCallbacks(RdWork* p) {
    if (p->state_on_interrupt != NULL) {
        p->state_on_interrupt(p);
    }
    if (p->ability_on_interrupt != NULL) {
        p->ability_on_interrupt(p);
    }
}

void Rider_StartRumble(RdWork* p, s32 a, s32 c) {
    if (plGetRumble(p->player) != 0) {
        lbRumbleAdd(p->controller_index, a, a, c);
    }
}

static inline void rumbleGObj(HSD_GObj* gobj, const s32 a, s32 b)
{
    u8* ud = gobj->user_data;

    if (plGetRumble(ud[8])) {
        lbRumbleAdd(ud[9], a, a, b);
    }
}

void Rider_StartRumbleAll(s32 a, s32 b)
{
    HSD_GObj* gobj;

    for (gobj = HSD_GObjPLinkHead[10]; gobj != NULL; gobj = gobj->next) {
        rumbleGObj(gobj, a, b);
    }
}

void Rider_StopRumble(RdWork* p, s32 id) {
    if (plGetRumble(p->player) != 0) {
        HSD_PadRumbleRemoveId(p->controller_index, id);
    }
}

void Rider_StopPadRumble(RdWork* rd) {
    if (plGetRumble(rd->player) != 0) {
        lbStopRumble(rd->controller_index);
    }
}

void Rider_CopyInputToMachine(RdWork* p) {
    f32 x = p->nml_stickX;
    f32 y = p->nml_stickY;
    f32 r;
    f32 ay;
    f32 z;
    if (x) {
        RdCommonParam* d = stc_rdCommonParam;
        r = lbvector_LerpFloatTableSample(d->curveX, 0.1f,
                        (__fabs(x) - d->dzx) / (d->stick_max_x - d->dzx));
        if (x < 0.0f) {
            x = -r;
        } else {
            x = r;
        }
    }
    z = 0.0f;
    if (y != z) {
        y = norm(y, z);
        ay = myabs(y);
        if (1.0f != ay) {
            r = lbvector_LerpFloatTableSample(stc_rdCommonParam->curveY, 0.1f, ay);
            if (y < 0.0f) {
                y = -r;
            } else {
                y = r;
            }
        }
    }
    MachineGObj_SetInput(p->machine_gobj, y, x, (p->button >> 8) & 1);
}

void RdMash_ClearChanged(RdMash* s) {
    s->changed = 0;
}

void Rider_ClearMashChanged(RdWork* p) {
    p->mash.changed = 0;
}

void RdMash_ClearCount(RdMash* s) {
    s->count = s->max = 0;
}

void Rider_ClearMashCount(RdWork* p) {
    p->mash.count = p->mash.max = 0;
}

void RdMash_Start(RdMash* s, f32 timer, s32 counting, s32 accept_button) {
    s->timer = timer;
    s->dy = 0;
    s->dx = 0;
    s->counting = counting;
    s->accept_button = accept_button;
    if (s->counting) {
        s->count = 0;
        s->max = stc_rdDataCommon->var_mash_param->max;
    }
}

void Rider_StartMash(RdWork* o, s32 a, s32 b, f32 t) {
    RdMash_Start(&o->mash, t, a, b);
}

s32 RdMash_Update(RdWork* o, RdMash* s, f32 dt) {
    s32 r = 0;
    s8 ox;
    s8 oy;
    if (s->accept_button && (o->trigger & 0x100)) {
        s->timer -= dt;
        r = 1;
    }
    ox = s->dx;
    oy = s->dy;
    if (o->nml_stickX < -stc_rdCommonParam->mash_stick_threshold) {
        s->dx = -1;
    } else if (o->nml_stickX > stc_rdCommonParam->mash_stick_threshold) {
        s->dx = 1;
    }
    if (o->nml_stickY < -stc_rdCommonParam->mash_stick_threshold) {
        s->dy = -1;
    } else if (o->nml_stickY > stc_rdCommonParam->mash_stick_threshold) {
        s->dy = 1;
    }
    if (ox != s->dx || oy != s->dy) {
        s->timer -= dt;
        r = 1;
    }
    if (r && s->counting) {
        s->changed = 1;
        s->count++;
        if (s->count >= s->max) {
            s->count = 0;
        }
    } else {
        s->changed = 0;
    }
    return r;
}

s32 Rider_UpdateMash(RdWork* o, f32 dt) {
    s32 r = 0;
    s8 oy;
    s8 ox;
    if (o->mash.accept_button && (o->trigger & 0x100)) {
        o->mash.timer -= dt;
        r = 1;
    }
    ox = o->mash.dx;
    oy = o->mash.dy;
    if (o->nml_stickX < -stc_rdCommonParam->mash_stick_threshold) {
        o->mash.dx = -1;
    } else if (o->nml_stickX > stc_rdCommonParam->mash_stick_threshold) {
        o->mash.dx = 1;
    }
    if (o->nml_stickY < -stc_rdCommonParam->mash_stick_threshold) {
        o->mash.dy = -1;
    } else if (o->nml_stickY > stc_rdCommonParam->mash_stick_threshold) {
        o->mash.dy = 1;
    }
    if (ox != o->mash.dx || oy != o->mash.dy) {
        o->mash.timer -= dt;
        r = 1;
    }
    if (r && o->mash.counting) {
        o->mash.changed = 1;
        o->mash.count++;
        if (o->mash.count >= o->mash.max) {
            o->mash.count = 0;
        }
    } else {
        o->mash.changed = 0;
    }
    return r;
}

f32 Rider_GetNmlStickY(RdWork* o) {
    return o->nml_stickY;
}

void Rider_EnterDefaultState(RdWork* o) {
    RdWorkFn f = rdKindDescTable[o->kind]->var_resume_enter;
    if (f != NULL) {
        f(o);
    }
}

void Rider_DamageStart(RdWork* o) {
    RdWorkFn f = rdKindDescTable[o->kind]->damage_start;
    if (f != NULL) {
        f(o);
    }
}

void Rider_DamageEnd(RdWork* o) {
    RdWorkFn f = rdKindDescTable[o->kind]->damage_end;
    if (f != NULL) {
        f(o);
    }
}

void Rider_ResetPosHistory(RdWork* o) {
    f32 z = 0.0f;
    o->prev_pos = o->pos;
    o->pos_delta.z = z;
    o->pos_delta.y = z;
    o->pos_delta.x = z;
    o->prev_pos_delta.z = z;
    o->prev_pos_delta.y = z;
    o->prev_pos_delta.x = z;
    Rider_UpdateCoursePos(o);
    Rider_ActivateAndUpdateHitTrigger(o);
}

void Rider_RunCallbacks(RdWork* p) {
    p->cb_list = lbCbListRun(p->cb_list);
}

void fn_Rider_SetPlasmaIdleSpark(RdWork* o, s32 on, RdWorkFn clear_charge) {
    o->var_idle_spark = on;
    o->var_clear_charge_cb = clear_charge;
}

void Rider_GiveStat(RdWork* o, s32 idx, s32 amount) {
    Stat_AddClamped(o->stats.a, idx, amount);
    Rider_ReloadParam(o);
}

void Rider_GiveAllStats(f32* stats, s32 ply, s32 amount) {
    Stat_AddClampedAll(stats, amount);
    plSetAllUpCollected(ply, amount + plGetAllUpCollected(ply));
}

void Rider_GetStats(RdWork* o, PlBlk24* out) {
    *out = o->stats;
}

void Rider_UpdateRaceStats(RdWork* o) {
    if (o->race_started) {
        Rider_ApplyStatsToMachine(o);
        Rider_StoreMachineStats(o);
    }
}

void Rider_StoreMachineStats(RdWork* o) {
    MachineGObj_GetStats(o->machine_gobj, &o->stats);
    plStoreStats(o->player, &o->stats);
    plStoreHp(o->player, MachineGObj_GetHp(o->machine_gobj));
    plSetHpMax(o->player, MachineGObj_GetHpMax(o->machine_gobj));
}

void Rider_StorePlayerState(RdWork* o) {
    PlBlk24 s;
    plStorePosition(o->player, &o->pos);
    plStoreForwardAndUpVector(o->player, &o->forward, &o->up);
    if (Rider_IsOnMachine(o)) {
        MachineGObj_GetStats(o->machine_gobj, &o->stats);
        plStoreStats(o->player, &o->stats);
        plStoreHp(o->player, MachineGObj_GetHp(o->machine_gobj));
        plSetHpMax(o->player, MachineGObj_GetHpMax(o->machine_gobj));
    } else {
        s = o->stats;
        plStoreStats(o->player, &s);
    }
}

s32 Rider_IsHidden(RdWork* o) {
    if (o->state_hidden || o->hidden || o->hidden_by_machine) {
        return 1;
    }
    return 0;
}

s32 Rider_GetRaceRank(RdWork* o) {
    return gmGetRaceRank(o->player);
}

void Rider_ClearPickupBlock(RdWork* o) {
    o->var_block_copy_pickup = 0;
    o->var_block_powerup_pickup = 0;
}

s32 Rider_CanStartCopyShuffle(RdWork* o) {
    if (!o->copy_shuffle && !o->no_copy_shuffle) {
        return 1;
    }
    return 0;
}

void Rider_RunAbilityInterrupt(RdWork* o) {
    if (o->copy_kind != COPYKIND_NONE || o->powerup_kind != -1) {
        if (o->state_on_interrupt != NULL) {
            (o->state_on_interrupt)(o);
        }
        if (o->ability_on_interrupt != NULL) {
            (o->ability_on_interrupt)(o);
        }
    }
}

void Rider_AbilityClearQueued(RdWork* o) {
    if (o->queued_ability_kind != -1 || o->queued_powerup_kind != -1) {
        Rider_RemoveHat(o);
        o->queued_ability_kind = -1;
        o->queued_powerup_kind = -1;
    }
}

s32 Rider_CanPickUpCopy(RdWork* o) {
    if (!o->var_block_copy_pickup && !o->no_copy_pickup && !o->copy_shuffle && !o->no_copy_shuffle) {
        return 1;
    }
    return 0;
}

s32 Rider_CanPickUpPowerup(RdWork* o) {
    if (!o->var_block_powerup_pickup && !o->no_powerup_pickup && !o->copy_shuffle && !o->no_copy_shuffle) {
        return 1;
    }
    return 0;
}

s32 Rider_IsOnMachine(RdWork* p) {
    return p->machine_gobj != NULL;
}

void Rider_AddVel(RdWork* p, Vec3* v) {
    Vec3* d = &p->vel;
    d->x += v->x;
    d->y += v->y;
    d->z += v->z;
}

s32 fn_Rider_CanKirbyRemount(RdWork* p) {
    if (p->kind == 0) {
        return Rider_CanRemount(p);
    }
    return 0;
}

void Rider_UpdateGravity(RdWork* o) {
    o->gravity = grGetGravity(&o->pos, &o->gravity_dir);
    o->gravity_up.x = -o->gravity_dir.x;
    o->gravity_up.y = -o->gravity_dir.y;
    o->gravity_up.z = -o->gravity_dir.z;
}

s32 Rider_CanWalk(RdWork* o) {
    if (o->kind == 0) {
        return rdKirby_CanWalk(o);
    }
    return 0;
}

s32 Rider_IsSleeping(RdWork* o) {
    return o->sleeping;
}

s32 Rider_CheckUnableAbility(RdWork* o) {
    return o->unable_ability;
}

s32 Rider_IsDamageIce(RdWork* p) {
    return p->damage_ice;
}

s32 Rider_IsDamageSpin(RdWork* o) {
    return o->damage_spin;
}

s32 Rider_HasMininado(RdWork* o) {
    return o->powerup_kind == 3;
}

s32 Rider_IsMachineHitlag(RdWork* p) {
    return MachineGObj_IsHitlag(p->machine_gobj);
}

s32 Rider_IsMachineHitlagVictim(RdWork* p) {
    return MachineGObj_IsHitlagVictim(p->machine_gobj);
}

s32 Rider_IsAbilityHitlag(RdWork* p) {
    return WeaponGObj_IsHitlag(p->ability_gobj);
}

s32 Rider_IsAbilityHitlagVictim(RdWork* p) {
    return WeaponGObj_IsHitlagVictim(p->ability_gobj);
}

void Rider_GetOrientationMtx(RdWork* o, f32 (*m)[4]) {

    m[0][0] = o->side.x;
    m[1][0] = o->side.y;
    m[2][0] = o->side.z;
    m[0][1] = o->up.x;
    m[1][1] = o->up.y;
    m[2][1] = o->up.z;
    m[0][2] = o->forward.x;
    m[1][2] = o->forward.y;
    m[2][2] = o->forward.z;
    m[2][3] = 0.0f;
    m[1][3] = 0.0f;
    m[0][3] = 0.0f;
}

void Rider_ResetScriptSignals(RdWork* p) {
    p->script_signals.word = 0;
    p->script_timer = 0.0f;
}

s32 Rider_IsInCity(void) {
    return gmIsInCity() != 0;
}

s32 gmIsDestructionDerby(void) {
    return gmGetRule() == 14;
}

s32 gmIsKirbyMelee(void) {
    return gmGetRule() == 13;
}

s32 fn_Rider_GetBoostSetting(void) {
    return gmGetBoost();
}

s32 Rider_CheckQuickSpinInput(RdWork* p, s32* out) {
    if (Rider_IsMachineAdhered(p)) {
        return 0;
    }
    if (p->mv.co.flick_right_frames == 0 && (f32)p->mv.co.flick_left_frames < stc_rdCommonParam->quick_spin_frames) {
        *out = 1;
        return 1;
    }
    if (p->mv.co.flick_left_frames == 0 && (f32)p->mv.co.flick_right_frames < stc_rdCommonParam->quick_spin_frames) {
        *out = -1;
        return 1;
    }
    return 0;
}

void Rider_UpdateQuickSpinTimers(RdWork* p) {
    if (p->nml_stickX >= stc_rdCommonParam->quick_spin_stick &&
        (f32)(p->stick_frames_right) < stc_rdCommonParam->quick_spin_flick_frames) {
        (p->mv.co.flick_right_frames) = 0;
    } else {
        (p->mv.co.flick_right_frames)++;
        if ((p->mv.co.flick_right_frames) > 0xFE) {
            (p->mv.co.flick_right_frames) = 0xFE;
        }
    }
    if (p->nml_stickX <= -stc_rdCommonParam->quick_spin_stick &&
        (f32)(p->stick_frames_left) < stc_rdCommonParam->quick_spin_flick_frames) {
        (p->mv.co.flick_left_frames) = 0;
    } else {
        (p->mv.co.flick_left_frames)++;
        if ((p->mv.co.flick_left_frames) > 0xFE) {
            (p->mv.co.flick_left_frames) = 0xFE;
        }
    }
}
