#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/string.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/gmglobal.h"
#include "game/rdwork.h"
#include "game/rddata.h"
#include "game/hitcoll.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"
#include "game/cpdata.h"
#include "game/plclearcheckerlib.h"
#include "game/clobject.h"
#include "game/mpcoll.h"
#include "game/rider.h"
#include "game/cpwork.h"
#include "game/gmmain.h"
#include "game/rdcommonstate.h"

HSD_ObjAllocData rdWorkPool;
HSD_ObjAllocData rdPartsPool;
HSD_ObjAllocData rdModelDObjPool;
HSD_ObjAllocData rdModelTObjPool;
HSD_ObjAllocData rdDObjListPool;
HSD_ObjAllocData lbl_80559F14;
HSD_ObjAllocData rdModel2JointPool;
f32 rdDPadStickStep[4];
HSD_ObjAllocData rdAttrPool;

void Rider_InitPools(void) {
    HSD_ObjAllocInit(&rdWorkPool, 0xaa0, 4);
    rdInitData();
    rdLoadCommon();
    Rider_InitDPadStickStep();
    Rider_CreateStageLight();
    HSD_ObjAllocInit(&rdPartsPool, 0x320, 4);
    HSD_ObjAllocInit(&rdModelDObjPool, 0x118, 4);
    HSD_ObjAllocInit(&rdModelTObjPool, 0x168, 4);
    HSD_ObjAllocInit(&rdDObjListPool, 0x80, 4);
    HSD_ObjAllocInit(&lbl_80559F14, 0xc8, 4);
    HSD_ObjAllocInit(&rdModel2JointPool, 0x28, 4);
    Rider_InitAttrPool();
}

static inline s32 getTeam(s32 player) { return plGetTeam(player); }
void Rider_InitData(HSD_GObj* gobj, RdDesc* src) {
    RdWork* dst = gobj->user_data;

    memset(dst, 0, 0xAA0);
    dst->kind = src->kind;
    dst->player = src->player;
    dst->controller_index = plGetControllerIndex(dst->player);
    dst->color = plGetColor(dst->player);
    dst->is_bike = src->is_bike;
    dst->machine_kind = src->machine_kind;
    dst->team = getTeam(dst->player);
    dst->default_scale = src->base_scale;
    dst->stats = src->stats;
    dst->gobj = gobj;
    dst->data = stc_rdDataLookup[dst->kind];
    dst->state_base = 0x1D;
    dst->common_states = rdCommon_StateTable;
    dst->kind_states = rdKindDescTable[dst->kind]->states;
    dst->pos = src->pos;
    dst->prev_pos = dst->pos;
    Rider_UpdateGroundedMovementVectors(dst, &src->forward, &src->up);
    Rider_SetMachineGObj(dst, NULL);
    dst->copy_kind = COPYKIND_NONE;
    dst->queued_ability_kind = -1;
    dst->powerup_kind = -1;
    dst->queued_powerup_kind = -1;
    dst->is_demo = src->is_demo;
    dst->is_boss = src->is_boss;
    dst->in_view = 1;
    Rider_ClearTempEffects(dst);
    dst->patch_drop_mode = -1;
    dst->piece_kind = -1;
    dst->draw_switch.model = 1;
}

void Rider_InitState(RdWork* p) {
    Rider_SetBoardingMachine(p, 0);
    plGetPosition(p->player, &p->pos);
    p->ability_gobj = 0;
    p->base_scale = p->default_scale;
    p->sit_offset.x = p->sit_offset.y = p->sit_offset.z = 0.0f;
    p->coll_desc_dirty = 0;
    p->b08 = 0;
    p->anim_frame = 0.0f;
    p->anim_frame_ofs = 0.0f;
    p->anim_rate = 1.0f;
    p->script_signals.word = 0;
    p->script_timer = 0.0f;
    p->disp_group_dirty = 0;
    p->tex_locked = 0;
    p->tex_dirty = 0;
    p->damage = 0;
    p->damaged = 0;
    p->damage_scale = 1.0f;
    p->in_hitlag = 0;
    p->linked_hitlag = 0;
    p->linked_hitlag_victim = 0;
    p->hitlag = 0;
    p->hitlag_frames = 0;
    p->hitlag_victim = 0;
    p->no_hitlag = 0;
    p->pos_delta.x = p->pos_delta.y = p->pos_delta.z = 0.0f;
    p->prev_pos_delta.x = p->prev_pos_delta.y = p->prev_pos_delta.z = 0.0f;
    p->spring_vel = p->spring_disp = 0.0f;
    p->ground_push.prev_push.x = p->ground_push.prev_push.y = p->ground_push.prev_push.z = 0.0f;
    p->ground_push.id = p->ground_push.prev_id = -1;
    p->conveyor_push.prev_push.x = p->conveyor_push.prev_push.y = p->conveyor_push.prev_push.z = 0.0f;
    p->conveyor_push.id = p->conveyor_push.prev_id = -1;
    p->spring_input_delay = 0;
    p->spring_overstretched = p->has_wings = 0;
    p->course_pos.id = -1;
    p->turn_blend = 0.0f;
    p->attack_effect = 0;
    p->plus_patch_timer = 20;
    p->minus_patch_timer = 20;
    p->hitlag_shake_offset.x = p->hitlag_shake_offset.y = p->hitlag_shake_offset.z = 0.0f;
    p->hitlag_shake_jobj = 0;
    p->var_idle_spark = 0;
    p->var_clear_charge_cb = 0;
    p->ko = 0;
    p->center = p->pos;
    p->var_no_marker = 0;
    p->hidden = 0;
    p->hidden_by_machine = 0;
    p->cur_ground_tri = -1;
    p->ground_material = 0x2F;
    p->bounds_dist = 3.4028235e+38f;
    p->ability_on_damage = 0;
    p->ability_on_interrupt = 0;
    p->ability_on_recover = 0;
    p->model2_dobjs.list = 0;
    p->model2_root = 0;
    p->model2_visible = 0;
    p->attack_effect_stop = 0;
    if (!p->is_demo && Rider_IsInCity() != 0) {
        p->can_get_off = 1;
    } else {
        p->can_get_off = 0;
    }
}

HSD_GObj* Rider_Create(RdDesc* desc)
{
    HSD_GObj* gobj;
    RdWork* p;

    gobj = GObj_Create(0x11, 0xA, 0);
    GObj_SetupGXLink(gobj, Rider_GX, 6, 1);
    p = HSD_ObjAlloc(&rdWorkPool);
    GObj_InitUserData(gobj, 0x11, Rider_UserDataDtor, p);
    Rider_LoadFile(desc);
    Rider_InitData(gobj, desc);
    Rider_AllocAttr(p);
    Rider_ClearAllInput(p);
    Rider_ClearMashChanged(p);
    Rider_InitParam(p);
    p->joint_desc = p->data->model->joint;
    GObj_AddObject(p->gobj, HSD_GObj_JObjKind, HSD_JObjLoadJoint(p->joint_desc));
    Rider_AllocModelLists(p);
    Rider_SetupParts(p);
    Rider_InsertSpringJObj(p);
    Rider_InitTexAnims(p);
    Rider_InitDisplayGroups(p);
    Rider_AllocSecondModelJoints(p);
    Rider_LoadAnimSkeleton(p);
    Rider_AllocEfGroups(p);
    Rider_CreateShadow(p);
    Rider_AllocCollData(p);
    Rider_InitAudio(p);
    Rider_InitColAnim(p);
    Rider_CreateLightUser(p);
    if (rdKindDescTable[p->kind]->create != NULL) {
        rdKindDescTable[p->kind]->create(p);
    }
    Rider_LoadWeapons(p);
    Rider_InitHurtData(p);
    Rider_CreateCam(p);
    HSD_GObj_SetupProc(gobj, Rider_Think, 0);
    HSD_GObj_SetupProc(gobj, Rider_AnimThink, 1);
    HSD_GObj_SetupProc(gobj, Rider_InputThink, 2);
    HSD_GObj_SetupProc(gobj, Rider_Phys, 4);
    HSD_GObj_SetupProc(gobj, Rider_EnvColl, 5);
    HSD_GObj_SetupProc(gobj, Rider_PostColl, 6);
    HSD_GObj_SetupProc(gobj, Rider_TriggerThink, 7);
    HSD_GObj_SetupProc(gobj, Rider_AttackThink, 8);
    HSD_GObj_SetupProc(gobj, Rider_UpdateHitColl, 9);
    HSD_GObj_SetupProc(gobj, Rider_DmgApply, 10);
    HSD_GObj_SetupProc(gobj, Rider_Cam, 13);
    HSD_GObj_SetupProc(gobj, Rider_CPUThink, 15);
    HSD_GObj_SetupProc(gobj, Rider_UpdatePrevPos, 21);
    Rider_InitState(p);
    Rider_ClearMashCount(p);
    Rider_ApplyModelMatrix(p);
    Rider_ReloadParam(p);
    Rider_ResetAllColAnim(p);
    Rider_SetLightUserPos(p);
    Rider_ClearInput(p);
    Rider_ClearAllVel(p);
    Rider_InitEnvSphere(p);
    Rider_SnapToGround(p);
    Rider_UpdateGravity(p);
    Rider_UpdateCoursePos(p);
    clobject_ResetHandle(p->coll, &p->center, p->base_scale, p->ground_or_air, &p->gravity_up);
    Rider_SetCamPose(p);
    if (rdKindDescTable[p->kind]->load_model != NULL) {
        rdKindDescTable[p->kind]->load_model(p);
    }
    Rider_ResetScript(p);
    Rider_InitHitTrigger(p);
    Rider_ClearAtkRec(p);
    rdWait_Enter(p);
    return gobj;
}

void Rider_ActionStateChange(RdWork* rd, s32 action, s32 anim, s32 flags, f32 frame, f32 rate, f32 blend) {
    RdStateRow* entry;
    HitAtkId old;
    s32 idx;

    rd->state = action;
    Rider_ApplyModelMatrix(rd);
    clobject_DisableAllHitSlots(rd->coll);
    if (rd->coll_desc_dirty) {
        Rider_RefreshCollisionSegments(rd);
    }
    if (!(flags & 0x10)) {
        if (rd->coll->base_state != 0) {
            Rider_SetHurtState(rd, 0);
        }
        clobject_ResetSegmentsState(rd->coll);
    }
    if (!(flags & 2) && rd->disp_group_dirty) {
        Rider_ApplyDirtyDisplayGroups(rd);
    }
    if (!(flags & 4) && rd->tex_dirty) {
        RiderKirby_ApplyModelTexture(rd);
    }
    if (!(flags & 1)) {
        Rider_DestroyStateEfGroup(rd);
    }
    if (!(flags & 0x200)) {
        Rider_ResetStateColAnim(rd);
    }
    if (!(flags & 0x20)) {
        Rider_StopAudioTrack(rd);
    }
    Rider_ResetHitTrigger(rd);
    if (!(flags & 0x40)) {
        rd->turn_blend = 0.0f;
    }
    Rider_ClearMashChanged(rd);
    rd->x470 = 0.0f;
    rd->state_frame = 0;
    rd->charging = 0;
    rd->no_hit_coll = 0;
    rd->state_hidden = 0;
    rd->show_keylever = 0;
    rd->var_untargetable = 0;
    rd->no_bump = 0;
    rd->var_state_no_marker = 0;
    rd->no_shadow = 0;
    rd->free_move = 0;
    rd->tex_locked = 0;
    rd->sleeping = 0;
    rd->unable_ability = 0;
    rd->damage_ice = 0;
    rd->damage_spin = 0;
    rd->fall_death = 0;
    rd->rebirth = 0;
    rd->free_ability_gobj = 0;
    rd->in_visual_scene = 0;
    if (rdKindDescTable[rd->kind]->on_state_change != NULL) {
        rdKindDescTable[rd->kind]->on_state_change(rd);
    }
    if (action >= rd->state_base) {
        entry = &rd->kind_states[action - rd->state_base];
    } else {
        entry = &rd->common_states[action];
    }
    if (anim != -1) {
        idx = anim;
    } else {
        idx = entry->anim;
    }
    rd->motion_id = rdKindDescTable[rd->kind]->get_motion_id(rd, idx);
    if (rd->motion_id != -1) {
        rd->motion_desc = Rider_GetMotionDesc(rd, rd->motion_id);
        Rider_StartAnim(rd, frame, rate);
        Rider_AdvanceAnim(rd);
        Rider_SetFrameCommandStream(rd, rd->motion_desc->script);
        if (frame) {
            rd->script.timer = -frame;
            if (flags & 0x100) {
                Rider_SkipScript(rd);
            } else {
                Rider_AdvanceScript(rd);
            }
        } else {
            Rider_StateColAnimThink(rd);
            Rider_RunFrameCommands(rd);
        }
        if (!rd->motion_desc->no_first_step && !rd->motion_desc->loop) {
            Rider_AdvanceAnimAndScript(rd);
        }
    } else {
        rd->motion_desc = NULL;
        Rider_RemoveJObjAnim(rd->parts[0].jobj);
        Rider_ResetScript(rd);
    }
    old = rd->atk_rec.id;
    Rider_SetAttackId(rd, entry->atk_id);
    if (!(flags & 0x80)) {
        plRecordAttack(rd->gobj, &rd->atk_rec.id, old);
    }
    Rider_ClearOnFootFlags(rd);
    rd->cb.anim = entry->cb.anim;
    rd->cb.input = entry->cb.input;
    rd->cb.phys = entry->cb.phys;
    rd->cb.coll = entry->cb.coll;
    rd->cb.postcoll = entry->cb.postcoll;
    rd->cb.cam = entry->cb.cam;
    rd->think = NULL;
    rd->trigger_cb = NULL;
    rd->attack_cb = NULL;
    rd->var_late_cb = NULL;
    rd->hitlag_cb = NULL;
    rd->state_on_damage = NULL;
    rd->deal_dmg_cb = NULL;
    rd->hurtbox_detect_cb = NULL;
    rd->state_on_interrupt = NULL;
    rd->pre_hitlag_cb = NULL;
    rd->post_hitlag_cb = NULL;
}

void Rider_Think(HSD_GObj* gobj) {
    RdWork* rd = gobj->user_data;
    rd->state_frame++;
    Rider_ClearAccel(rd);
    Rider_ClearPush(rd);
    clobject_ClearDamage(rd->coll);
    Rider_UpdateHitlagTimer(rd);
    Rider_TickTempEffectTimers(rd);
    if (rd->think != NULL) {
        rd->think(rd);
    }
}

void Rider_AnimThink(HSD_GObj* gobj) {
    RdWork* rd = gobj->user_data;
    if (Rider_IsOnMachine(rd) == 0) {
        Rider_UpdateKoTimer(rd);
    }
    if (HurtData_TickIntangibility(rd->coll) != 0) {
        Rider_ResetColAnim(rd, 2);
    }
    if (HurtData_TickInvincibility(rd->coll) != 0) {
        Rider_ResetColAnim(rd, 3);
    }
    Rider_TickCandyTimer(rd);
    Rider_TickSpringDelay(rd);
    Rider_UpdateHitlag(rd);
    if (!rd->in_hitlag) {
        Rider_AdvanceAnimAndScript(rd);
        if (rd->cb.anim != NULL) {
            rd->cb.anim(rd);
        }
        if (rd->model2_root != NULL) {
            HSD_JObjAnimAll(rd->model2_root);
        }
        if (Rider_CheckUnableAbility(rd) == 0) {
            if (rdKindDescTable[rd->kind]->anim_think != NULL) {
                rdKindDescTable[rd->kind]->anim_think(rd);
            }
        } else {
            fn_Rider_UpdateCopyTimer(rd);
        }
    } else {
        Rider_UpdateHitlagShake(rd);
    }
    Rider_ColAnimThink(rd);
}

static void Rider_ConvertDPadToStick(RdWork* p, s8* sx, s8* sy)
{
    f32 a;

    if (0.0f == *sx && 0.0f == *sy) {
        {
            f32* step = rdDPadStickStep;
            RdCommonParam* cfg = stc_rdCommonParam;
            f32 decel;
            f32 dz;
            f32 max;
            f32 v;
            f32 accel;

            decel = step[2];
            max = cfg->stick_max_x;
            dz = cfg->dzx;
            accel = step[0];

            if (p->button & 3) {
                if (p->button & 1) {
                    if (p->last_button & 1) {
                        p->dpad_stickX -= accel;
                    } else {
                        p->dpad_stickX = -dz - accel;
                    }
                } else {
                    if (p->last_button & 2) {
                        p->dpad_stickX += accel;
                    } else {
                        p->dpad_stickX = dz + accel;
                    }
                }
            } else if (0.0f != (v = p->dpad_stickX)) {
                if (v < 0.0f) {
                    p->dpad_stickX = v + decel;
                    if (p->dpad_stickX >= -dz) {
                        p->dpad_stickX = 0.0f;
                    }
                } else {
                    p->dpad_stickX = v - decel;
                    if (p->dpad_stickX <= dz) {
                        p->dpad_stickX = 0.0f;
                    }
                }
            }
            v = p->dpad_stickX;
            if (v < 0.0f) {
                a = -v;
            } else {
                a = v;
            }
            if (a > dz) {
                if (v > max) {
                    p->dpad_stickX = max;
                } else if (v < -max) {
                    p->dpad_stickX = -max;
                }
                *sx = 80.0f * p->dpad_stickX;
            }
        }
        {
            f32* step = rdDPadStickStep;
            RdCommonParam* cfg = stc_rdCommonParam;
            f32 decel;
            f32 dz;
            f32 max;
            f32 v;
            f32 accel;

            decel = step[3];
            max = cfg->stick_max_y;
            dz = cfg->dzy;
            accel = step[1];

            if (p->button & 12) {
                if (p->button & 4) {
                    if (p->last_button & 4) {
                        p->dpad_stickY -= accel;
                    } else {
                        p->dpad_stickY = -dz - accel;
                    }
                } else {
                    if (p->last_button & 8) {
                        p->dpad_stickY += accel;
                    } else {
                        p->dpad_stickY = dz + accel;
                    }
                }
            } else if (0.0f != (v = p->dpad_stickY)) {
                if (v < 0.0f) {
                    p->dpad_stickY = v + decel;
                    if (p->dpad_stickY >= -dz) {
                        p->dpad_stickY = 0.0f;
                    }
                } else {
                    p->dpad_stickY = v - decel;
                    if (p->dpad_stickY <= dz) {
                        p->dpad_stickY = 0.0f;
                    }
                }
            }
            v = p->dpad_stickY;
            if (v < 0.0f) {
                a = -v;
            } else {
                a = v;
            }
            if (a > dz) {
                if (v > max) {
                    p->dpad_stickY = max;
                } else if (v < -max) {
                    p->dpad_stickY = -max;
                }
                *sy = 80.0f * p->dpad_stickY;
            }
        }
    } else {
        p->dpad_stickX = p->dpad_stickY = 0.0f;
    }
}

#define PT_fabsf(x) (((x) < 0.0f) ? -(x) : (x))

void Rider_InputThink(HSD_GObj* gobj)
{
    RdWork* p = gobj->user_data;
    f32 q;
    u8 button_a;
    u32 a, t, b, c, d;
    f32 f, g, h;
    if (!p->var_saved_input_used) {
        p->last_nml_stickX = p->saved_nml_stickX;
        p->last_nml_stickY = p->saved_nml_stickY;
        p->last_nml_subStickX = p->saved_nml_subStickX;
        p->last_nml_subStickY = p->saved_nml_subStickY;
        p->last_nml_analog = p->saved_nml_analog;
        p->last_button = p->saved_button;
        p->var_saved_input_used = 1;
    } else {
        p->last_nml_stickX = p->nml_stickX;
        p->last_nml_stickY = p->nml_stickY;
        p->last_nml_subStickX = p->nml_subStickX;
        p->last_nml_subStickY = p->nml_subStickY;
        p->last_nml_analog = p->nml_analog;
        p->last_button = p->button;
    }
    if (plGetPKind(p->player) == 1 && !p->free_move) {
        if (Rider_IsHitlagVictim(p) == 0) {
            p->stickX = Rider_GetCPUStickX(p);
            p->stickY = Rider_GetCPUStickY(p);
            p->button = Rider_GetCPUButtons(p);
        }
    } else if (gmIsReplay() == 0) {
        if (Rider_IsHitlagVictim(p) == 0) {
            p->stickX = HSD_PadCopyStatus[p->controller_index].stickX;
            p->stickY = HSD_PadCopyStatus[p->controller_index].stickY;
            p->nml_subStickX = HSD_PadCopyStatus[p->controller_index].nml_subStickX;
            p->nml_subStickY = HSD_PadCopyStatus[p->controller_index].nml_subStickY;
            q = HSD_PadCopyStatus[p->controller_index].nml_analogL;
            f = HSD_PadCopyStatus[p->controller_index].nml_analogR;
            q = q > f ? q : f;
            p->nml_analog = q;
            p->button = HSD_PadCopyStatus[p->controller_index].button;
            if (DbLevel < 3) {
                if (p->nml_analog >= stc_rdCommonParam->analog_a_threshold) {
                    p->button |= 0x100;
                }
            }
            g = (f32)p->stickX / 80.0f;
            h = (f32)p->stickY / 80.0f;
            if (g < 0.0f) f = -g; else f = g;
            if (f <= stc_rdCommonParam->dzx) p->stickX = 0;
            if (h < 0.0f) f = -h; else f = h;
            if (f <= stc_rdCommonParam->dzy) p->stickY = 0;
            if (DbLevel < 3) {
                Rider_ConvertDPadToStick(p, &p->stickX, &p->stickY);
            }
        }
        button_a = ((u32)p->button >> 8) & 1;
        cpRecordPlayerInputSample(p->player, button_a, p->stickX, p->stickY);
    } else {
        cpReadPlayerInputSample(p->player, &button_a, &p->stickX, &p->stickY);
        if (button_a != 0) {
            p->button = 0x100;
        } else {
            p->button = 0;
        }
    }
    p->nml_stickX = (f32)p->stickX / 80.0f;
    p->nml_stickY = (f32)p->stickY / 80.0f;
    a = p->button;
    b = p->last_button;
    t = b ^ a;
    c = a & t;
    d = b & t;
    if (Rider_IsHitlagVictim(p) == 0) {
        p->trigger = c;
        p->release = d;
    } else {
        p->trigger |= c;
        p->release |= d;
    }
    f = p->nml_stickX;
    q = PT_fabsf(f);
    h = stc_rdCommonParam->stick_max_x;
    if (q > h) {
        if (f < 0.0f) h = -h;
        p->nml_stickX = h;
    }
    f = p->nml_stickY;
    q = PT_fabsf(f);
    h = stc_rdCommonParam->stick_max_y;
    if (q > h) {
        if (f < 0.0f) h = -h;
        p->nml_stickY = h;
    }
    f = PT_fabsf(p->nml_subStickX);
    if (f <= stc_rdCommonParam->dzcx) p->nml_subStickX = 0.0f;
    f = PT_fabsf(p->nml_subStickY);
    if (f <= stc_rdCommonParam->dzcy) p->nml_subStickY = 0.0f;
    if (p->nml_analog <= stc_rdCommonParam->dz_analog) p->nml_analog = 0.0f;

    q = p->nml_stickX;
    f = stc_rdCommonParam->stick_tilt_x;
    if (q >= f) {
        if (p->last_nml_stickX >= f) {
            p->stick_frames_right = p->stick_frames_right + 1;
            if (p->stick_frames_right > 0xFE) p->stick_frames_right = 0xFE;
        } else {
            p->stick_frames_right = 0;
        }
    } else {
        f = -f;
        if (q <= f) {
            if (p->last_nml_stickX <= f) {
                p->stick_frames_left = p->stick_frames_left + 1;
                if (p->stick_frames_left > 0xFE) p->stick_frames_left = 0xFE;
            } else {
                p->stick_frames_left = 0;
            }
        } else {
            p->stick_frames_right = 0xFE;
            p->stick_frames_left = 0xFE;
        }
    }
    q = p->nml_stickY;
    f = stc_rdCommonParam->stick_tilt_y;
    if (q >= f) {
        if (p->last_nml_stickY >= f) {
            p->stick_frames_up = p->stick_frames_up + 1;
            if (p->stick_frames_up > 0xFE) p->stick_frames_up = 0xFE;
        } else {
            p->stick_frames_up = 0;
        }
    } else {
        f = -f;
        if (q <= f) {
            if (p->last_nml_stickY <= f) {
                p->stick_frames_down = p->stick_frames_down + 1;
                if (p->stick_frames_down > 0xFE) p->stick_frames_down = 0xFE;
            } else {
                p->stick_frames_down = 0;
            }
        } else {
            p->stick_frames_up = 0xFE;
            p->stick_frames_down = 0xFE;
        }
    }
    if (p->var_save_input) {
        p->saved_nml_stickX = p->nml_stickX;
        p->saved_nml_stickY = p->nml_stickY;
        p->saved_nml_subStickX = p->nml_subStickX;
        p->saved_nml_subStickY = p->nml_subStickY;
        p->saved_nml_analog = p->nml_analog;
        p->saved_button = p->button;
        p->var_saved_input_used = 0;
        Rider_ClearInput(p);
    }
    if (p->cb.input != NULL) {
        p->cb.input(p);
    }
    if (Rider_CheckUnableAbility(p) == 0) {
        RdWorkFn fp = rdKindDescTable[p->kind]->input;
        if (fp != NULL) {
            fp(p);
        }
    }
}

void Rider_Phys(HSD_GObj* gobj) {
    RdWork* rd = gobj->user_data;
    if (Rider_IsOnMachine(rd) == 0) {
        if (!rd->in_hitlag) {
            if (rd->cb.phys != NULL) {
                rd->cb.phys(rd);
            }
            rd->vel.x += rd->accel.x;
            rd->vel.y += rd->accel.y;
            rd->vel.z += rd->accel.z;
            rd->pos.x += rd->vel.x;
            rd->pos.y += rd->vel.y;
            rd->pos.z += rd->vel.z;
            Rider_DecayKnockbackVel(rd);
            rd->pos.x += rd->knockback_vel.x;
            rd->pos.y += rd->knockback_vel.y;
            rd->pos.z += rd->knockback_vel.z;
            rd->pos.x += rd->ground_push.push.x;
            rd->pos.y += rd->ground_push.push.y;
            rd->pos.z += rd->ground_push.push.z;
            rd->pos.x += rd->conveyor_push.push.x;
            rd->pos.y += rd->conveyor_push.push.y;
            rd->pos.z += rd->conveyor_push.push.z;
        } else {
            if (rd->hitlag_cb != NULL) {
                rd->hitlag_cb(rd);
            }
            rd->pos.x += rd->ground_push.push.x;
            rd->pos.y += rd->ground_push.push.y;
            rd->pos.z += rd->ground_push.push.z;
            rd->pos.x += rd->conveyor_push.push.x;
            rd->pos.y += rd->conveyor_push.push.y;
            rd->pos.z += rd->conveyor_push.push.z;
        }
    } else {
        if (rd->cb.phys != NULL) {
            rd->cb.phys(rd);
        }
        rd->vel.x += rd->accel.x;
        rd->vel.y += rd->accel.y;
        rd->vel.z += rd->accel.z;
        rd->pos.x += rd->vel.x;
        rd->pos.y += rd->vel.y;
        rd->pos.z += rd->vel.z;
    }
}

void Rider_EnvColl(HSD_GObj* gobj) {
    RdWork* rd = gobj->user_data;
    rd->ground_found = 0;
    if (rd->cb.coll != NULL) {
        rd->cb.coll(rd);
    }
    if (Rider_IsOnMachine(rd) == 0) {
        Rider_CheckFallDeath(rd);
    }
}

void Rider_PostColl(HSD_GObj* gobj) {
    RdWork* rd = gobj->user_data;
    if (rd->cb.postcoll != NULL) {
        rd->cb.postcoll(rd);
    }
    Rider_ApplyModelMatrix(rd);
    JObj_GetWorldPosition(rd->parts[2].jobj, NULL, &rd->center);
    Rider_UpdateGravity(rd);
}

void Rider_TriggerThink(HSD_GObj* gobj)
{
    RdWork* s = gobj->user_data;

    if (s->trigger_cb != NULL) {
        s->trigger_cb(s);
    }
    if (Rider_CheckUnableAbility(s) == 0) {
        RdKindDesc* v = rdKindDescTable[s->kind];
        if (v->trigger_cb != NULL) {
            v->trigger_cb(s);
        }
    }
    Rider_UpdateOffense(s);
    clobject_Update(s->coll, &s->center, s->base_scale, s->ground_or_air, &s->gravity_up);
    Rider_UpdateHitTriggerMotion(s);
    Rider_UpdateAudioEmitter(s);
    Rider_UpdateCoursePos(s);
    Rider_UpdateBoundsDist(s);
    Rider_UpdateLightUser(s);
    if (s->can_get_off) {
        Rider_UpdateHealZoneCamFlash(s);
        Rider_UpdateUfoCamFlash(s);
    }
}

void Rider_AttackThink(HSD_GObj* gobj) {
    RdWork* rd = gobj->user_data;
    if (rd->attack_cb != NULL) {
        rd->attack_cb(rd);
    }
    if (Rider_CheckUnableAbility(rd) == 0) {
        if (rdKindDescTable[rd->kind]->attack != NULL) {
            rdKindDescTable[rd->kind]->attack(rd);
        }
    }
}

void Rider_UpdateHitColl(HSD_GObj* gobj) {
    RdWork* p = gobj->user_data;
    if (!rdIsHitCollOff(p)) {
        if (Rider_IsOnMachine(p) == 0) {
            HitColl_Init(p->coll);
            Rider_CheckRiderCollision(p);
            Rider_CheckMachineHit(p);
            Rider_CheckProjectileHit(p);
            Rider_CheckEventCollision(p);
            Rider_CheckStageHit(p);
            Rider_CheckRiderBump(p);
            Rider_CheckMachineBump(p);
            Rider_CheckItemBump(p);
            HitColl_ActOnCollision(p->coll);
            Rider_ActOnHitCollision(p);
        } else {
            fn_Rider_UpdateHitCollOnMachine(p);
        }
    }
}

void Rider_DmgApply(HSD_GObj* gobj) {
    HitDamage* sub;
    HitDealt* dealt;
    HSD_GObj** x64;
    s32 x54;
    RdWork* p;
    s32 id;
    s32 flag;
    s32 i58;
    s32 i60;
    f32 f31;
    f32 f30;
    f32 frame;
    HitObject* info;

    p = gobj->user_data;
    id = 0;
    frame = 1.0f;
    flag = 0;
    info = p->coll;
    dealt = &info->dealt;
    sub = &info->damage;
    f31 = info->damage.amount;
    f30 = info->damage.taken;
    x54 = info->damage.kind;
    x64 = &info->detect_owner;
    i58 = info->dealt.max_dealt;
    i60 = info->dealt.max_clash;

    if (Rider_IsOnMachine(p) == 0) {
        if (f31) {
            Rider_AddDamage(p, sub, f30);
            Rider_StartGetOffDamage(p, sub);
            frame = Rider_GetHitlagScale(x54);
            flag = 1;
            id = sub->max_taken;
        }
    } else {
        if (Rider_CheckToDieOnMachine(p) != 0) {
            return;
        }
        if (Rider_ConsumeMachineDamageReact(p) != 0) {
            Rider_StartMachineDamage(p);
            f31 = 1.0f;
            flag = 1;
        }
    }
    if (!f31) {
        if (i60 != 0) {
            id = i60;
        } else if (i58 != 0) {
            if (p->deal_dmg_cb != NULL) {
                p->deal_dmg_cb(p, dealt);
            }
            id = i58;
        } else if (*x64 != NULL) {
            if (p->hurtbox_detect_cb != NULL) {
                p->hurtbox_detect_cb(p, x64);
            }
        }
        if (f30) {
            Rider_AddDamage(p, sub, f30);
        }
    }
    if (id != 0) {
        Rider_SetHitlag(p, id, flag, frame);
    }
}

void Rider_Cam(HSD_GObj* gobj) {
    RdWork* p = gobj->user_data;
    if (p->cb.cam != NULL) {
        p->cb.cam(p);
    }
    Rider_TickDropPatches(p, p->stats.a);
    Rider_StorePlayerState(p);
    plUpdateState(p->player);
}

void Rider_CPUThink(HSD_GObj* gobj) {
    RdWork* p = gobj->user_data;
    if (plGetPKind(p->player) == 1) {
        fn_cpUpdateRider(p);
    }
}

void Rider_UpdatePrevPos(HSD_GObj* gobj) {
    RdWork* p = gobj->user_data;
    p->prev_pos_delta = p->pos_delta;
    p->pos_delta.x = p->pos.x - p->prev_pos.x;
    p->pos_delta.y = p->pos.y - p->prev_pos.y;
    p->pos_delta.z = p->pos.z - p->prev_pos.z;
    p->prev_pos = p->pos;
    p->ground_push.prev_push = p->ground_push.push;
    p->ground_push.prev_id = p->ground_push.id;
    p->conveyor_push.prev_push = p->conveyor_push.push;
    p->conveyor_push.prev_id = p->conveyor_push.id;
    Rider_UpdateHiddenByMachine(p);
    if (p->var_late_cb != NULL) {
        p->var_late_cb(p);
    }
    Rider_UpdateShadowSizeAndVis(p);
    if (Rider_IsOnMachine(p) == 0) {
        Rider_UpdatePatchTimers(p);
    }
}

void Rider_UserDataDtor(void* data) {
    RdWork* a = data;
    RdKindDesc* vt;
    Rider_FreeCollisionHandle(a);
    Rider_RunCallbacks(a);
    Rider_FreeEfGroups(a);
    rdRemoveHitlagShakeJObj(&a->hitlag_shake_jobj);
    HSD_GObjFree(a->shadow_gobj);
    Rider_FreeCam(a);
    Rider_FreeAudio(a);
    vt = rdKindDescTable[a->kind];
    if (vt->free != NULL) {
        vt->free(a);
    }
    Rider_RemoveSpringJObj(a);
    Rider_FreeColAnim(a);
    Rider_FreeLightUser(a);
    HSD_ObjFree(&rdPartsPool, a->parts);
    HSD_ObjFree(&rdModelDObjPool, a->dobjs.list);
    HSD_ObjFree(&rdModelTObjPool, a->tobjs);
    HSD_ObjFree(&rdAttrPool, a->attr.data);
    HSD_ObjFree(&rdModelTObjPool, a->tobjs);
    HSD_ObjFree(&rdModel2JointPool, a->model2_joints);
    HSD_ObjFree(&rdWorkPool, a);
}
