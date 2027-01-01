#include "types.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/machine.h"
#include "game/vcwork.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/rider.h"
#include "game/mpcoll.h"
#include "game/hitcoll.h"
#include "game/vckind.h"
#include "game/itdata.h"
#include "game/itwork.h"
#include "game/vcdata.h"
#include "game/efrequest.h"
#include "game/vecinline.h"

s32 Machine_IsMachineGObj(HSD_GObj* gobj) {
    return HSD_GObjGetId(gobj) == 0x10;
}

void MachineGObj_GetPos(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->pos;
}

void MachineGObj_GetUp(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->up;
}

f32 MachineGObj_GetBodyRoll(HSD_GObj* gobj) {
    return HSD_JObjGetRotationZ(((VcWork*) gobj->user_data)->joints[1].jobj);
}

void MachineGObj_GetForward(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->forward;
}

void MachineGObj_SetInput(HSD_GObj* gobj, f32 nml_stickX, f32 nml_stickY, s32 charge_held) {
    VcWork* p = gobj->user_data;
    p->nml_stickX = nml_stickX;
    p->nml_stickY = nml_stickY;
    p->charge_held = charge_held;
}

void MachineGObj_GetVel(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->vel;
}

void MachineGObj_GetPosDelta(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->pos_delta;
}

void MachineGObj_GetMoveDelta(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->move_delta;
}

f32 MachineGObj_GetCharge(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->charge_value;
}

void MachineGObj_EnterDefaultState(HSD_GObj* gobj) {
    vcEnterDefaultState(gobj->user_data);
}

void MachineGObj_StartRace(HSD_GObj* gobj) {
    VcWork* rd = gobj->user_data;
    if (rd->state != 4) {
        vcRaceStart(rd);
    }
}

void MachineGObj_EnterWait(HSD_GObj* gobj) {
    vcEnterWait(gobj->user_data);
}

void MachineGObj_GiveIntangibility(HSD_GObj* gobj, s32 frames) {
    vcGiveIntangibility(gobj->user_data, frames);
}

void MachineGObj_SetFreeMoveInput(HSD_GObj* gobj, f32 stick_x, f32 stick_y, f32 substick_x, f32 substick_y, s32 button_l, s32 button_r) {
    VcWork* p = gobj->user_data;
    p->mv.freemove.stick_x = stick_x;
    p->mv.freemove.stick_y = stick_y;
    p->mv.freemove.substick_x = substick_x;
    p->mv.freemove.substick_y = substick_y;
    p->mv.freemove.button_l = button_l;
    p->mv.freemove.button_r = button_r;
}

s32 MachineGObj_ToggleFreeMove(HSD_GObj* gobj) {
    VcWork* rd = gobj->user_data;
    if (rd->state == 4) {
        vcEnterDefaultState(rd);
        return 1;
    }
    if (rd->yaku_gobj == 0) {
        vcFreeMove_Enter(rd);
        return 1;
    }
    return 0;
}

void MachineGObj_GetCenter(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->center;
}

void MachineGObj_GetRiderSitPos(HSD_GObj* gobj, Vec3* a) {
    vcGetRiderSitPos(gobj->user_data, a);
}

void MachineGObj_GetSitPos(HSD_GObj* gobj, Vec3* out)
{
    VcWork* vc = gobj->user_data;
    HSD_JObj* jobj = vc->joints[0].jobj;

    PSMTXMultVec(HSD_JObjGetMtxPtr(jobj), &vc->local_sit_pos, out);
}

void MachineGObj_GetSitUp(HSD_GObj* gobj, Vec3* out)
{
    VcWork* vc = gobj->user_data;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(vc->joints[vc->param.rider_sit_bone_idx].jobj);

    out->x = m[0][1];
    out->y = m[1][1];
    out->z = m[2][1];
    lbvector_NormalizeWithAxisFallback(out, out);
}

void MachineGObj_GetSitForward(HSD_GObj* gobj, Vec3* out)
{
    VcWork* vc = gobj->user_data;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(vc->joints[vc->param.rider_sit_bone_idx].jobj);

    out->x = m[0][2];
    out->y = m[1][2];
    out->z = m[2][2];
    lbvector_NormalizeWithAxisFallback(out, out);
}

void MachineGObj_GetSitSide(HSD_GObj* gobj, Vec3* out) {
    VcWork* vc = gobj->user_data;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(vc->joints[vc->param.rider_sit_bone_idx].jobj);

    out->x = m[0][0];
    out->y = m[1][0];
    out->z = m[2][0];
    lbvector_NormalizeWithAxisFallback(out, out);
}

s32 MachineGObj_IsCharging(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->charging;
}

s32 MachineGObj_IsRunPushForward(HSD_GObj* gobj) {
    return ((VcWork*) gobj->user_data)->run_push_forward;
}

f32 MachineGObj_GetPushForwardAnimRate(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->mv.starrun.anim_rate;
}

s32 MachineGObj_IsInputQuickSpin(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    if (p->quick_spin && p->spin.from_input) {
        return 1;
    }
    return 0;
}

s32 MachineGObj_IsPanelQuickSpin(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    if (p->quick_spin && p->spin.from_panel) {
        return 1;
    }
    return 0;
}

s32 MachineGObj_ConsumePanelQuickSpinStart(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    if (p->quick_spin && p->spin.from_panel && p->spin.start != 0) {
        p->spin.start = 0;
        return 1;
    }
    return 0;
}

s32 MachineGObj_IsMininadoQuickSpin(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    if (p->quick_spin && p->spin.mininado) {
        return 1;
    }
    return 0;
}

s32 MachineGObj_ConsumeMininadoQuickSpinStart(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    if (p->quick_spin && p->spin.mininado && p->spin.start != 0) {
        p->spin.start = 0;
        return 1;
    }
    return 0;
}

s32 MachineGObj_IsTornadoQuickSpin(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    if (p->quick_spin && p->spin.tornado) {
        return 1;
    }
    return 0;
}

s32 MachineGObj_ConsumeTornadoQuickSpinStart(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    if (p->quick_spin && p->spin.tornado && p->spin.start != 0) {
        p->spin.start = 0;
        return 1;
    }
    return 0;
}

s32 MachineGObj_GetGroundOrAir(HSD_GObj* gobj)
{
    return ((VcWork*)gobj->user_data)->ground_or_air;
}

s32 MachineGObj_GetKind(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->kind;
}

s32 MachineGObj_GetMachineKind(HSD_GObj* g) {
    return ((VcWork*)g->user_data)->machine_kind;
}

s32 MachineGObj_HasGroundContact(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->ground_contact;
}

s32 MachineGObj_IsBoosting(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->boosting;
}

void MachineGObj_GetChargeBoost(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->charge_boost;
}

void MachineGObj_GetDashAccel(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->dash_accel;
}

s32 MachineGObj_GetRiderPly(HSD_GObj* gobj) {
    return vcGetRiderPly(gobj->user_data);
}

HSD_GObj* MachineGObj_GetRiderGObj(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->rider_gobj;
}

s32 MachineGObj_GetRiderTeam(HSD_GObj* gobj) {
    HSD_GObj* p = ((VcWork*)gobj->user_data)->rider_gobj;
    if (p != NULL) {
        return Rider_GetTeam(p);
    }
    return 0xFF;
}

f32 MachineGObj_GetWheelSteer(HSD_GObj* gobj) {
    VcWork* ud = gobj->user_data;
    if (ud->kind == 1) {
        return vcGetWheelSteer(ud);
    }
    return 0.0f;
}

s32 MachineGObj_IsJumping(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->jumping;
}

s32 MachineGObj_IsFlying(HSD_GObj* gobj) {
    return ((VcWork*) gobj->user_data)->flying;
}

s32 MachineGObj_IsLanding(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->landing;
}

s32 MachineGObj_IsPerfectLanding(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->perfect_landing;
}

s32 MachineGObj_IsBadLanding(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->bad_landing;
}

s32 MachineGObj_IsKnockedAway(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->knocked_away;
}

s32 MachineGObj_IsVanishing(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->vanishing;
}

BOOL MachineGObj_HasFormationSlot(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->formation_slot != 5;
}

s32 MachineGObj_IsInFormation(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->in_formation;
}

s32 MachineGObj_GetLandSlopeDir(HSD_GObj* gobj)
{
    VcWork* p = gobj->user_data;
    return p->land_slope_dir;
}

s32 MachineGObj_GetLandSteep(HSD_GObj* gobj)
{
    VcWork* p = gobj->user_data;
    return p->land_steep;
}

s32 MachineGObj_GetDropLevel(HSD_GObj* gobj)
{
    VcWork* p = gobj->user_data;
    return p->drop_level;
}

f32 MachineGObj_GetCamSphereRadius(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->param.cam_sphere_radius;
}

void MachineGObj_GetCamFront(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->cam_front;
}

void MachineGObj_GetCamUp(HSD_GObj* gobj, Vec3* out) {
    *out = ((VcWork*)gobj->user_data)->cam_up;
}

static inline s32 test(VcWork* p) {
    s32 r = 0;
    if (p->jump_cam || p->jump_cam_zone) {
        r = 1;
    }
    return r;
}

BOOL MachineGObj_IsInJumpCam(HSD_GObj* gobj) {
    return test(gobj->user_data) != 0;
}

s32 MachineGObj_IsInSuperJump(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->super_jump;
}

s32 MachineGObj_IsInCannonCamZone(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->cannon_cam_zone;
}

s32 MachineGObj_IsInCannon(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->in_cannon;
}

s32 MachineGObj_IsInGondola(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->in_gondola;
}

s32 MachineGObj_IsGondolaExit(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->gondola_exit;
}

s32 MachineGObj_IsOnRail(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->on_rail;
}

s32 MachineGObj_IsDamaged(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->damaged;
}

s32 MachineGObj_ConsumeDamageReact(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    if (p->damaged && p->damage.react != 0) {
        p->damage.react = 0;
        return 1;
    }
    return 0;
}

s32 MachineGObj_GetDamageDir(HSD_GObj* gobj)
{
    return ((VcWork*)gobj->user_data)->damage.dir;
}

s32 MachineGObj_GetDamageLevel(HSD_GObj* gobj)
{
    return ((VcWork*)gobj->user_data)->damage.level;
}

s32 MachineGObj_GetDamageAnim(HSD_GObj* gobj)
{
    VcWork* p = gobj->user_data;
    return p->damage.anim;
}

s32 MachineGObj_GetDamageKind(HSD_GObj* gobj)
{
    return ((VcWork*)gobj->user_data)->damage.kind;
}

f32 MachineGObj_GetDamageTaken(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->damage.taken;
}

BOOL MachineGObj_IsOnRough(HSD_GObj* gobj) {
    f32 zero = 0.0f;
    VcWork* p = gobj->user_data;
    return p->rough_ratio != zero;
}

struct HSD_AnimJoint* MachineGObj_GetCannonAnim(HSD_GObj* gobj)
{
    VcWork* p = gobj->user_data;
    return p->cannon_anim;
}

void MachineGObj_GetBumpOffset(HSD_GObj* gobj, Vec3* out) {
    VcWork* p = gobj->user_data;
    *out = p->bump_offset;
}

s32 MachineGObj_IsWrongWay(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->wrong_way;
}

s32 MachineGObj_GetRangeZoneId(HSD_GObj* gobj) {
    return vcGetRangeZoneId(gobj->user_data);
}

void MachineGObj_EnterBoard(HSD_GObj* gobj, s32 a, f32 f) {
    vcBoard_Enter(gobj->user_data, a, f);
}

void MachineGObj_EnterReady(HSD_GObj* gobj) {
    vcReady_Enter(gobj->user_data, 0);
}

void MachineGObj_EnterActionSleep(HSD_GObj* gobj) {
    vcActionSleep_Enter(gobj->user_data);
}

void MachineGObj_EndSleep(HSD_GObj* gobj) {
    vcEndSleep(gobj->user_data);
}

void MachineGObj_StartSpin(HSD_GObj* gobj, s32 val, s32 kind) {
    vcStartSpin(gobj->user_data, val, kind);
}

void MachineGObj_StartQuickSpin(HSD_GObj* gobj, s32 dir) {
    vcStartQuickSpin(gobj->user_data, dir);
}

BOOL MachineGObj_IsQuickSpin(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->quick_spin != 0;
}

s32 MachineGObj_GetQuickSpinDir(HSD_GObj* gobj) {
    return ((VcWork*)gobj->user_data)->spin.dir;
}

f32 MachineGObj_GetQuickSpinFrame(HSD_GObj* g) {
    VcWork* p = g->user_data;
    if (p->quick_spin) {
        return p->motion2.frame;
    }
    return 0.0f;
}

void MachineGObj_ResetStats(HSD_GObj* g) {
    VcWork* p = g->user_data;
    f32 z = 0.0f;
    p->stats.a[0] = z;
    p->stats.a[1] = z;
    p->stats.a[2] = z;
    p->stats.a[3] = z;
    p->stats.a[4] = z;
    p->stats.a[5] = z;
    p->stats.a[6] = z;
    p->stats.a[7] = z;
    p->stats.a[8] = z;
    p->last_patch_stat = -1;
    vcUpdateParam(p);
    vcUpdateColAnim(p);
}

void MachineGObj_GetStats(HSD_GObj* g, PlBlk24* out) {
    *out = ((VcWork*)g->user_data)->stats;
}

void MachineGObj_GiveStat(HSD_GObj* gobj, s32 idx, s32 amount) {
    Machine_GivePatch(gobj->user_data, idx, amount);
}

void MachineGObj_SetStats(HSD_GObj* gobj, PlBlk24* in) {
    vcSetStats(gobj->user_data, in);
}

void MachineGObj_SetStatBonus(HSD_GObj* g, PlBlk24* in) {
    VcWork* p = g->user_data;
    vcCopyClampedStats(&p->stats2, in);
    vcUpdateParam(p);
}

void MachineGObj_GetStatBonus(HSD_GObj* g, PlBlk24* out) {
    VcWork* p = g->user_data;
    *out = p->stats2;
}

HSD_GObj* MachineGObj_GetBoardingRider(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->boarding_rider;
}

void MachineGObj_SetBoardingRider(HSD_GObj* gobj, HSD_GObj* rider) {
    VcWork* p = gobj->user_data;
    p->boarding_rider = rider;
}

static inline void setup(HSD_GObj* g) {
    VcWork* r = g->user_data;
    r->rider_gobj = r->boarding_rider;
    vcSetLastRider(r, r->rider_gobj);
}

void MachineGObj_OnRiderBoard(HSD_GObj* g) {
    VcWork* p = g->user_data;
    setup(g);
    vcFreeSlot(p);
    vcLeaveFormation(p);
    vcSetArrowColor(p);
    vcSetEmitterInstance(p, vcGetRiderPly(p));
    p->coll->kind = 1;
    p->coll->link = RiderGObj_GetHurtData(p->rider_gobj);
    vcUpdateParam(p);
}

void MachineGObj_ClearRider(HSD_GObj* g) {
    VcWork* p = g->user_data;
    p->rider_gobj = NULL;
    p->boarding_rider = NULL;
    vcAllocSlot(p, p->gen_area, p->gen_index);
    vcSetEmitterInstance(p, 5);
    vcFreeViewEffectGroup(p);
    vcClearStatBonus(p);
    p->coll->kind = 2;
    p->coll->link = NULL;
    vcUpdateParam(p);
}

f32 MachineGObj_GetHpMax(HSD_GObj* g) {
    VcWork* p = g->user_data;
    return p->param.hp_max;
}

f32 MachineGObj_GetHp(HSD_GObj* g) {
    VcWork* p = g->user_data;
    return p->hp;
}

void MachineGObj_SetHp(HSD_GObj* gobj, f32 v) {
    VcWork* p = gobj->user_data;
    p->hp = v;
}

void MachineGObj_EnterSuperJump(HSD_GObj* gobj, struct HSD_AnimJoint* a) {
    fn_vcEnterSuperJump(gobj->user_data, a, 0, -1, 0);
}

void MachineGObj_ReleaseFromCannon(HSD_GObj* gobj, struct HSD_AnimJoint* a, s32 c) {
    fn_vcEnterSuperJump(gobj->user_data, a, 0, c, 1);
}

void MachineGObj_ReleaseFromYaku(HSD_GObj* gobj, Vec3* v) {
    vcReleaseFromYaku(gobj->user_data, v);
}

s32 MachineGObj_IsRiderHidden(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->rider_hidden;
}

f32 MachineGObj_CalcGroundAccel(HSD_GObj* g, f32 v) {
    VcWork* p = g->user_data;
    f32 (*f)(VcWork*, f32) = vcKindDescTable[p->kind]->calc_ground_accel;
    if (f != NULL) {
        return f(p, v);
    }
    return 0.0f;
}

s32 Machine_IsNonNullMachineGObj(HSD_GObj* gobj) {
    if (gobj != NULL && HSD_GObjGetId(gobj) == 0x10) {
        return 1;
    }
    return 0;
}

s32 MachineGObj_IsBoostApplied(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->boost_applied;
}

s32 MachineGObj_IsDashApplied(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->dash_applied;
}

s32 MachineGObj_IsFallDeath(HSD_GObj* gobj) {
    return ((VcWork*) gobj->user_data)->fall_death;
}

s32 MachineGObj_IsRebirth(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->rebirth;
}

s32 MachineGObj_IsKO(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->ko;
}

void vcSplitKind(s32 x, s32* a, u8* b) {
    if (x < VCKIND_STAR_NUM) {
        *a = 0;
        *b = x;
    } else {
        *a = 1;
        *b = x - VCKIND_STAR_NUM;
    }
}

s32 vcMakeKind(s32 a, u8 b) {
    s32 r = b;
    if (a == 1) {
        r += VCKIND_STAR_NUM;
    }
    return r;
}

s32 vcGetKind(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    s32 r = p->machine_kind;
    if (p->kind == 1) {
        r += VCKIND_STAR_NUM;
    }
    return r;
}

s32 MachineGObj_GetRailId(HSD_GObj* g) {
    VcWork* p = g->user_data;
    if (p->on_rail) {
        return p->mv.rail.rail_id;
    }
    return -1;
}

f32 MachineGObj_GetRailParam(HSD_GObj* g) {
    VcWork* p = g->user_data;
    if (p->on_rail) {
        return p->mv.rail.param;
    }
    return 0.0f;
}

void MachineGObj_GetEnvSpherePos(HSD_GObj* gobj, Vec3* out) {
    vcGetEnvSpherePos(gobj->user_data, out);
}

void MachineGObj_EnterSelect(HSD_GObj* gobj, s32 idx, s32 kind) {
    vcSelect_Enter(gobj->user_data, idx, kind);
}

HitObject* MachineGObj_GetHurtData(HSD_GObj* gobj)
{
    return ((VcWork*)gobj->user_data)->coll;
}

struct HSD_GObj* Machine_GetSlotGObj(s32 i) {
    return vcGetSlotGObj(i);
}

f32 MachineGObj_GetOffense(HSD_GObj* gobj) {
    return vcGetOffense(gobj->user_data);
}

s32 MachineGObj_IsHitlag(HSD_GObj* g) {
    VcWork* p = g->user_data;
    if (p->hitlag || p->extra_hitlag_frames != 0) {
        return 1;
    }
    return 0;
}

s32 MachineGObj_IsHitlagVictim(HSD_GObj* g) {
    VcWork* p = g->user_data;
    if (p->hitlag_victim || p->extra_hitlag_frames != 0) {
        return 1;
    }
    return 0;
}

HitAtkRec* MachineGObj_GetAtkRec(HSD_GObj* g) {
    VcWork* p = g->user_data;
    return &p->atk_rec;
}

void MachineGObj_GetEffectTrans(HSD_GObj* g, Vec3* a, Vec3* b) {
    VcWork* p = g->user_data;
    b->x = b->y = b->z = 0.0f;
    *a = p->hitlag_shake_offset;
}

void MachineGObj_StartHitlagShake(HSD_GObj* gobj, s32 n) {
    VcWork* p = gobj->user_data;
    rdLoadHitlagShakeJObj(&p->hitlag_shake_jobj, n);
}

void* fn_MachineGObj_BuildDisplayMatrix(HSD_CObj* cobj, Vec3* pos, Vec3* rot, f32 (*m)[4]) {
    return fn_rdBuildOffsetViewMtx(cobj, pos, rot, m);
}

s32 MachineGObj_GetExistNum(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->exist_num;
}

s32 MachineGObj_IsAdhered(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->adhered;
}

s32 MachineGObj_IsChargeMax(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    return p->charge_max;
}

s32 MachineGObj_IsChargeNone(HSD_GObj* gobj) {
    return ((VcWork*) gobj->user_data)->charge_none;
}

void MachineGObj_SetDamageBrakeScale(HSD_GObj* gobj, f32 damage_brake_scale) {
    VcWork* p = gobj->user_data;
    p->damage_brake_scale = damage_brake_scale;
}

void MachineGObj_EndCandy(HSD_GObj* gobj) {
    vcEndCandy(gobj->user_data);
}

void MachineGObj_ClearTempEffect(HSD_GObj* gobj, s32 i) {
    VcWork* p = gobj->user_data;
    vcClearTempEffect(p, i);
    vcUpdateParam(p);
}

void MachineGObj_RestoreTempEffects(HSD_GObj* g) {
    VcWork* p = g->user_data;
    s32 id;
    s32 i;
    for (i = 0; i < 3; i++) {
        id = RiderGObj_GetTempEffect(p->rider_gobj, i, p->temp_effect_stats[i]);
        if (id != 0) {
            if (id == 0x19 || id == 0x1A) {
                vcSetChargeItemFlags(p, id);
            }
            vcSetTempEffectColAnim(p, id, i);
        }
    }
    id = RiderGObj_GetCandyTimer(p->rider_gobj);
    if (id != 0) {
        vcStartCandy(p, id);
    }
}

void MachineGObj_StartRunAmok(HSD_GObj* gobj, s32 val) {
    VcWork* d = gobj->user_data;
    ItKindPairs* list;
    s32 i;

    list = itdata_GetKindPairs(0x19);
    vcClearTempEffect(d, 2);
    for (i = 0; i < list->count; i++) {
        ItKindPair* e = &list->pairs[i];
        switch (e->kind) {
        case 0xD:
        case 0xE:
        case 0xF:
        case 0x10:
        case 0x11:
        case 0x12:
        case 0x13:
        case 0x14:
            d->temp_effect_stats[2][e->kind - 0xD] = (s8)e->val;
            break;
        case 0x16:
            vcSetChargeItemFlags(d, 0x19);
            break;
        }
    }
    vcStartTempEffect(d, 0x19, val);
}

void MachineGObj_DisableHitlag(HSD_GObj* gobj) {
    ((VcWork*) gobj->user_data)->no_hitlag = 1;
}

void MachineGObj_EnableHitlag(HSD_GObj* gobj) {
    ((VcWork*) gobj->user_data)->no_hitlag = 0;
}

void MachineGObj_StartAccelBonus(HSD_GObj* gobj) {
    VcWork* d = gobj->user_data;
    d->accel_bonus_timer = d->accel_bonus_frames;
    if (HSD_GObj_CurrentInvokedProc != NULL && HSD_GObj_CurrentInvokedProc->s_link > 4) {
        d->accel_bonus_timer += 1;
    }
    vcExtendBoostFrames(d, stc_vcCommonParam->accel_bonus_boost_frames);
}

void MachineGObj_SetAccelBonus(HSD_GObj* gobj, s32 accel_bonus_frames, f32 accel_bonus) {
    VcWork* d = gobj->user_data;
    d->accel_bonus_frames = accel_bonus_frames;
    d->accel_bonus = accel_bonus;
}

static inline f32 fabs_(f32 x)
{
    if (x < 0.0f) {
        return -x;
    }
    return x;
}

void MachineGObj_RequestCopyWingFallEffect(HSD_GObj* gobj)
{
    VcWork* e = gobj->user_data;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 d;
    f32 len;
    f32 dot;

    len = PSVECMag(&e->move_delta);
    a = e->gravity_dir;
    if (len > 1e-05f) {
        b.x = e->move_delta.x * (1.0f / len);
        b.y = e->move_delta.y * (1.0f / len);
        b.z = e->move_delta.z * (1.0f / len);
    } else {
        b = e->forward;
    }
    if (1.0f - fabs_(vlInner(&a, &b)) < 1e-05f) {
        lbvector_GetNonParallel(&a, &b);
    }
    lbvector_CrossNormalize(&a, &b, &c);
    lbvector_CrossNormalize(&b, &c, &d);
    efRequest(e->gobj, EfKind_P_1_CopyWingFallAll, e->ef_group[0], 0xD3, e->joints->jobj, &d, &b);
}

void MachineGObj_SetMotionToEnd(HSD_GObj* g) {
    VcWork* d = g->user_data;
    vcSetJointAnimFrame(d, vcGetAnimFrames(d, d->motion.id));
}

void fn_MachineGObj_StartFinishEffect(HSD_GObj* gobj) {
    fn_vcStartFinishEffect(gobj->user_data);
}

s32 MachineGObj_IsByeSfxPlayed(HSD_GObj* gobj) {
    return ((VcWork*) gobj->user_data)->bye_sfx_played;
}

void MachineGObj_GetCoursePos(HSD_GObj* gobj, CoursePos* out) {
    *out = ((VcWork*)gobj->user_data)->course_pos;
}

s32 MachineGObj_GetGenIndex(HSD_GObj* gobj)
{
    VcWork* p = gobj->user_data;
    return p->gen_index;
}

s32 MachineGObj_IsTimedVanish(HSD_GObj* gobj) {
    return ((VcWork*) gobj->user_data)->timed_vanish;
}

s32 MachineGObj_GetCopyWheelZone(HSD_GObj* gobj)
{
    VcWork* p = gobj->user_data;
    return p->copy_wheel_zone;
}

void MachineGObj_SetCopyWheelZone(HSD_GObj* gobj, s32 copy_wheel_zone) {
    ((VcWork*)gobj->user_data)->copy_wheel_zone = copy_wheel_zone;
}
