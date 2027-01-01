#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/vcwork.h"
#include "game/plwork.h"
#include "game/rider.h"
#include "game/plclearchecker.h"
#include "game/mnmenu.h"
#include "game/gmglobal.h"
#include "game/mpcoll.h"
#include "game/hitcoll.h"
#include "game/rddata.h"
#include "game/lbairride.h"
#include "game/lbvector.h"
#include "game/vcdata.h"

void Rider_FollowMachine(RdWork* p) {
    Vec3 pos;
    Vec3 rot;
    Vec3 scl;
    Vec3 oth;

    MachineGObj_GetRiderSitPos(p->machine_gobj, &pos);
    MachineGObj_GetSitUp(p->machine_gobj, &rot);
    MachineGObj_GetSitForward(p->machine_gobj, &scl);
    MachineGObj_GetSitSide(p->machine_gobj, &oth);
    p->pos.x = pos.x + p->sit_offset.x;
    p->pos.y = pos.y + p->sit_offset.y;
    p->pos.z = pos.z + p->sit_offset.z;
    p->up = rot;
    p->forward = scl;
    p->side = oth;
}

void Rider_ReplaceMachine(RdWork* p, s32 is_bike, s32 kind, s32 keep_hp_max, s32 keep_hp, s32 store_kind, u8 matanim_frame, u8 keep_timed_vanish) {
    VcDesc desc;
    VcWorkSave save;
    Vec3 forward;
    Vec3 up;
    Vec3 vel;
    Vec3 pos;
    s32 copy_wheel_zone;
    f32 c;

    MachineGObj_GetPos(p->machine_gobj, &pos);
    MachineGObj_GetForward(p->machine_gobj, &forward);
    MachineGObj_GetUp(p->machine_gobj, &up);
    MachineGObj_GetVel(p->machine_gobj, &vel);
    vcSaveWork(((HSD_GObj*)p->machine_gobj)->user_data, &save);
    c = 0.0f;
    desc.stats.a[0] = c;
    desc.stats.a[1] = c;
    desc.stats.a[2] = c;
    desc.stats.a[3] = c;
    desc.stats.a[4] = c;
    desc.stats.a[5] = c;
    desc.stats.a[6] = c;
    desc.stats.a[7] = c;
    desc.stats.a[8] = c;
    desc.stats2.a[0] = c;
    desc.stats2.a[1] = c;
    desc.stats2.a[2] = c;
    desc.stats2.a[3] = c;
    desc.stats2.a[4] = c;
    desc.stats2.a[5] = c;
    desc.stats2.a[6] = c;
    desc.stats2.a[7] = c;
    desc.stats2.a[8] = c;
    copy_wheel_zone = MachineGObj_GetCopyWheelZone(p->machine_gobj);
    c = 0.0f;
    desc.hp = c;
    if (keep_hp == 0) {
        save.hp = c;
    }
    if (keep_hp_max != 0) {
        desc.hp_max = MachineGObj_GetHpMax(p->machine_gobj);
    } else {
        desc.hp_max = 0.0f;
    }
    if (keep_timed_vanish) {
        desc.timed_vanish = MachineGObj_IsTimedVanish(p->machine_gobj);
    } else {
        desc.timed_vanish = 0;
    }
    HSD_GObjFree(p->machine_gobj);
    desc.is_bike = is_bike;
    desc.machine_kind = kind;
    desc.forward = forward;
    desc.up = up;
    desc.pos = pos;
    desc.model_scale = plGetMachineScale(p->player);
    desc.replaced = 1;
    desc.is_demo = 0;
    desc.snap_to_ground = 0;
    desc.matanim_frame = matanim_frame;
    Rider_LinkBoardingMachine(p, Machine_Create(&desc));
    Rider_SetMachineGObj(p, p->boarding_machine);
    MachineGObj_OnRiderBoard(p->machine_gobj);
    plStoreMachinePointer(p->player, p->machine_gobj);
    Rider_UpdateMachineExistNum(p);
    Rider_UpdateOnBike(p);
    if (store_kind != 0) {
        plSetIsBike(p->player, MachineGObj_GetKind(p->machine_gobj));
        plSetMachineKind(p->player, MachineGObj_GetMachineKind(p->machine_gobj));
        Rider_UpdateIsBike(p);
    }
    Rider_ApplyStatsToMachine(p);
    MachineGObj_RestoreTempEffects(p->machine_gobj);
    MachineGObj_SetCopyWheelZone(p->machine_gobj, copy_wheel_zone);
    vcRestoreWork(((HSD_GObj*)p->machine_gobj)->user_data, &save);
}

void Rider_ReplaceMachineForAbility(RdWork* p, s32 is_bike, s32 kind, s32 keep_hp_max, u8 matanim_frame)
{
    Rider_ReplaceMachine(p, is_bike, kind, keep_hp_max, 1, 0, matanim_frame, 1);
}

void Rider_EnterMachineActionSleep(RdWork* p) {
    MachineGObj_EnterActionSleep(p->machine_gobj);
}

void Rider_EndMachineSleep(RdWork* p) {
    MachineGObj_EndSleep(p->machine_gobj);
}

void Rider_StartMachineSpin(RdWork* p, s32 val, s32 kind) {
    MachineGObj_StartSpin(p->machine_gobj, val, kind);
}

void Rider_StartMachineQuickSpin(RdWork* p, s32 dir) {
    MachineGObj_StartQuickSpin(p->machine_gobj, dir);
}

f32 Rider_GetMachineQuickSpinFrame(RdWork* d) {
    f32 f = 0.0f;
    HSD_GObj* j = d->machine_gobj;
    if (j != NULL) {
        f = MachineGObj_GetQuickSpinFrame(j) - 1.0f;
    }
    return f;
}

s32 fn_Rider_CanKirbyBoardMachine(RdWork* p, struct HSD_GObj* star) {
    if (p->kind == 0) {
        return Rider_CanBoardMachine(p, star);
    }
    return 0;
}

void Rider_UpdateMachineExistNum(RdWork* o) {
    o->machine_exist_num = MachineGObj_GetExistNum(o->machine_gobj);
}

void Rider_DropPatchesForNewMachine(RdWork* o, HSD_GObj* q) {
    if (q != NULL) {
        if (o->machine_exist_num != MachineGObj_GetExistNum(q)) {
            Rider_DropPatches(o, o->stats.a, 1);
        }
    }
}

void Rider_BoardMachine(RdWork* p) {
    Rider_SetMachineGObj(p, p->boarding_machine);
    MachineGObj_OnRiderBoard(p->machine_gobj);
    Rider_FollowMachine(p);
    plStoreMachinePointer(p->player, p->machine_gobj);
    plSetIsBike(p->player, MachineGObj_GetKind(p->machine_gobj));
    plSetMachineKind(p->player, MachineGObj_GetMachineKind(p->machine_gobj));
    Rider_UpdateIsBike(p);
    Rider_UpdateRaceStats(p);
    p->machine_exist_num = MachineGObj_GetExistNum(p->machine_gobj);
    Rider_ResetPosHistory(p);
    Rider_UpdateOnBike(p);
}

void Rider_ApplyStatsToMachine(RdWork* o) {
    PlBlk24 buf;
    MachineGObj_SetStats(o->machine_gobj, &o->stats);
    plGetStatBonus(o->player, &buf);
    MachineGObj_SetStatBonus(o->machine_gobj, &buf);
}

void Rider_SetMachineGObj(RdWork* o, HSD_GObj* machine_gobj) {
    o->machine_gobj = machine_gobj;
}

void Rider_SetBoardingMachine(RdWork* o, HSD_GObj* boarding_machine) {
    o->boarding_machine = boarding_machine;
}

HSD_GObj* Rider_GetBoardingMachine(RdWork* o) {
    return o->boarding_machine;
}

void Rider_UnlinkBoardingMachine(RdWork* o) {
    MachineGObj_SetBoardingRider(o->boarding_machine, NULL);
    o->boarding_machine = NULL;
    o->no_bump = 0;
}

void Rider_LinkBoardingMachine(RdWork* p, HSD_GObj* machine) {
    p->boarding_machine = machine;
    MachineGObj_SetBoardingRider(machine, p->gobj);
}

void Rider_LeaveMachine(RdWork* o) {
    if (o->kind == 0 && o->can_get_off) {
        rdKirby_GetOffMachine(o, 1);
    } else {
        Rider_ExitMachine(o);
    }
}

void Rider_ExitMachine(RdWork* o) {
    f32 a;
    f32 b;
    HSD_GObj* v = o->machine_gobj;

    if (gmGetCurrentMajor() != 4 || gmIsDamageEnabled() == 0) {
        Rider_SetCameraOnFoot(o, 1);
    }
    Rider_StopPadRumble(o);
    MachineGObj_ResetStats(o->machine_gobj);
    MachineGObj_ClearRider(o->machine_gobj);
    plStoreMachinePointer(o->player, NULL);
    Rider_ResetUpVector(o);
    Rider_InitEnvSphereFromMachine(o, v);
    Rider_ClearAllMotion(o);
    o->coll->offense = 1.0f;
    Rider_ResetSpring(o);
    o->machine_gobj = NULL;
    o->boarding_machine = NULL;
    Rider_ClearOnBike(o);
    fn_gmRaceGetDefaultDamageScales(&a, &b);
    o->damage_scale = b;
    o->plus_patch_timer = 0x14;
    o->minus_patch_timer = 0x14;
}

void Rider_GetMachinePosDelta(RdWork* p, Vec3* out) {
    MachineGObj_GetPosDelta(p->machine_gobj, out);
}

void Rider_UpdateHiddenByMachine(RdWork* o) {
    if (Rider_IsOnMachine(o)) {
        if (MachineGObj_IsRiderHidden(o->machine_gobj)) {
            o->hidden_by_machine = 1;
        } else {
            o->hidden_by_machine = 0;
        }
    } else {
        o->hidden_by_machine = 0;
    }
}

void fn_Rider_UpdateHitCollOnMachine(RdWork* p)
{
}

s32 Rider_GetMachineGroundOrAir(RdWork* p) {
    return MachineGObj_GetGroundOrAir(p->machine_gobj);
}

s32 Rider_IsMachineBoostApplied(RdWork* p) {
    return MachineGObj_IsBoostApplied(p->machine_gobj);
}

s32 Rider_IsMachineDashApplied(RdWork* p) {
    return MachineGObj_IsDashApplied(p->machine_gobj);
}

s32 Rider_IsMachineBadLanding(RdWork* p) {
    return MachineGObj_IsBadLanding(p->machine_gobj);
}

s32 Rider_IsMachinePerfectLanding(RdWork* p) {
    return MachineGObj_IsPerfectLanding(p->machine_gobj);
}

s32 Rider_IsMachineLanding(RdWork* p) {
    return MachineGObj_IsLanding(p->machine_gobj);
}

s32 Rider_GetMachineLandSlopeDir(RdWork* p) {
    return MachineGObj_GetLandSlopeDir(p->machine_gobj);
}

s32 Rider_GetMachineLandSteep(RdWork* p) {
    return MachineGObj_GetLandSteep(p->machine_gobj);
}

s32 Rider_GetMachineDropLevel(RdWork* p) {
    return MachineGObj_GetDropLevel(p->machine_gobj);
}

s32 Rider_IsMachineFallDeath(RdWork* p) {
    return MachineGObj_IsFallDeath(p->machine_gobj);
}

s32 Rider_IsMachineRebirth(RdWork* p) {
    return MachineGObj_IsRebirth(p->machine_gobj);
}

s32 Rider_IsMachineDamaged(RdWork* o) {
    HSD_GObj* p = o->machine_gobj;
    if (p != NULL) {
        return MachineGObj_IsDamaged(p);
    }
    return 0;
}

s32 Rider_ConsumeMachineDamageReact(RdWork* o) {
    HSD_GObj* p = o->machine_gobj;
    if (p != NULL) {
        return MachineGObj_ConsumeDamageReact(p);
    }
    return 0;
}

s32 Rider_GetMachineDamageDir(RdWork* o) {
    HSD_GObj* p = o->machine_gobj;
    if (p != NULL) {
        return MachineGObj_GetDamageDir(p);
    }
    return 4;
}

s32 Rider_GetMachineDamageLevel(RdWork* o) {
    HSD_GObj* p = o->machine_gobj;
    if (p != NULL) {
        return MachineGObj_GetDamageLevel(p);
    }
    return -1;
}

s32 Rider_GetMachineDamageAnim(RdWork* o) {
    HSD_GObj* p = o->machine_gobj;
    if (p != NULL) {
        return MachineGObj_GetDamageAnim(p);
    }
    return 0;
}

s32 Rider_GetMachineDamageKind(RdWork* o) {
    HSD_GObj* p = o->machine_gobj;
    if (p != NULL) {
        return MachineGObj_GetDamageKind(p);
    }
    return 0;
}

s32 Rider_IsMachineKO(RdWork* o) {
    HSD_GObj* p = o->machine_gobj;
    if (p != NULL) {
        return MachineGObj_IsKO(p);
    }
    return 0;
}

void Rider_GetBoardingSitAxes(RdWork* o, Vec3* a, Vec3* b) {
    HSD_GObj* p = o->boarding_machine;
    MachineGObj_GetSitForward(p, a);
    MachineGObj_GetSitUp(p, b);
}

void Rider_UpdateOffense(RdWork* o) {
    if (Rider_IsOnMachine(o)) {
        o->coll->offense = MachineGObj_GetOffense(o->machine_gobj);
    }
}

s32 Rider_IsMachineInSuperJump(RdWork* o) {
    if (Rider_IsOnMachine(o)) {
        return MachineGObj_IsInSuperJump(o->machine_gobj);
    }
    return 0;
}

s32 Rider_IsMachineInCannon(RdWork* o) {
    if (Rider_IsOnMachine(o)) {
        return MachineGObj_IsInCannon(o->machine_gobj);
    }
    return 0;
}

s32 Rider_IsMachineInGondola(RdWork* o) {
    if (Rider_IsOnMachine(o)) {
        return MachineGObj_IsInGondola(o->machine_gobj);
    }
    return 0;
}

s32 Rider_IsMachineOnRail(RdWork* o) {
    if (Rider_IsOnMachine(o)) {
        return MachineGObj_IsOnRail(o->machine_gobj);
    }
    return 0;
}

s32 Rider_IsMachineQuickSpin(RdWork* o) {
    if (Rider_IsOnMachine(o)) {
        return MachineGObj_IsQuickSpin(o->machine_gobj);
    }
    return 0;
}

void rdLoadHitlagShakeJObj(HSD_JObj** o, s32 n) {
    s32 i;
    Vec3 v;

    if (*o != NULL) {
        rdRemoveHitlagShakeJObj(o);
    }
    i = 3;
    if (n <= stc_rdCommonParam->thresh[2]) {
        i = 2;
        if (n <= stc_rdCommonParam->thresh[1]) {
            i = 1;
            if (n <= stc_rdCommonParam->thresh[0]) {
                i = 0;
            }
        }
    }
    *o = HSD_JObjLoadJoint(lbGetDummyJoint());
    if (*o != NULL) {
        rdInitHitlagShakeAnim(o);
        v.x = v.y = v.z = stc_rdCommonParam->scale[i];
        HSD_JObjSetScale(*o, &v);
    }
}

void rdRemoveHitlagShakeJObj(HSD_JObj** o) {
    if (*o != NULL) {
        HSD_JObjRemove(*o);
    }
    *o = NULL;
}

void rdInitHitlagShakeAnim(HSD_JObj** o) {
    lbCopyJointSRT(*o, lbGetDummyJoint());
    HSD_JObjAddAnim(*o, *stc_rdDataCommon->rider_anim, NULL, NULL);
    HSD_JObjReqAnimAll(*o, 0.0f);
    JObj_SetAllAOBJLoopByFlags(*o, 0xFFFF);
    HSD_AObjSetRate((*o)->aobj, 1.0f);
}

void rdUpdateHitlagShake(HSD_JObj** o, Vec3* out) {
    Vec3 s;
    if (*o != NULL) {
        HSD_JObjAnimAll(*o);
        HSD_JObjGetTranslation(*o, out);
        HSD_JObjGetScale(*o, &s);
        out->x *= s.x;
        out->y *= s.y;
        out->z *= s.z;
    }
}

void Rider_StartHitlagShake(RdWork* o, s32 n) {
    if (Rider_IsOnMachine(o) == 0) {
        rdLoadHitlagShakeJObj(&o->hitlag_shake_jobj, n);
    } else {
        MachineGObj_StartHitlagShake(o->machine_gobj, n);
    }
}

f32 Rider_GetHitlagScale(u32 n) {
    switch (n) {
    case 1:
        return stc_rdCommonParam->hitlag_scale_fire;
    case 3:
        return stc_rdCommonParam->hitlag_scale_cutup;
    case 7:
        return stc_rdCommonParam->hitlag_scale_numb;
    case 2:
        return stc_rdCommonParam->hitlag_scale_elec;
    case 4:
        return stc_rdCommonParam->hitlag_scale_ice;
    case 6:
        return stc_rdCommonParam->hitlag_scale_spin;
    }
    return 1.0f;
}

f32 (*fn_rdBuildOffsetViewMtx(HSD_CObj* cobj, Vec3* t2, Vec3* t1, Mtx out))[4] {
    Mtx m;
    Mtx b;
    Mtx a;

    if (t2->x || t2->y ||
        t2->z || t1->x ||
        t1->y || t1->z) {
    f32 (*src)[4] = cobj->view_mtx;
    if (t1->x || t1->y ||
        t1->z) {
        PSMTXIdentity(b);
        b[0][3] = t1->x;
        b[1][3] = t1->y;
        b[2][3] = t1->z;
        PSMTXConcat(src, b, m);
    } else {
        PSMTXCopy(src, m);
    }
    if (t2->x || t2->y ||
        t2->z) {
        PSMTXIdentity(a);
        a[0][3] = t2->x;
        a[1][3] = t2->y;
        a[2][3] = t2->z;
        PSMTXConcat(a, m, out);
    } else {
        PSMTXCopy(m, out);
    }
    return out;
    }
    return NULL;
}

static inline f32 fabsf_(f32 x) {
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

void rdCalcItemDropDir(HitDamage* damage, Vec3* a, Vec3* out) {
    Vec3 v;
    Vec3 up;

    v = damage->knockback_dir;
    lbvector_NormalizeWithAxisFallback(&v, &v);
    if (fabsf_(v.y) < 0.9f) {
        up.x = up.z = 0.0f;
        up.y = 1.0f;
        lbvector_ProjectOntoPlane(&up, &v, &v);
    } else {
        v.x = -a->x;
        v.y = -a->y;
        v.z = -a->z;
    }
    *out = v;
}

void Stat_AddClamped(f32* stats, s32 idx, s32 amount) {
    f32 min = gmGetPatchMin();
    f32 max;
    f32 famount = amount;
    if (famount + stats[idx] < min) {
        stats[idx] = min;
    } else {
        stats[idx] += (f32)amount;
        max = gmGetPatchMax();
        if (stats[idx] > max) {
            stats[idx] = max;
        }
    }
}

void Stat_AddClampedAll(f32* stats, s32 amount) {
    s32 i;
    for (i = 0; i < 9; i++) {
        Stat_AddClamped(stats, i, amount);
    }
}

void Stat_CopyClampedAll(PlBlk24* out, PlBlk24* in) {
    f32 min;
    f32 max;
    s32 i;

    *out = *in;
    min = gmGetPatchMin();
    max = gmGetPatchMax();
    for (i = 0; i < 9; i++) {
        if (out->a[i] > max) {
            out->a[i] = max;
        } else if (out->a[i] < min) {
            out->a[i] = min;
        }
    }
}

s32 Rider_IsMachineAdhered(RdWork* o) {
    HSD_GObj* p = o->machine_gobj;
    if (p != NULL) {
        return MachineGObj_IsAdhered(p);
    }
    return 0;
}

s32 Rider_IsKirbyMachineGObjAdhered(RdWork* o, HSD_GObj* q) {
    if (o->kind == 0 && q != NULL) {
        return MachineGObj_IsAdhered(q);
    }
    return 0;
}

s32 Rider_IsKirbyMachineAdhered(RdWork* p) {
    s32 s = p->kind;
    HSD_GObj* q = p->machine_gobj;
    if (s == 0 && q != NULL) {
        return MachineGObj_IsAdhered(q);
    }
    return 0;
}

void Rider_ResolveTopColAnim(RdWork* p, s32 a) {
    if (p->machine_gobj != NULL) {
        s32 n = vcGetColAnimPrio(p->machine_gobj->user_data);
        if (Rider_GetColAnimPrio(p) < n) {
            vcResolveColAnim(p->machine_gobj->user_data, a);
            p->colanim_on_machine = 1;
        }
    }
    if (!p->colanim_on_machine) {
        Rider_ResolveColAnim(p, a);
    }
}

void Rider_ClearResolvedColAnim(RdWork* p) {
    if (p->colanim_on_machine) {
        vcClearCurrentColAnim(p->machine_gobj->user_data);
        p->colanim_on_machine = 0;
    } else {
        Rider_ClearCurrentColAnim(p);
    }
}

f32 vcGetSoundRadius(void) {
    return vcSoundCommon->radius;
}

void Rider_GiveMachineIntangibility(RdWork* p, s32 frames) {
    HSD_GObj* q = p->machine_gobj;
    if (q != NULL) {
        MachineGObj_GiveIntangibility(q, frames);
    }
}

void Rider_ResetStartingMachine(RdWork* p, HSD_GObj* gobj) {
    if (p->kind == 0 && p->can_get_off) {
        HSD_GObj* q = p->machine_gobj;
        if (q == gobj || q == NULL) {
            plSetIsBike(p->player, 0);
            plSetMachineKind(p->player, 1);
        }
    }
}

void Rider_UpdateIsBike(RdWork* p) {
    HSD_GObj* q = p->machine_gobj;
    if (q != NULL) {
        p->is_bike = MachineGObj_GetKind(q);
    } else {
        p->is_bike = -1;
    }
}

void Rider_UpdateOnBike(RdWork* p) {
    if (p->kind == 0) {
        if (p->is_bike == 1) {
            p->on_bike = 1;
        } else {
            p->on_bike = 0;
        }
    }
}

void Rider_ClearOnBike(RdWork* p) {
    if (p->kind == 0) {
        p->on_bike = 0;
    }
}

void Rider_DisableHitlag(RdWork* p) {
    HSD_GObj* q = p->machine_gobj;
    if (q != NULL) {
        MachineGObj_DisableHitlag(q);
        p->no_hitlag = 1;
    }
}

void Rider_EnableHitlag(RdWork* p) {
    HSD_GObj* q = p->machine_gobj;
    if (q != NULL) {
        MachineGObj_EnableHitlag(q);
        p->no_hitlag = 0;
    }
}
