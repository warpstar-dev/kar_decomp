#include "types.h"
#include "game/lbdvd.h"
#include "dolphin/mtx.h"
#include "msl/string.h"
#include "game/lbarchive.h"
#include "game/plwork.h"
#include "game/vcdevice.h"
#include "game/clobject.h"
#include "game/machine.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/vcgenerator.h"
#include "game/vcdata.h"
#include "game/vccommonstate.h"
#include "sysdolphin/baselib/mtx.h"

VcCommonParam* stc_vcCommonParam;

extern void* stc_vcDataLookup[2][19]; /* VcData* per [VcWork.kind][machine_kind] (vcLoadVehicleArchive) */
extern VcArchive var_vcStarFiles[];
extern VcArchive var_vcWheelFiles[];
extern VcKindFuncs vcStar_KindDesc;
extern VcKindFuncs vcWheel_KindDesc;
extern VcArchive* var_vcKindArchives[2];

/* the archives with the data of the two families, by VcWork.kind */
VcArchive vcDataKindArchives[] = {
    { "VcStar.dat", "vcDataKindStar" },
    { "VcWheel.dat", "vcDataKindWheel" },
};

/* the machine kinds vcPreloadStageArchives loads for a stage that takes every machine */
u8 var_vcPreloadFlags[] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0 };

HSD_ObjAllocData vc_alloc_data;
HSD_ObjAllocData vc_joint_alloc_data;
HSD_ObjAllocData vc_dobj_alloc_data;
HSD_ObjAllocData vc_attr_alloc_data;

VcSoundKind** vcSoundKind;
VcSoundCommon* vcSoundCommon;
VcSoundKindParam* vcSoundKindParam;
VcCommonData* stc_vcDataCommon;
s32 vcMachineNum;
s32 vcFormationNum;
s32 vcExistNum;         /* the serial number of the next machine (VcWork.exist_num) */
f32 vcDamageMultiplier; /* vcSetDamageMultiplier */

void vcInit(void) {
    VcKindFuncs** p;
    s32 i;
    HSD_ObjAllocInit(&vc_alloc_data, 0x1BC0, 4);
    vcInitDataLookup();
    vcLoadCommon();
    vcSetDamageMultiplier();
    HSD_ObjAllocInit(&vc_joint_alloc_data, 0xC8, 4);
    HSD_ObjAllocInit(&vc_dobj_alloc_data, 0x64, 4);
    vcInitAttrPool();
    for (i = 0; i < 2; i++) {
        VcKindFuncs* a = vcKindDescTable[i];
        if (a->var_setup != NULL) {
            a->var_setup();
        }
    }
    vcAllocSlots();
    vcFormationInit();
    vcFormationNum = 0;
    vcExistNum = 0;
    vcMachineNum = 0;
}

void vcInitWork(HSD_GObj* gobj, VcDesc* d) {
    VcWork* p = gobj->user_data;
    memset(p, 0, sizeof(VcWork));
    p->gobj = gobj;
    p->kind = d->is_bike;
    p->exist_num = vcExistNum;
    p->slot = 0x17;
    p->formation_slot = 5;
    p->gen_area = -1;
    p->gen_index = -1;
    p->machine_kind = d->machine_kind;
    p->model_scale_default = p->model_scale = d->model_scale;
    p->data = stc_vcDataLookup[p->kind][p->machine_kind];
    p->common_states = vcCommon_StateTable;
    p->kind_states = vcKindDescTable[p->kind]->states;
    p->common_actions = vcCommon_ActionTable;
    p->kind_actions = vcKindDescTable[p->kind]->actions;
    p->pos = d->pos;
    p->prev_pos = p->pos;
    p->prev_center = p->pos;
    p->center = p->prev_center;
    p->forward = d->forward;
    p->up = d->up;
    p->replaced = d->replaced;
    p->is_demo = d->is_demo;
    p->snap_to_ground = d->snap_to_ground;
    p->stats = d->stats;
    p->stats2 = d->stats2;
    p->hp = d->hp;
    p->desc_hp_max = d->hp_max;
    p->timed_vanish = d->timed_vanish;
    p->in_view = 1;
    p->draw_switch.model = 1;
}

#define Z 0.0f
void vcResetWork(VcWork* p) {
    p->boarding_rider = NULL;
    p->model_scale = p->model_scale_default;
    p->script_signals.word = 0;
    p->script_timer = Z;
    p->ground_contact = p->prev_ground_contact = 0;
    p->prev_ground_material = 0x2F;
    p->ground_material = 0x2F;
    p->floor_contact = 0;
    p->adhere_face = -1;
    p->coll_desc_dirty = 0;
    p->pos_delta.x = p->pos_delta.y = p->pos_delta.z = Z;
    p->ground_or_air = 0;
    p->rough_ratio = Z;
    p->dash_frame = 0;
    p->dash_zone_id = -1;
    p->spin_panel_zone = -1;
    p->floor_switch_zone = -1;
    p->switch_zone = -1;
    p->copy_wheel_zone = -1;
    p->downforce_zone = -1;
    p->charge_applied = 0;
    p->drag_sum = Z;
    p->engine_level = Z;
    p->engine_boost_frames = 0;
    p->engine_boost_charge = 0;
    p->bump_height = Z;
    p->bump_offset.x = p->bump_offset.y = p->bump_offset.z = Z;
    p->skid_offset.x = p->skid_offset.y = p->skid_offset.z = Z;
    p->course_pos.id = -1;
    p->wrong_way = 0;
    p->wrong_way_frames = p->right_way_frames = 0;
    p->var_on_interrupt = 0;
    p->ground_push.id = p->ground_push.prev_id = -1;
    p->ground_push.prev_push.x = p->ground_push.prev_push.y = p->ground_push.prev_push.z = Z;
    p->conveyor_push.id = p->conveyor_push.prev_id = -1;
    p->conveyor_push.prev_push.x = p->conveyor_push.prev_push.y = p->conveyor_push.prev_push.z = Z;
    p->move_accel.x = p->move_accel.y = p->move_accel.z = Z;
    p->move_delta.x = p->move_delta.y = p->move_delta.z = Z;
    p->prev_move_delta.x = p->prev_move_delta.y = p->prev_move_delta.z = Z;
    p->airflow_vel.x = p->airflow_vel.y = p->airflow_vel.z = Z;
    p->rail_exit_timer = 0;
    p->trail_force = Z;
    p->trail_ef_accum = Z;
    p->var_top_speed_add = Z;
    p->var_top_speed_range = Z;
    p->var_low_speed_accel = Z;
    p->plus_patch_timer = 0x14;
    p->minus_patch_timer = 0x14;
    p->oneshot_cooldown = 0;
    p->yaku_gobj = 0;
    p->dmg_accumulator = Z;
    p->heal_pending = Z;
    p->hit_stun = 0;
    p->damage_brake_scale = 1.0f;
    p->in_hitlag = 0;
    p->rider_hitlag = 0;
    p->rider_hitlag_victim = 0;
    p->hitlag = 0;
    p->hitlag_frames = 0;
    p->hitlag_victim = 0;
    p->no_hitlag = 0;
    p->extra_hitlag_frames = 0;
    p->axes_reset_pending = 0;
    p->boost_flash_frames = 0;
    p->boost_frames = 0;
    p->land_slope_dir = 0;
    p->land_steep = 0;
    p->drop_level = 0;
    p->hitlag_shake_offset.x = p->hitlag_shake_offset.y = p->hitlag_shake_offset.z = Z;
    p->wall_push.x = p->wall_push.y = p->wall_push.z = Z;
    p->wall_push_frames = 0;
    p->hitlag_shake_jobj = 0;
    p->boost_hit_frames = 0;
    p->wall_stuck_timer = 0;
    p->pitch = Z;
    p->roll = Z;
    p->ground_frames = p->air_frames = 0;
    p->charge_rising = 0;
    p->charge_ef_timer = 0;
    p->over_water = 0;
    p->water_ef_timer = 0;
    p->wall_turn = Z;
    p->wall_reflect = Z;
    p->skid_level = Z;
    p->accel_bonus_timer = 0;
    p->accel_bonus_frames = 0;
    p->accel_bonus = Z;
    p->skid_colanim_on = 0;
    p->heal_frames = 0;
    p->skid_ef_accum = Z;
    p->takeoff_frames = 0;
    p->fwd_accel_sum = p->prev_fwd_accel_sum = Z;
    p->last_patch_stat = -1;
    p->var_wall_launched = 0;
    p->prev_wall_hit = p->wall_hit = 0;
    vcInitTempEffects(p);
    p->candy = 0;
    p->slip = Z;
    p->rev = Z;
    p->dummy[0] = Z;
    p->dummy[1] = Z;
    p->dummy[2] = Z;
    p->dummy[3] = Z;
}

/* the machine model: its joint tree becomes the GObj's object */
static inline void loadModel(VcWork* p)
{
    HSD_JObj* jobj;

    p->joint_desc = p->data->model->joint_desc;
    jobj = HSD_JObjLoadJoint(p->joint_desc);
    GObj_AddObject(p->gobj, HSD_GObj_JObjKind, jobj);
}

HSD_GObj* Machine_Create(VcDesc* desc) {
    VcWork* p;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    Vec3 v;
    Mtx m;

    gobj = GObj_Create(0x10, 9, 0);
    GObj_SetupGXLink(gobj, vcGX, 5, 1);
    p = HSD_ObjAlloc(&vc_alloc_data);
    GObj_InitUserData(gobj, 0x10, vcUserDataDtor, p);
    vcLoadVehicleArchive(desc->is_bike, desc->machine_kind);
    vcInitWork(gobj, desc);
    vcAllocAttrStruct(p);
    vcClearMashChanged(p);
    vcInitParam(p);
    loadModel(p);
    vcAllocJoints(p);
    vcInitJointsAndDObjs(p);
    vcInitMatAnimFrame(p, desc);
    vcInitDisplayGroups(p);
    vcAllocEfGroups(p);
    vcCreateShadow(p);
    vcCreateBumpSkidJObjs(p);
    vcCreateArrow(p);
    vcAllocEnvSpheres(p);
    vcInitAudio(p);
    vcPlaySpawnSound(p);
    vcInitColAnim(p);
    vcCreateLightUser(p);
    if (vcKindDescTable[p->kind]->create != NULL) {
        vcKindDescTable[p->kind]->create(p);
    }
    vcInitHurtData(p);
    HSD_GObj_SetupProc(gobj, vcThink, 0);
    HSD_GObj_SetupProc(gobj, vcAnimThink, 1);
    HSD_GObj_SetupProc(gobj, vcInputThink, 3);
    HSD_GObj_SetupProc(gobj, vcPhysicsThink, 4);
    HSD_GObj_SetupProc(gobj, vcEnvCollThink, 5);
    HSD_GObj_SetupProc(gobj, vcPostCollThink, 6);
    HSD_GObj_SetupProc(gobj, vcTriggerThink, 7);
    HSD_GObj_SetupProc(gobj, vcUpdateHitColl, 9);
    HSD_GObj_SetupProc(gobj, vcDmgApply, 0xA);
    HSD_GObj_SetupProc(gobj, vcShadowThink, 0x15);
    vcSetOrientation(p, &p->forward, &p->up);
    vcUpdateModelTransform(p);
    jobj = p->joints[0].jobj;
    HSD_MtxInverse(HSD_JObjGetMtxPtr(jobj), m);
    vcGetRiderSitPos(p, &v);
    PSMTXMultVec(m, &v, &p->local_sit_pos);
    vcUpdateCenter(p);
    PSMTXMultVec(m, &p->center, &p->local_center);
    vcInitDragCoef(p);
    if (vcKindDescTable[p->kind]->var_postcreate != NULL) {
        vcKindDescTable[p->kind]->var_postcreate(p);
    }
    vcSetOrientation(p, &p->forward, &p->up);
    vcUpdateModelTransform(p);
    vcResetWork(p);
    vcClearMashCount(p);
    vcSetMaxHP(p);
    vcUpdateParam(p);
    vcResetAllColAnim(p);
    vcInitLightUserPos(p);
    vcClearAllVel(p);
    vcInitEnvSpheres(p);
    vcCheckInitialGround(p);
    vcUpdateGravity(p);
    vcClearInput(p);
    vcInitCoursePos(p);
    vcResetCollisionHandle(p);
    vcInitSurfaceEffect(p);
    vcClearCharge(p);
    vcResetBump(p);
    vcSetArrowParent(p, 0, 1);
    vcInitAirflowTrail(p);
    if (vcKindDescTable[p->kind]->init != NULL) {
        vcKindDescTable[p->kind]->init(p);
    }
    vcInitMotion(p, &p->motion);
    vcInitMotion(p, &p->motion2);
    vcInitHitTrigger(p);
    vcInitCandyHitColl(p);
    vcInitBoostHitColl(p);
    vcInitHeadOnHitColl(p);
    vcClearAtkRec(p);
    vcEnterWait(p);
    vcResetAction(p);
    vcMachineNum++;
    vcExistNum++;
    return gobj;
}

void Machine_ActionStateChange(VcWork* p, s32 action, s32 anim, s32 flags, f32 frame, f32 rate) {
    VcStateRow* e;
    HitAtkId old;
    s32 idx;
    f32 zero = 0.0f;
    p->state = action;
    vcUpdateModelTransform(p);
    if (flags & 0x20) {
        vcResetAction(p);
        p->no_action_change = 1;
    } else {
        p->no_action_change = 0;
    }
    if (p->coll_desc_dirty) {
        vcRefreshCollisionSegments(p);
    }
    if (!(flags & 4)) {
        if (p->coll->base_state != 0) {
            vcSetHurtState(p, 0);
        }
        clobject_ResetSegmentsState(p->coll);
    }
    if (!(flags & 2) && p->disp_group_dirty) {
        vcApplyDirtyDisplayGroups(p);
    }
    if (!(flags & 0x80)) {
        vcResetStateColAnim(p);
    }
    if (!(flags & 1)) {
        vcDestroyStateEfGroup(p);
    }
    if (!(flags & 0x40)) {
        vcStopStateSFX(p);
    }
    p->no_hit_coll = 0;
    p->no_bump = 0;
    p->no_bump_push = 0;
    p->no_item_pickup = 0;
    p->jumping = p->flying = p->landing = p->bad_landing =
        p->super_jump = p->jump_cam = p->on_rail = p->charging =
        p->in_cannon = p->in_gondola = p->fall_death = p->rebirth =
        p->ko = p->adhered = p->knocked_away = p->vanishing =
        p->run_push_forward = 0;
    p->riding_yaku = 0;
    p->model_hidden = 0;
    p->no_shadow = 0;
    p->rider_hidden = 0;
    p->cannon_anim = 0;
    p->no_zones = 0;
    p->no_rail_attach = 0;
    p->engine_off = 0;
    p->wait_stop = 0;
    p->no_arrow = 0;
    p->no_trail = p->no_trail & 2;
    p->no_body_attack = p->no_body_attack & 2;
    p->no_machine_bump = p->no_machine_bump & 2;
    if (vcKindDescTable[p->kind]->on_state_change != NULL) {
        vcKindDescTable[p->kind]->on_state_change(p);
    }
    if (action >= 8) {
        e = &p->kind_states[action - 8];
    } else {
        e = &p->common_states[action];
    }
    if (anim != -1) {
        idx = anim;
    } else {
        idx = e->anim;
    }
    vcSetMotion(p, &p->motion, idx, frame, rate);
    if (frame == zero && idx != -1) {
        vcStateColAnimThink(p);
    }
    old = p->atk_rec.id;
    p->state_atk_id.w = e->atk_id;
    vcUpdateAttackId(p);
    if (!(flags & 8)) {
        plRecordAttack(p->rider_gobj, &p->atk_rec.id, old);
    }
    p->cb.anim = e->cb.anim;
    p->cb.input = e->cb.input;
    p->cb.phys = e->cb.phys;
    p->cb.coll = e->cb.coll;
    p->postcoll_cb = 0;
    p->trigger_cb = 0;
    p->think = 0;
    p->damage_cb = 0;
    p->deal_dmg_cb = 0;
    p->hurtbox_detect_cb = 0;
    p->state_on_interrupt = 0;
    p->pre_hitlag_cb = 0;
    p->post_hitlag_cb = 0;
}

void vcSetAction(VcWork* p, VcAction action, s32 anim, s32 flags, f32 frame, f32 rate) {
    VcActionRow* e;
    HitAtkId old;
    s32 idx;
    f32 zero = 0.0f;
    if (p->no_action_change) {
        return;
    }
    p->action = action;
    if (action >= 0xE) {
        e = &p->kind_actions[action - 0xE];
    } else {
        e = &p->common_actions[action];
    }
    clobject_DisableAllHitSlots(p->coll);
    if (!(flags & 0x10)) {
        vcResetHitTrigger(p);
    }
    if (!(flags & 0x80)) {
        vcResetActionColAnim(p);
    }
    if (!(flags & 1)) {
        vcDestroyActionEfGroup(p);
    }
    vcClearMashChanged(p);
    p->damaged = p->sleeping = p->quick_spin = 0;
    p->no_input = 0;
    p->wall_reflect = 0.0f;
    p->no_trail &= 1;
    p->no_body_attack &= 1;
    p->no_machine_bump &= 1;
    if (anim != -1) {
        idx = anim;
    } else {
        idx = e->anim;
    }
    vcSetMotion(p, &p->motion2, idx, frame, rate);
    if (idx != -1) {
        vcDisableMotionAnim(&p->motion);
        if (frame == zero) {
            vcActionColAnimThink(p);
        }
    } else {
        vcEnableMotionAnim(p, &p->motion);
    }
    old = p->atk_rec.id;
    p->action_atk_id.w = e->atk_id;
    vcUpdateAttackId(p);
    if (!(flags & 8)) {
        plRecordAttack(p->rider_gobj, &p->atk_rec.id, old);
    }
    p->anim_pre_cb = e->anim_pre_cb;
    p->input_pre_cb = e->input_pre_cb;
    p->phys_pre_cb = e->phys_pre_cb;
}

void vcThink(HSD_GObj* gobj) {
    VcWork* rd = gobj->user_data;
    vcNullCharge(rd);
    vcClearAccel(rd);
    vcClearPush(rd);
    vcChargeUpdate(rd);
    clobject_ClearDamage(rd->coll);
    vcUpdateHitlagTimer(rd);
    if (rd->rail_exit_timer != 0) {
        rd->rail_exit_timer--;
    }
    if (rd->dash_frame != 0) {
        rd->dash_frame--;
    }
    if (rd->accel_bonus_timer != 0) {
        rd->accel_bonus_timer--;
    }
    if (rd->takeoff_frames != 0) {
        rd->takeoff_frames--;
    }
    if (rd->oneshot_cooldown != 0) {
        rd->oneshot_cooldown--;
    }
    rd->prev_wall_hit = rd->wall_hit;
    vcTickEffectTimers(rd);
    rd->skid_level = rd->drag_sum = 0.0f;
    rd->perfect_landing = rd->boost_applied = rd->dash_applied = 0;
    rd->prev_fwd_accel_sum = rd->fwd_accel_sum;
    rd->fwd_accel_sum = 0.0f;
    if (rd->axes_reset_pending) {
        vcResetToBaseOrientation(rd);
        rd->axes_reset_pending = 0;
    }
    if (rd->ground_or_air == 0) {
        rd->ground_frames++;
    } else {
        rd->air_frames++;
    }
    vcUpdateTrailForce(rd);
    if (rd->think != NULL) {
        rd->think(rd);
    }
    if (vcKindDescTable[rd->kind]->var_post_think != NULL) {
        vcKindDescTable[rd->kind]->var_post_think(rd);
    }
}

void vcAnimThink(HSD_GObj* gobj) {
    VcWork* rd = gobj->user_data;
    if (HurtData_TickIntangibility(rd->coll) != 0) {
        vcEndColAnim(rd, 2);
    }
    if (HurtData_TickInvincibility(rd->coll) != 0) {
        vcEndColAnim(rd, 3);
    }
    vcUpdateHeal(rd);
    vcUpdateHitlag(rd);
    if (!rd->in_hitlag) {
        vcUpdateAnim(rd, &rd->motion);
        vcUpdateAnim(rd, &rd->motion2);
        if (rd->anim_pre_cb != NULL) {
            rd->anim_pre_cb(rd);
        }
        if (rd->cb.anim != NULL) {
            rd->cb.anim(rd);
        }
        if (vcKindDescTable[rd->kind]->anim_think != NULL) {
            vcKindDescTable[rd->kind]->anim_think(rd);
        }
    } else {
        vcHitlagShakeThink(rd);
    }
    vcColAnimThink(rd);
}

void vcInputThink(HSD_GObj* gobj) {
    VcWork* rd = gobj->user_data;
    if (rd->no_input) {
        vcClearInput(rd);
    } else {
    if (rd->nml_stickY < -stc_vcCommonParam->stick_tilt_y) {
        if (rd->stick_down_frames < 0xFE) {
            rd->stick_down_frames++;
        }
    } else {
        rd->stick_down_frames = 0;
    }
    if (rd->nml_stickY > stc_vcCommonParam->stick_tilt_y) {
        if (rd->stick_up_frames < 0xFE) {
            rd->stick_up_frames++;
        }
    } else {
        rd->stick_up_frames = 0;
    }
    }
    if (rd->input_pre_cb != NULL) {
        rd->input_pre_cb(rd);
    }
    if (rd->cb.input != NULL) {
        rd->cb.input(rd);
    }
}

void vcPhysicsThink(HSD_GObj* gobj) {
    VcWork* p = gobj->user_data;
    if (p->phys_pre_cb != NULL) {
        p->phys_pre_cb(p);
    }
    if (p->cb.phys != NULL) {
        p->cb.phys(p);
    }
    vcDecayKnockbackVel(p);
    if (p->on_rail) {
        if (vcAdvanceRailParam(p, &p->mv.rail.rail_id, &p->mv.rail.param,
                        p->mv.rail.speed + (p->mv.rail.tangent.x * p->knockback_vel.x + p->mv.rail.tangent.y * p->knockback_vel.y + p->mv.rail.tangent.z * p->knockback_vel.z),
                        1) == 0) {
            vcUpdateRailPos(p);
            p->pos.x += p->vel.x;
            p->pos.y += p->vel.y;
            p->pos.z += p->vel.z;
        }
    } else {
        p->vel.x += p->accel.x;
        p->vel.y += p->accel.y;
        p->vel.z += p->accel.z;
        p->pos.x += p->vel.x;
        p->pos.y += p->vel.y;
        p->pos.z += p->vel.z;
        p->pos.x += p->push_vel.x;
        p->pos.y += p->push_vel.y;
        p->pos.z += p->push_vel.z;
        p->pos.x += p->knockback_vel.x;
        p->pos.y += p->knockback_vel.y;
        p->pos.z += p->knockback_vel.z;
        p->pos.x += p->var_extra_vel.x;
        p->pos.y += p->var_extra_vel.y;
        p->pos.z += p->var_extra_vel.z;
        p->pos.x += p->ground_push.push.x;
        p->pos.y += p->ground_push.push.y;
        p->pos.z += p->ground_push.push.z;
        p->pos.x += p->conveyor_push.push.x;
        p->pos.y += p->conveyor_push.push.y;
        p->pos.z += p->conveyor_push.push.z;
    }
}

void vcEnvCollThink(HSD_GObj* gobj) {
    VcWork* rd = gobj->user_data;
    vcUpdateWallPush(rd);
    rd->wall_hit = 0;
    rd->var_wall_launched = 0;
    rd->rough_ratio = 0.0f;
    if (rd->cb.coll != NULL) {
        rd->cb.coll(rd);
    }
    if (vcKindDescTable[rd->kind]->env_coll_think != NULL) {
        vcKindDescTable[rd->kind]->env_coll_think(rd);
    }
    vcApplyBreakSpeedLoss(rd);
    Machine_CheckFallDeath(rd);
    if (vcUpdateZoneContacts(rd) == 0) {
        if (vcCheckRail(rd) != 0) {
            return;
        }
    }
}

void vcPostCollThink(HSD_GObj* gobj) {
    VcWork* rd = gobj->user_data;
    if (rd->postcoll_cb != NULL) {
        rd->postcoll_cb(rd);
    }
    vcCheckYakuEnter(rd);
    vcUpdateModelTransform(rd);
    vcApplyModelOffset(rd);
    vcUpdateCenter(rd);
    vcUpdateGravity(rd);
}

void vcTriggerThink(HSD_GObj* gobj) {
    VcWork* rd = gobj->user_data;
    if (rd->trigger_cb != NULL) {
        rd->trigger_cb(rd);
    }
    clobject_Update(rd->coll, &rd->center, rd->model_scale, rd->ground_or_air, &rd->gravity_up);
    vcUpdateHitTriggerMotion(rd);
    vcUpdateHeadOnHitColl(rd);
    vcUpdateAudioEmitter(rd);
    vcUpdateEffects(rd);
    vcSpawnAirflowTrail(rd);
    vcUpdateStopped(rd);
    vcUpdateArrowTilt(rd);
    if (vcKindDescTable[rd->kind]->think != NULL) {
        vcKindDescTable[rd->kind]->think(rd);
    }
    vcUpdateCoursePos(rd);
    vcUpdateWrongWay(rd);
    vcUpdateLightUser(rd);
}

void vcUpdateHitColl(HSD_GObj* gobj) {
    VcWork* rd = gobj->user_data;
    if (!rd->no_hit_coll) {
        HitColl_Init(rd->coll);
        vcCheckRiderCollision(rd);
        vcCheckMachineCollision(rd);
        vcCheckProjectileCollision(rd);
        vcCheckEventCollision(rd);
        vcCheckItemCollision(rd);
        vcCheckStageCollision(rd);
        vcCheckMachineBump(rd);
        vcCheckItemBump(rd);
        vcCheckItemPickup(rd);
        HitColl_ActOnCollision(rd->coll);
        vcActOnHitCollision(rd);
    }
}

void vcDmgApply(HSD_GObj* gobj)
{
    HitDamage* r;
    VcWork* p;
    s32 val;
    s32 flag;
    s32 a;
    f32 f0;
    f32 f1;
    f32 scale;
    HitDealt* v;
    HSD_GObj** x64;
    HitObject* q;
    s32 b;
    f32 zero = 0.0f;

    p = gobj->user_data;
    val = 0;
    flag = 0;
    scale = 1.0f;
    q = p->coll;
    v = &q->dealt;
    r = &q->damage;
    x64 = &q->detect_owner;

    a = v->max_dealt;
    b = v->max_clash;
    f0 = r->amount;
    f1 = r->taken;

    if (f0 != zero) {
        Machine_GiveDamage(p, f1, r);
        if (p->damage_cb != NULL) {
            p->damage_cb(p, r);
        }
        vcInterruptByDamage(p, r);
        scale = fn_vcGetHitlagScale(p->damage.kind);
        flag = 1;
        val = r->max_taken;
    } else if (b != 0) {
        val = b;
    } else if (a != 0) {
        if (p->deal_dmg_cb != NULL) {
            p->deal_dmg_cb(p, v);
        }
        val = a;
    } else if (*x64 != NULL) {
        if (p->hurtbox_detect_cb != NULL) {
            p->hurtbox_detect_cb(p, x64);
        }
    }
    if (f0 == zero && f1 != zero) {
        Machine_GiveDamage(p, f1, r);
    }
    if (vcCheckKO(p) == 0 && val != 0) {
        vcSetHitlag(p, val, flag, scale);
    }
}

void vcShadowThink(HSD_GObj* gobj) {
    VcWork* p = ((HSD_GObj*)gobj)->user_data;
    p->pos_delta.x = p->pos.x - p->prev_pos.x;
    p->pos_delta.y = p->pos.y - p->prev_pos.y;
    p->pos_delta.z = p->pos.z - p->prev_pos.z;
    p->prev_pos = p->pos;
    p->move_accel.x = p->move_delta.x - p->prev_move_delta.x;
    p->move_accel.y = p->move_delta.y - p->prev_move_delta.y;
    p->move_accel.z = p->move_delta.z - p->prev_move_delta.z;
    p->prev_move_delta = p->move_delta;
    p->prev_center = p->center;
    p->ground_push.prev_push = p->ground_push.push;
    p->ground_push.prev_id = p->ground_push.id;
    p->conveyor_push.prev_push = p->conveyor_push.push;
    p->conveyor_push.prev_id = p->conveyor_push.id;
    p->prev_ground_contact = p->ground_contact;
    p->prev_ground_normal = p->ground_normal;
    p->prev_ground_material = p->ground_material;
    vcUpdateAirflow(p);
    vcUpdateShadowSizeAndVis(p);
    vcUpdatePatchTimers(p);
}

void vcUserDataDtor(void* user_data) {
    VcWork* p = user_data;
    vcRunInterruptCallbacks(p);
    vcFreeSlot(p);
    vcLeaveFormation(p);
    vcFreeCollisionHandle(p);
    vcFreeEfGroups(p);
    vcRemoveHitlagShakeJObj(&p->hitlag_shake_jobj);
    HSD_GObjFree(p->shadow_gobj);
    vcRemoveBumpSkidJObjs(p);
    vcRemoveArrowJObjs(p);
    vcFreeAirflowTrail(p);
    vcFreeAudio(p);
    vcFreeColAnim(p);
    vcFreeLightUser(p);
    {
        VcKindFuncs* funcs = vcKindDescTable[p->kind];
        if (funcs->free != NULL) {
            funcs->free(p);
        }
    }
    HSD_ObjFree(&vc_joint_alloc_data, p->joints);
    HSD_ObjFree(&vc_dobj_alloc_data, p->dobjs.list);
    HSD_ObjFree(&vc_attr_alloc_data, p->attr);
    vcFreeEnvSpheres(p);
    vcGeneratorRemoveExist(vcMakeKind(p->kind, p->machine_kind),
                p->gen_index,
                p->timed_vanish);
    HSD_ObjFree(&vc_alloc_data, p);
    vcMachineNum -= 1;
}

void* stc_vcDataLookup[2][19];

void vcInitDataLookup(void) {
    s32 i;
    int j;
    for (i = 0; i < 2; i++) {
        stc_vcDataKind[i] = NULL;
        for (j = 0; j < 19; j++) {
            stc_vcDataLookup[i][j] = NULL;
        }
    }
}

void vcLoadCommon(void) {
    VcCommonData* root;
    lbLoadArchive(0, "VcCommon.dat", &root, "vcDataCommon", 0);
    stc_vcDataCommon = root;
    stc_vcCommonParam = root->param;
    vcSoundCommon = root->sound_common;
    vcSoundKindParam = root->sound_kind_param;
    vcSoundKind = root->sound_kind;
}

void vcLoadVehicleArchive(s32 kind, s32 idx) {
    void** slot = (void**)&stc_vcDataKind[kind];
    if (*slot == NULL) {
        lbLoadArchive(0, vcDataKindArchives[kind].filename, slot, vcDataKindArchives[kind].symbol, 0);
    }
    slot = &stc_vcDataLookup[kind][idx];
    if (*slot == NULL) {
        lbLoadArchive(0, var_vcKindArchives[kind][idx].filename, slot,
                         var_vcKindArchives[kind][idx].symbol, 0);
    }
}

void vcPreloadArchive(void* p) {
    lbDvd_CreatePreloadEntry(2, p, 4, 4, 0, 1, 4, 2, 0);
}

/* the archives of the single machines, [family][kind] */
VcArchive* var_vcKindArchives[2] = { var_vcStarFiles, var_vcWheelFiles };

VcKindFuncs* vcKindDescTable[2] = { &vcStar_KindDesc, &vcWheel_KindDesc };
