#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/plclearchecker.h"
#include "game/sfxid.h"
#include "game/lbcblist.h"
#include "game/lbvector.h"
#include "game/cmlib.h"
#include "game/flagbits.h"
#include "game/rddata.h"
#include "game/machine.h"
#include "game/lbrumble.h"
#include "game/gmglobal.h"

/* the machine GObj a rider GObj rides (NULL: on foot); callers test it against NULL */
HSD_GObj* Rider_GetMachineGObj(HSD_GObj* gobj)
{
    return ((RdWork*)gobj->user_data)->machine_gobj;
}

void RiderGObj_GetMachinePosDelta(HSD_GObj* gobj, Vec3* out) {
    RdWork* ud = gobj->user_data;
    if (Rider_IsOnMachine(ud)) {
        Rider_GetMachinePosDelta(ud, out);
    } else {
        out->x = out->y = out->z = 0.0f;
    }
}

f32 RiderGObj_GetMachineCharge(HSD_GObj* gobj) {
    RdWork* ud = gobj->user_data;
    if (Rider_IsOnMachine(ud)) {
        return MachineGObj_GetCharge(ud->machine_gobj);
    }
    return 0.0f;
}

void Rider_GetPosDelta(HSD_GObj* gobj, Vec3* out) {
    *out = ((RdWork*)gobj->user_data)->pos_delta;
}

void Rider_GetMoveDelta(HSD_GObj* gobj, Vec3* out) {
    *out = ((RdWork*)gobj->user_data)->move_delta;
}

void RiderGObj_StartRace(HSD_GObj* gobj) {
    RdWork* ud = gobj->user_data;
    if (ud->state != 0x1A) {
        Rider_RaceStart(ud);
        ud->race_started = 1;
    }
}

s32 RiderGObj_ToggleFreeMove(HSD_GObj* gobj) {
    RdWork* ud = gobj->user_data;
    if (Rider_IsOnMachine(ud) && MachineGObj_ToggleFreeMove(ud->machine_gobj)) {
        if (ud->state == 0x1A) {
            Rider_EnterDefaultState(ud);
            return 0;
        }
        rdFreeMove_Enter(ud);
        return 1;
    }
    return 0;
}

s32 RiderGObj_IsFallDeath(HSD_GObj* gobj) {
    return ((RdWork*) gobj->user_data)->fall_death;
}

f32 RiderGObj_GetBoundsDist(HSD_GObj* gobj) {
    return ((RdWork*)gobj->user_data)->bounds_dist;
}

void RiderGObj_GetCameraViewDir(HSD_GObj* gobj, Vec3* out) {
    Vec3 interest;
    Vec3 eye;
    Vec3 diff;
    HSD_CObj* cobj;
    s32 i = camGetNumberByPlayer(((RdWork*)gobj->user_data)->player);
    if (i == -1) {
        i = camGetFirstUsed();
    }
    if (i != -1) {
        cobj = camGetCObj(i);
        HSD_CObjGetInterest(cobj, &interest);
        HSD_CObjGetEyePosition(cobj, &eye);
        diff.x = interest.x - eye.x;
        diff.y = interest.y - eye.y;
        diff.z = interest.z - eye.z;
        lbvector_NormalizeWithAxisFallback(&diff, out);
    } else {
        out->x = out->y = 0.0f;
        out->z = 1.0f;
    }
}

HSD_CObj* RiderGObj_GetCObj(HSD_GObj* gobj) {
    return camGetNodeCObj(((RdWork*)gobj->user_data)->cam);
}

void RiderGObj_GetCameraDir(HSD_GObj* gobj, Vec3* out) {
    Vec3 interest;
    Vec3 eye;
    Vec3 diff;
    RdWork* ud = gobj->user_data;
    if (camGetGoalEye(ud->player, &eye) && camGetGoalInterest(ud->player, &interest)) {
        diff.x = interest.x - eye.x;
        diff.y = interest.y - eye.y;
        diff.z = interest.z - eye.z;
        lbvector_NormalizeWithAxisFallback(&diff, out);
    } else {
        out->x = out->y = 0.0f;
        out->z = 1.0f;
    }
}

void RiderGObj_GetInhaledPos(HSD_GObj* gobj, Vec3* out, s32 idx) {
    Rider_GetInhaledPos(gobj->user_data, out, idx);
}

void RiderGObj_CalcInhaledOffset(HSD_GObj* gobj, Vec3* out, s32 idx) {
    Rider_CalcInhaledOffset(gobj->user_data, out, idx);
}

void Rider_GetForward(HSD_GObj* gobj, Vec3* out) {
    *out = ((RdWork*)gobj->user_data)->forward;
}

void Rider_GetUp(HSD_GObj* gobj, Vec3* out) {
    *out = ((RdWork*)gobj->user_data)->up;
}

s32 RiderGObj_GetLod(HSD_GObj* gobj, HSD_CObj* x) {
    return Rider_GetLod(gobj->user_data, x);
}

struct CmCam* Rider_GetCam(HSD_GObj* gobj)
{
    return ((RdWork*)gobj->user_data)->cam;
}

s32 Rider_GetTeam(HSD_GObj* gobj) {
    return ((RdWork*)gobj->user_data)->team;
}

s32 Rider_GetCopyKind(HSD_GObj* gobj)
{
    return ((RdWork*)gobj->user_data)->copy_kind;
}

s32 fn_RiderGObj_GetCopyShuffleKind(HSD_GObj* gobj) {
    RdWork* ud = gobj->user_data;
    if (ud->kind == 0) {
        return rdKirby_GetCopyShuffleKind(ud);
    }
    return -1;
}

void Rider_GiveRandomAbility(HSD_GObj* gobj) {
    Rider_StartCopyShuffle(gobj->user_data);
}

void Rider_GetPos(HSD_GObj* gobj, Vec3* out) {
    *out = ((RdWork*)gobj->user_data)->pos;
}

void RiderGObj_GetCenter(HSD_GObj* gobj, Vec3* out) {
    *out = ((RdWork*)gobj->user_data)->center;
}

void Rider_GetVel(HSD_GObj* gobj, Vec3* out) {
    *out = ((RdWork*)gobj->user_data)->vel;
}

s32 RiderGObj_GetPly(HSD_GObj* gobj) {
    return ((RdWork*)gobj->user_data)->player;
}

f32 RiderGObj_GetDamageScale(HSD_GObj* gobj) {
    return Rider_GetDamageScale(gobj->user_data);
}

void RiderGObj_SetDamageScale(HSD_GObj* gobj, f32 damage_scale) {
    RdWork* ud = gobj->user_data;
    if (ud->machine_gobj != NULL) {
        ud->damage_scale = damage_scale;
    }
}

void Rider_GetCoursePos(HSD_GObj* gobj, CoursePos* out) {
    *out = ((RdWork*)gobj->user_data)->course_pos;
}

s32 Rider_IsRiderGObj(HSD_GObj* gobj) {
    if (gobj != NULL && HSD_GObjGetId(gobj) == 0x11) {
        return 1;
    }
    return 0;
}

void RiderGObj_StartRumble(HSD_GObj* gobj, s32 a, s32 c) {
    Rider_StartRumble(gobj->user_data, a, c);
}

void RiderGObj_StopRumble(HSD_GObj* gobj, s32 id) {
    Rider_StopRumble(gobj->user_data, id);
}

void RiderGObj_Rumble(HSD_GObj* gobj, s32 a, s32 b) {
    RdWork* ud = gobj->user_data;
    if (plGetRumble(ud->player)) {
        lbRumbleAdd(ud->controller_index, 2, a, b);
    }
}

void RiderGObj_RumbleAll(s32 a, s32 b) {
    RdWork* ud;
    HSD_GObj* gobj;
    for (gobj = HSD_GObjPLinkHead[10]; gobj != NULL; gobj = gobj->next) {
        ud = gobj->user_data;
        if (plGetRumble(ud->player)) {
            lbRumbleAdd(ud->controller_index, 2, a, b);
        }
    }
}

f32 RiderGObj_GetFireChargeScale(HSD_GObj* gobj) {
    return Rider_GetFireChargeScale(gobj->user_data);
}

f32 RiderGObj_GetFirePowerRatio(HSD_GObj* gobj) {
    return Rider_GetFirePowerRatio(gobj->user_data);
}

f32 RiderGObj_GetFirePower(HSD_GObj* gobj) {
    return Rider_GetFirePower(gobj->user_data);
}

BOOL RiderGObj_IsFirePowerMax(HSD_GObj* gobj) {
    return Rider_IsFirePowerMax(gobj->user_data);
}

s32 RiderGObj_IsShowKeylever(HSD_GObj* gobj) {
    return ((RdWork*) gobj->user_data)->show_keylever;
}

s32 RiderGObj_IsTargetable(HSD_GObj* gobj) {
    return !((RdWork*) gobj->user_data)->var_untargetable;
}

void Rider_AddCallback(HSD_GObj* gobj, void* key, void (*cb)(void* key)) {
    RdWork* ud = gobj->user_data;
    ud->cb_list = lbCbListAdd(ud->cb_list, key, cb);
}

void Rider_RemoveCallback(HSD_GObj* gobj, void* key) {
    RdWork* ud = gobj->user_data;
    ud->cb_list = lbCbListRemove(ud->cb_list, key);
}

s32 RiderGObj_GetRangeZoneId(HSD_GObj* gobj) {
    RdWork* ud = gobj->user_data;
    if (Rider_IsOnMachine(ud)) {
        return MachineGObj_GetRangeZoneId(ud->machine_gobj);
    }
    return -1;
}

HSD_JObj* RiderGObj_GetWeaponJObj(HSD_GObj* gobj) {
    RdWork* ud = gobj->user_data;
    return ud->parts[ud->data->model->weapon_part].jobj;
}

f32 RiderGObj_GetBombChargeRatio(HSD_GObj* gobj) {
    RdWork* ud = gobj->user_data;
    if (ud->kind == 0) {
        return Rider_GetBombChargeRatio(ud);
    }
    return 0.0f;
}

f32 RiderGObj_GetPlasmaChargeRatio(HSD_GObj* gobj) {
    RdWork* ud = gobj->user_data;
    if (ud->kind == 0) {
        return Rider_GetPlasmaChargeRatio(ud);
    }
    return 0.0f;
}

void RiderGObj_EnterBoard(HSD_GObj* gobj, HSD_GObj* machine) {
    rdBoard_Enter(gobj->user_data, machine);
}

void RiderGObj_EnterReady(HSD_GObj* gobj, HSD_GObj* machine) {
    RdWork* rd = gobj->user_data;
    Rider_LinkBoardingMachine(rd, machine);
    Rider_BoardMachine(rd);
    rdReady_Enter(rd);
    MachineGObj_EnterReady(machine);
}

void RiderGObj_EnterSelect(HSD_GObj* gobj, s32 a, s32 kind, HSD_GObj* c) {
    rdSelect_Enter(gobj->user_data, a, kind, c);
}

void Rider_EnterLegendaryAssembly(HSD_GObj* gobj, s32 x) {
    RdWork* ud = gobj->user_data;
    if (ud->kind == 0) {
        Rider_RunInterruptCallbacks(ud);
        ud->no_hitlag = 1;
        Rider_ExitHitlag(ud);
        rdKirbyVisualScene_Enter(ud, x);
    }
}

void Rider_ExitLegendaryAssembly(HSD_GObj* gobj) {
    RdWork* ud = gobj->user_data;
    if (ud->kind == 0) {
        rdKirbyVisualScene_Exit(ud);
    }
}

void RiderGObj_GiveStat(HSD_GObj* gobj, s32 a, s32 b) {
    RdWork* ud = gobj->user_data;
    if (Rider_IsOnMachine(ud)) {
        MachineGObj_GiveStat(ud->machine_gobj, a, b);
    } else {
        Rider_GiveStat(ud, a, b);
    }
}

void RiderGObj_GetStats(HSD_GObj* gobj, PlBlk24* out) {
    Rider_GetStats(gobj->user_data, out);
}

void Rider_AddStat(f32* stats, s32 idx, s32 amount) {
    Stat_AddClamped(stats, idx, amount);
}

s32 RiderGObj_IsMarkerVisible(HSD_GObj* gobj) {
    RdWork* ud = gobj->user_data;
    if (!ud->var_no_marker && !ud->var_state_no_marker) {
        return 1;
    }
    return 0;
}

s32 RiderGObj_IsHidden(HSD_GObj* gobj) {
    return Rider_IsHidden(gobj->user_data);
}

s32 RiderGObj_CanPickUpCopy(HSD_GObj* gobj) {
    return Rider_CanPickUpCopy(gobj->user_data);
}

s32 RiderGObj_GiveAbility(HSD_GObj* gobj, s32 item) {
    RdWork* ud = gobj->user_data;
    if (ud->kind == 0) {
        return Rider_GiveAbility(ud, item);
    }
    return 0;
}

s32 RiderGObj_CanPickUpPowerup(HSD_GObj* gobj) {
    return Rider_CanPickUpPowerup(gobj->user_data);
}

s32 RiderGObj_GivePowerup(HSD_GObj* gobj, s32 item) {
    RdWork* ud = gobj->user_data;
    if (ud->kind == 0) {
        return Rider_GivePowerup(ud, item);
    }
    return 0;
}

s32 RiderGObj_IsKO(HSD_GObj* g) {
    return ((RdWork*)g->user_data)->ko;
}

s32 RiderGObj_CheckIsWalking(HSD_GObj* g) {
    return Rider_IsOnMachine(g->user_data) == 0;
}

void RiderGObj_GetArrowColor(HSD_GObj* g, GXColor* out) {
    RdWork* d = g->user_data;
    Machine_GetArrowColor(d->data->model->arrow_color[d->color], out);
}

u8 RiderGObj_GetColor(HSD_GObj* g) {
    return ((RdWork*)g->user_data)->color;
}

s32 RiderGObj_IsOnMachine(HSD_GObj* gobj) {
    return Rider_IsOnMachine(gobj->user_data);
}

HitObject* RiderGObj_GetHurtData(HSD_GObj* gobj)
{
    return ((RdWork*)gobj->user_data)->coll;
}

s32 RiderGObj_IsHitlagWithMachine(HSD_GObj* g) {
    RdWork* d = g->user_data;
    s32 r = d->hitlag;
    if (d->machine_gobj != NULL) {
        r |= Rider_IsMachineHitlag(d);
    }
    return r;
}

s32 RiderGObj_IsHitlagVictimWithMachine(HSD_GObj* g) {
    RdWork* d = g->user_data;
    s32 r = d->hitlag_victim;
    if (d->machine_gobj != NULL) {
        r |= Rider_IsMachineHitlagVictim(d);
    }
    return r;
}

s32 RiderGObj_IsHitlagWithAbility(HSD_GObj* g) {
    RdWork* d = g->user_data;
    s32 r = d->hitlag;
    if (d->ability_gobj != NULL) {
        r |= Rider_IsAbilityHitlag(d);
    }
    return r;
}

s32 RiderGObj_IsHitlagVictimWithAbility(HSD_GObj* g) {
    RdWork* d = g->user_data;
    s32 r = d->hitlag_victim;
    if (d->ability_gobj != NULL) {
        r |= Rider_IsAbilityHitlagVictim(d);
    }
    return r;
}

HitAtkRec* RiderGObj_GetAtkRec(HSD_GObj* g) {
    return &((RdWork*)g->user_data)->atk_rec;
}

f32 Rider_GetHitlagMax(void) {
    return stc_rdCommonParam->hitlag_max;
}

f32 Rider_GetHitlagMul(void) {
    return stc_rdCommonParam->hitlag_mul;
}

f32 Rider_GetHitlagBase(void) {
    return stc_rdCommonParam->hitlag_base;
}

void RiderGObj_StartHitlagShake(HSD_GObj* gobj, s32 n) {
    Rider_StartHitlagShake(gobj->user_data, n);
}

f32 RiderGObj_GetEnvSphereRadius(HSD_GObj* gobj) {
    return Rider_GetEnvSphereRadius(gobj->user_data);
}

void RiderGObj_RequestQuakeEffect(HSD_GObj* gobj, s32 id) {
    Rider_RequestQuakeEffect(gobj->user_data, id);
}

s32 Rider_GetKind(HSD_GObj* gobj)
{
    return ((RdWork*)gobj->user_data)->kind;
}

void RiderGObj_ResetStartingMachine(HSD_GObj* gobj, HSD_GObj* machine) {
    Rider_ResetStartingMachine(gobj->user_data, machine);
}

void RiderGObj_DropPatchesByDamage(HSD_GObj* gobj, Vec3* pos, Vec3* dir, f32* stats, s32 n) {
    Rider_DropPatchesByDamage(gobj->user_data, pos, dir, stats, n);
}

void RiderGObj_StartCandy(HSD_GObj* g, s32 candy_timer) {
    RdWork* d = g->user_data;
    d->candy_timer = candy_timer;
    Rider_PlaySFXOnTrack(d, d->candy_sfx, SFX__city_item_candy_lp, 1.0f);
}

s32 RiderGObj_GetCandyTimer(HSD_GObj* gobj)
{
    return ((RdWork*)gobj->user_data)->candy_timer;
}

void RiderGObj_StartRunAmok(HSD_GObj* gobj, s32 arg) {
    Rider_StartRunAmok(gobj->user_data, arg);
}

void RiderGObj_SetTempEffectTimer(HSD_GObj* g, s32 i, s32 v) {
    RdWork* rd = g->user_data;
    rd->temp_effect_timer[i] = v;
}

void RiderGObj_SetTempEffect(HSD_GObj* g, s32 a, s32 i, s32* src) {
    RdWork* d = g->user_data;
    Rider_SetTempEffectStats(d, i, src);
    Rider_StartTempEffectSFX(d, a);
    d->temp_effect_kind[i] = a;
}

s32 RiderGObj_GetTempEffect(HSD_GObj* g, s32 i, s32* out) {
    RdWork* d = g->user_data;
    if (d->temp_effect_kind[i] != 0) {
        out[0] = d->temp_effect_stats[i][0];
        out[1] = d->temp_effect_stats[i][1];
        out[2] = d->temp_effect_stats[i][2];
        out[3] = d->temp_effect_stats[i][3];
        out[4] = d->temp_effect_stats[i][4];
        out[5] = d->temp_effect_stats[i][5];
        out[6] = d->temp_effect_stats[i][6];
        out[7] = d->temp_effect_stats[i][7];
        out[8] = d->temp_effect_stats[i][8];
        Rider_StartTempEffectSFX(d, d->temp_effect_kind[i]);
        return d->temp_effect_kind[i];
    }
    return 0;
}

void RiderGObj_SetMotionToEnd(HSD_GObj* g) {
    RdWork* d = g->user_data;
    Rider_SetAnimFrame(d, Rider_GetMotionFrames(d, d->motion_id));
}

void fn_RiderGObj_StartBreakShake(HSD_GObj* g) {
    RdWork* d = g->user_data;
    Rider_StartRumble(d, 0x1B, -2);
    Rider_ApplyCamFlash(d, 0x15, 0, 0);
    Rider_RequestQuakeEffect(d, 2);
}
