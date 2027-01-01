#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/fog.h"
#include "game/emwork.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/flagbits.h"
#include "game/lbnet.h"
#include "game/gmglobal.h"
#include "game/enemy.h"
#include "game/emanim.h"
#include "game/empass.h"
#include "game/rider.h"
#include "game/hitcoll.h"
#include "game/clobject.h"
#include "game/grlib.h"
#include "game/grzgene.h"
#include "game/iflib.h"
#include "game/efdata.h"
#include "game/machine.h"
#include "game/emcommonstate.h"
#include "game/emcamera.h"
#include "game/lbdebug.h"

EmCommonData* emCommonData;

HSD_ObjAllocData enemy_alloc_data;
HSD_ObjAllocData enemy_parts_alloc_data;
HSD_ObjAllocData enemy_dobj_list_alloc_data;
HSD_ObjAllocData enemy_tobj_list_alloc_data;

void Enemy_Setup(void) {
    s32 i;

    HSD_ObjAllocInit(&enemy_alloc_data, 0xBC0, 4);
    HSD_ObjAllocInit(&enemy_parts_alloc_data, 0x80, 4);
    HSD_ObjAllocInit(&enemy_dobj_list_alloc_data, 0x100, 4);
    HSD_ObjAllocInit(&enemy_tobj_list_alloc_data, 0xF0, 4);
    emLoadCommon();
    Enemy_InitKindWorkPool();
    for (i = 0; i < 0x4F; i++) {
        if (emKindDescTable[i]->setup != NULL) {
            emKindDescTable[i]->setup();
        }
    }
    fn_emCameraInit();
}

Vec3 var_emZeroVec = { 0.0f, 0.0f, 0.0f };
Vec3 var_emUpVec = { 0.0f, 1.0f, 0.0f };
Vec3 var_emDownVec = { 0.0f, -1.0f, 0.0f };
Vec3 var_emFwdVec = { 0.0f, 0.0f, 1.0f };

static void Enemy_InitWork(HSD_GObj* gobj, EmSpawnDesc* d) {
    EmWork* o;
    s32 t;
    EmAttr* info;
    f32 a;

    o = gobj->user_data;
    t = d->spawn_param;
    o->kind = d->kind;
    o->gobj = gobj;
    if (o->kind >= EMKIND_VCL_BROOM && o->kind < EMKIND_YAKU_GORDO) {
        o->parent = (HSD_GObj*)t;
        t = 0;
    } else {
        o->parent = NULL;
    }
    o->data = emGetKindData(o->kind);
    Enemy_InitParam(o);
    if (o->kind < EMKIND_BROOM_ST) {
        o->var_upright = t;
        o->wander_timer = -((t >> 1) & 1);
    } else {
        o->var_upright = 0;
        o->wander_timer = -1.0f;
    }
    if ((s32)lbNetIsLinked() != 0) {
        o->human_num_scale = emCommonData->human_num_scale[0];
    } else {
        switch (gmGetHumanPlayerNum()) {
        case 1:
            o->human_num_scale = emCommonData->human_num_scale[0];
            break;
        case 2:
            o->human_num_scale = emCommonData->human_num_scale[1];
            break;
        case 3:
        default:
            o->human_num_scale = emCommonData->human_num_scale[2];
            break;
        }
    }
    o->spawn_scale = d->scale;
    o->base_scale = o->data->attr->base_scale;
    o->global_scale = emCommonData->global_scale;
    o->scale = o->global_scale * (o->base_scale * (o->human_num_scale * o->spawn_scale));
    o->coll_scale = o->spawn_scale;
    o->x38 = 0xE;
    o->states_common = emCommon_StateTable;
    o->states_kind = emKindDescTable[o->kind]->states;
    o->prev_pos = d->pos;
    o->pos = o->prev_pos;
    o->pos_initial = o->pos;
    o->movement_speed = o->attr.speed;
    o->speed_max = o->attr.speed_max;
    o->speed_min = o->attr.speed;
    o->speed_accel = o->attr.speed_accel;
    o->idle_wander_speed = 1.0f;
    o->dir_initial = d->dir;
    o->up_initial = d->up;
    Enemy_SetOrientation(o, &d->dir, &d->up);
    o->ground_or_air = d->ground_or_air;
    o->spawn_slot = d->spawn_slot;
    o->spawn_tag = d->spawn_tag;
    o->spawn_index = d->spawn_index;
    o->lifetime = (o->spawn_index == -1) ? -1 : d->lifetime;
    o->spawn_param = t;
    o->tilt_face = -1;
    o->ground_face = -1;
    o->x988 = -1;
    o->ground_offset = o->attr.ground_offset;
    memset(o->aim, 0, 0x38);
    o->rider_gobj = 0;
    o->inhale_ply = -1;
    o->inhaled_slot = -1;
    o->knockback_source_kind = -1;
    o->var_frame_damage = 0;
    o->cone_state = 0;
    o->prev_cone_state = 0;
    memset(&o->rail_id, 0, 0x60);
    o->rail_id = -1;
    o->super_jump_anim = -1;
    o->effect_key = 0;
    Enemy_UpdateGravity(o);
    o->spawn_gravity_dir = o->gravity_dir;
    o->env_sphere = 0;
    o->visible = 1;
    o->shadow_placed = 1;
    o->death_effect = o->attr.death_effect;
    o->death_sfx = o->attr.death_sfx;
    o->var_avoid_kind = 0;
    o->hold_scale = 1.0f;
    o->b01 = 1;
    o->x984 = 0xFFFF0000;
    o->in_view = 1;
    o->draw_switch.model = 1;
    o->colanim.lobj = NULL;
    o->fade_frames = 1;
    if (-1.0f != d->bound_radius) {
        o->bound_center = d->bound_center;
        o->bound_radius = d->bound_radius;
    } else {
        o->bound_center = var_emZeroVec;
        o->bound_radius = -1.0f;
    }
    o->no_lock_on = 0;
    o->hidden = 1;
    info = o->data->attr;
    switch (info->motion_mode) {
    case 1:
        o->move_step = 6.283185307179586 / (3.141592653589793 * (info->fly_radius + info->fly_radius) / info->fly_speed);
        if (HSD_Randi(2) == 0) {
            a = o->move_step;
        } else {
            a = -o->move_step;
        }
        o->move_step = a;
        break;
    case 2:
        o->move_step = info->fly_speed;
        break;
    default:
        o->move_step = 0.0f;
        break;
    }
    o->move_dir = d->dir;
    o->course_pos = d->course_pos;
}

void Enemy_LoadModel(EmWork* p) {
    HSD_JObj* j;
    p->joint_desc = p->data->model->joint;
    j = HSD_JObjLoadJoint(p->joint_desc);
    GObj_AddObject(p->gobj, HSD_GObj_JObjKind, j);
}

void EnemyPath_Init(EmWork* p) {
    EmPass* q = &p->pass;
    memset(q, 0, sizeof(EmPass));
    if (Enemy_UsesPath(p) != 0 && -1.0f == p->bound_radius) {
        q->new_dir = 1;
        q->dir = q->new_dir;
        EnemyPath_FindNearestSpline(p);
        q->prev_spline_idx = q->spline_idx;
        q->pitch_up = p->up;
        if (p->kind < EMKIND_VCL_BROOM) {
            EnemyPath_Attach(p, 1);
            EnemyPath_ChooseDir(p);
            EnemyPath_InitPos(p);
        }
    }
}

HSD_GObj* Enemy_Create(EmSpawnDesc* desc) {
    HSD_GObj* g = NULL;
    EmWork* p;
    if (desc->kind > -1 && desc->kind < EMKIND_NUM) {
        g = GObj_Create(0x15, 0xC, 0);
        GObj_SetupGXLink(g, Enemy_GX, 9, 1);
        p = HSD_ObjAlloc(&enemy_alloc_data);
        memset(p, 0, 0xBC0);
        GObj_InitUserData(g, 0x15, (void (*)(void*))Enemy_UserDataDtor, p);
        Enemy_AllocKindWork(p);
        Enemy_InitWork(g, desc);
        EnemyPath_Init(p);
        Enemy_InitParam(p);
        Enemy_LoadModel(p);
        Enemy_AllocModelLists(p);
        Enemy_CacheParts(p);
        Enemy_InitDisplayGroups(p);
        Enemy_AllocEfGroups(p);
        if (emKindDescTable[p->kind]->create != NULL) {
            emKindDescTable[p->kind]->create(p);
        }
        Enemy_InitHurtData(p);
        Enemy_AllocEnvSphere(p);
        Enemy_InitEnvSphere(p);
        Enemy_InitAudio(p);
        HSD_GObj_SetupProc(g, Enemy_ClearDamageThink, 0);
        HSD_GObj_SetupProc(g, Enemy_AnimThink, 1);
        HSD_GObj_SetupProc(g, Enemy_PhysicsThink, 4);
        HSD_GObj_SetupProc(g, Enemy_EnvColl, 5);
        HSD_GObj_SetupProc(g, Enemy_PostColl, 6);
        HSD_GObj_SetupProc(g, Enemy_TriggerThink, 7);
        HSD_GObj_SetupProc(g, fn_Enemy_AttackThink, 8);
        HSD_GObj_SetupProc(g, Enemy_UpdateHitColl, 9);
        HSD_GObj_SetupProc(g, Enemy_DmgApply, 0xA);
        HSD_GObj_SetupProc(g, Enemy_CullThink, 0x15);
        p->coll_scale = p->spawn_scale;
        p->frame_rate = 1.0f;
        p->coll_desc_dirty = 0;
        p->render_disabled = 0;
        p->rider_gobj = 0;
        p->inhale_ply = -1;
        p->inhaled = 0;
        memset(p->aim, 0, 0x38);
        p->frame = 0.0f;
        p->frame_ofs = 0.0f;
        p->frame_rate = 1.0f;
        p->script_signals.word = 0;
        p->script_timer = 0.0f;
        EventActor_SharedUpdate(p);
        Enemy_ReloadParam(p);
        Enemy_ClearAccelAndVelocity(p);
        clobject_ResetHandle(p->coll, NULL, p->coll_scale, 2, NULL);
        Enemy_InitTrigger(p);
        Enemy_ResetScript(p);
        Enemy_ResetAllColAnim(p);
        if (p->kind < EMKIND_VCL_BROOM && Enemy_IsStKind(p) == 0 && grZGeneIsChainMode() == 0) {
            Game_CreateEnemyAbility(g);
        }
        Enemy_UpdateAudioEmitter(p);
        Enemy_CreateSimpleShadowGObj(p);
        if (emKindDescTable[p->kind]->postcreate != NULL) {
            emKindDescTable[p->kind]->postcreate(p);
        }
    }
    return g;
}

inline void* Enemy_GetUserData(HSD_GObj* gobj) {
    return gobj->user_data;
}

/* a linked enemy is destroyed first: the compiler inlines the recursion five levels deep */
void EventActor_Destroy(HSD_GObj* g) {
    EmWork* em = Enemy_GetUserData(g);
    if (em == NULL) {
        OSReport("===== Not Found Enemy_Struct!! =====\n");
        __assert("enemy.c", 0x27A, "0");
    }
    if (em->linked_enemy != NULL) {
        EventActor_Destroy(em->linked_enemy);
        em->linked_enemy = NULL;
    }
    if (em->kind < EMKIND_VCL_BROOM && Enemy_IsStKind(em) == 0 && grZGeneIsChainMode() == 0) {
        Game_DestroyEnemyAbility(g);
    }
    Enemy_DestroyEfGroup(em);
    Enemy_DestroyStateEfGroup(em);
    HSD_GObjFree(g);
}

void Enemy_SetAnim(EmWork* p, s32 id, f32 frame, f32 rate) {
    s32 i;
    p->anim = id;
    i = p->anim;
    if (i != -1) {
        p->anim_row = &p->data->anims[i];
        Enemy_BindJobjAnimation(p, frame, rate);
        Enemy_AnimJoints(p);
    }
}

void Enemy_SetAnimAndScript(EmWork* p, s32 id, f32 a, f32 b) {
    s32 i;
    EventActor_SharedUpdate(p);
    p->anim = id;
    i = p->anim;
    if (i != -1) {
        p->anim_row = &p->data->anims[i];
        Enemy_BindJobjAnimation(p, a, b);
        Enemy_AnimJoints(p);
        Enemy_SetFrameCommandStream(p, p->anim_row->cmds);
        Enemy_RunFrameCommands(p);
    }
}

void Enemy_ActionStateChange(EmWork* p, s32 state, f32 frame, s32 flags, f32 rate, f32 blend) {
    Vec3 saved;
    u32 keep;
    EmStateDesc* st;
    s32 old;
    EmKindAnim* sub;

    switch ((p->kind)) {
    case 0xE:
    case 0x26:
    case 0x3E:
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x4B:
    case 0x4C:
    case 0x4D:
    case 0x4E:
        p->no_lock_on = 1;
        break;
    }
    (p->state) = state;
    if (!(flags & 0x40)) {
        Enemy_DestroyEfGroup(p);
        Enemy_DestroyStateEfGroup(p);
    }
    keep = flags & 8;
    if (keep) {
        saved = (p->root_offset);
    }
    if (!(flags & 4)) {
        Enemy_ResetJointAim(p);
    }
    EventActor_SharedUpdate(p);
    clobject_DisableAllHitSlots(p->coll);
    if (p->coll_desc_dirty) {
        Enemy_RefreshCollisionSegments(p);
    }
    if (!(flags & 0x20)) {
        HitObject* o = p->coll;
        if (o->base_state != 0) {
            o->base_state = 0;
        }
        clobject_ResetSegmentsState(p->coll);
    }
    if (state < 0xE) {
        st = &p->states_common[state];
    } else {
        st = &p->states_kind[state - 0xE];
    }
    if (!(flags & 1)) {
        old = (p->anim);
        (p->anim) = st->anim;
        if ((p->anim) != -1) {
            p->anim_row = &p->data->anims[p->anim];
            if (old != (p->anim) || !(flags & 2)) {
                Enemy_BindJobjAnimation(p, frame, rate);
            }
            Enemy_AnimJoints(p);
            Enemy_SetFrameCommandStream(p, p->anim_row->cmds);
            Enemy_RunFrameCommands(p);
            sub = p->anim_row;
            if (sub != NULL && sub->joint_anim != NULL && sub->root_motion) {
                (p->local_move.x) = (p->local_move.y) = (p->local_move.z) = 0.0f;
                (p->prev_root_offset) = (p->root_offset);
            }
        } else {
            p->anim_row = NULL;
            Enemy_RemoveJobjAnim(p);
            Enemy_ResetScript(p);
        }
    }
    if (keep) {
        (p->prev_root_offset) = (p->root_offset);
        (p->local_move.x) = (p->local_move.y) = (p->local_move.z) = 0.0f;
        (p->root_offset) = saved;
    }
    p->cb.anim = st->cb.anim;
    p->cb.phys = st->cb.phys;
    p->cb.coll = st->cb.coll;
    p->cb.postcoll = st->cb.postcoll;
    p->per_type_cb = NULL;
    if (!(flags & 0x10)) {
        p->draw_cb = 0;
    }
}

void Enemy_ClearDamageThink(HSD_GObj* gobj) {
    clobject_ClearDamage(((EmWork*)gobj->user_data)->coll);
}

void Enemy_AnimThink(HSD_GObj* gobj) {
    EmWork* p = gobj->user_data;
    HurtData_TickTimers(p->coll);
    efSetCurrentGroup(p->ef_group[0]);
    Enemy_UpdateAnim(p);
    efClearCurrentGroup();
    Enemy_ColAnimThink(p);
    if (p->cb.anim != NULL) {
        p->cb.anim(p);
    }
}

void Enemy_PhysicsThink(HSD_GObj* gobj) {
    EmWork* p = gobj->user_data;
    if (p->cb.phys != NULL) {
        p->cb.phys(p);
    }
    p->vel.x = p->vel.x + p->accel.x;
    p->vel.y = p->vel.y + p->accel.y;
    p->vel.z = p->vel.z + p->accel.z;
    p->pos.x = p->pos.x + p->vel.x;
    p->pos.y = p->pos.y + p->vel.y;
    p->pos.z = p->pos.z + p->vel.z;
    if (p->kind < EMKIND_TAC) {
        if (grGetDistToBounds(&p->pos) < 0.0f) {
            EventActor_Destroy(p->gobj);
        }
    }
}

void Enemy_EnvColl(HSD_GObj* gobj) {
    EmWork* p = gobj->user_data;
    if (p->cb.coll != NULL) {
        p->cb.coll(p);
    }
}

void Enemy_PostColl(HSD_GObj* gobj) {
    EmWork* p = gobj->user_data;
    Enemy_UpdateShadowSizeAndVis(p);
    if (p->cb.postcoll != NULL) {
        p->cb.postcoll(p);
    }
    EventActor_SharedUpdate(p);
}

void Enemy_TriggerThink(HSD_GObj* gobj) {
    EmWork* p = gobj->user_data;
    if (p->per_type_cb != NULL) {
        p->per_type_cb(p);
    }
    clobject_Update(p->coll, NULL, p->coll_scale, 2, NULL);
    Enemy_UpdateTrigger(p);
    Enemy_UpdateAudioEmitter(p);
    if (p->kind < EMKIND_TAC && p->var_upright) {
        p->up = var_emUpVec;
    }
}

void fn_Enemy_AttackThink(HSD_GObj* gobj)
{
}

void Enemy_UpdateHitColl(HSD_GObj* gobj) {
    EmWork* p = gobj->user_data;
    if ((f32)p->damage < (f32)p->attr.hp_threshold &&
        p->alpha >= 1.0f) {
        s32 st = p->kind;
        if (st >= 0x4B || st < 0x48) {
        if (p->cone_state == 1 || grZGeneIsMicUsed() != 0 || grZGeneIsBombBlasting() != 0 ||
            p->kind >= EMKIND_TAC) {
            HitColl_Init(p->coll);
            Enemy_CheckRiderCollision(p);
            Enemy_CheckMachineCollision(p);
            Enemy_CheckProjectileCollision(p);
            Enemy_CheckEventActorCollision(p);
            Enemy_CheckStageHazardColl(p);
            HitColl_ActOnCollision(p->coll);
            Enemy_ResolveDamage(p);
        }
        }
    }
}

void Enemy_DmgApply(HSD_GObj* gobj) {
    HitDamage* hit;
    EmWork* p = gobj->user_data;
    f32 b;
    switch (p->kind) {
    case 0x48:
    case 0x49:
    case 0x4A:
        break;
    default:
        { HitObject* q = p->coll;
        f32 a = q->damage.amount;
        hit = &q->damage;
        b = q->damage.taken;
        if (a) {
            if (b < 1.0f) {
                b = 2.0f;
            }
            Enemy_AddDamage(p, b);
            Enemy_StartAttackerAccelBonus(p, p->attacker_ply);
            if (p->damage_cb != NULL) {
                p->damage_cb(p, hit);
            } else {
                EnemyKnockback_Default(p, hit);
            }
        } else if (b) {
            Enemy_AddDamage(p, b);
        }
        }
        break;
    }
    p->var_frame_damage = 0;
}

void Enemy_CullThink(HSD_GObj* gobj) {
    EmWork* p;
    s32 kill = 0;
    s32 st;
    p = gobj->user_data;
    p->ground_probed = 0;
    if (p->kind < EMKIND_TAC) {
        p->prev_cone_state = p->cone_state;
        if (p->cone_state == 2) {
            p->out_of_cone_frames++;
        } else {
            p->out_of_cone_frames = 0;
        }
        st = p->kind;
        if ((st > -1 && st < 0x48) || st == 0x4B) {
            switch (p->state) {
            case 0xA:
            case 0xD:
                break;
            default:
                if (p->cone_state == 2 && grZGeneIsPosClearOfCheckers(&p->pos, 200.0f) != 0) {
                    if (p->lifetime < 0) {
                        kill = 1;
                    }
                    p->lifetime--;
                }
                break;
            }
        }
        if (p->off_course) {
            kill = 1;
        }
        if (kill != 0) {
            EventActor_Destroy(gobj);
            return;
        }
        p->cone_state = 0;
        p->prev_pos = p->pos;
        p->in_cone = (Enemy_IsOutsideView(p) == 0);
        if (p->cone_state != 1) {
            s32 v = 2;
            if (p->in_cone) {
                v = 1;
            }
            p->cone_state = v;
        }
    } else {
        p->damage = 0;
        p->in_cone = 1;
        p->prev_cone_state = p->cone_state = 1;
        p->out_of_cone_frames = 0;
        p->prev_pos = p->pos;
    }
}

HSD_ObjAllocData enemy_kind_work_alloc_data; 
void Enemy_UserDataDtor(EmWork* p) {
    Enemy_FreeExtraJObj(p);
    Enemy_FreeCollisionHandle(p);
    p->no_lock_on = 1;
    Enemy_RunCallbacks(p);
    Enemy_FreeEfGroups(p);
    Enemy_FreeAudio(p);
    Enemy_FreeShadow(p);
    if (emKindDescTable[p->kind]->free != NULL) {
        emKindDescTable[p->kind]->free(p);
    }
    Enemy_FreeEnvSphere(p);
    Enemy_FreeColAnim(p);
    Enemy_RestoreWork(p);
    JObj_SetupMatrixAll(p->gobj->hsd_obj);
    HSD_ObjFree(&enemy_parts_alloc_data, p->joints);
    HSD_ObjFree(&enemy_dobj_list_alloc_data, p->dobjs.list);
    HSD_ObjFree(&enemy_tobj_list_alloc_data, p->tobjs);
    HSD_ObjFree(&enemy_kind_work_alloc_data, p->kind_work.raw);
    HSD_ObjFree(&enemy_alloc_data, p);
}

void Enemy_CreateLinkedEnemy(EmWork* p) {
    EmSpawnDesc d;
    s32 kind;
    EmWork* q;
    if (p->linked_enemy == NULL) {
        kind = -1;
        switch (p->kind) {
        case 0x0:
        case 0x1:
        case 0x18:
        case 0x19:
        case 0x30:
        case 0x31:
            kind = 0x48;
            break;
        case 0x5:
        case 0x1D:
        case 0x35:
            kind = 0x49;
            break;
        case 0x16:
        case 0x2E:
        case 0x46:
            kind = 0x4A;
            break;
        }
        if (kind != -1) {
            d.kind = kind;
            d.pos = p->pos;
            d.dir = var_emFwdVec;
            d.up = var_emUpVec;
            d.scale = p->spawn_scale;
            d.spawn_slot = -1;
            d.spawn_tag = p->spawn_tag;
            d.spawn_index = -1;
            d.lifetime = -1;
            d.spawn_param = (s32)p->gobj;
            d.bound_radius = p->bound_radius;
            d.bound_center = p->bound_center;
            d.course_pos = p->course_pos;
            p->linked_enemy = Enemy_Create(&d);
            if (p->linked_enemy != NULL) {
                q = p->linked_enemy->user_data;
                JObj_AttachPosition(GObj_GetJObjAtIndex(p->linked_enemy, 0), GObj_GetJObjAtIndex(p->gobj, 1));
                q->parent = p->gobj;
                q->dir = p->dir;
                q->up = p->up;
            }
        }
    }
}

void Enemy_ReleaseLinkedEnemy(EmWork* s) {
    HSD_GObj* gobj = s->linked_enemy;
    EmWork* p;
    Vec3 v;
    if (gobj != NULL) {
        p = (gobj)->user_data;
        JObj_Detach(GObj_GetJObjAtIndex(gobj, 1));
        p->parent = NULL;
        v = p->vel;
        Enemy_EnterRemoved(p);
        Enemy_CreateShadow(p);
        p->vel = v;
        s->linked_enemy = NULL;
    }
}

void Enemy_CheckAndLoad(s32 id) {
    switch (id) {
    case 0x4C:
    case 0x4D:
    case 0x4E:
        if (gmCheckEventsEnabled() != 0) {
            emLoadEnemyData(id);
        }
        break;
    default:
        emLoadEnemyData(id);
        break;
    }
}

void Enemy_FlushCollMotion(EmWork* p) {
    clobject_DisableAllHitSlots(p->coll);
}

BOOL Enemy_VecIsZero(Vec3* v) {
    return 0.0f == v->x && 0.0f == v->y && 0.0f == v->z;
}

BOOL Enemy_VecEqual(Vec3* a, Vec3* b) {
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

void Enemy_GX(HSD_GObj* g, u32 pass) {
    EmWork* p = g->user_data;
    u32 inv;
    if (pass == 3) {
        if (p->kind < EMKIND_TAC) {
            p->in_view = Enemy_IsInView(g, HSD_CObjGetCurrent());
            Enemy_UpdateSimpleShadowRender(p);
        } else {
            p->in_view = 1;
            Enemy_SetShadowRender(p, 1);
        }
    } else if (p->in_view) {
        inv = 0;
        Enemy_ResolveColAnim(p, pass);
        if (pass == 0) {
            Enemy_ShowLodParts(p, Enemy_UpdateLod(g));
        }
        if (p->draw_cb != NULL) {
            p->draw_cb(p);
        }
        if (p->draw_switch.model) {
            if (p->kind == EMKIND_METEO) {
                HSD_FogSet(NULL);
                HSD_GObj_JObjCallback(g, pass);
                HSD_FogSet(fog_GetCurrent());
            } else {
                HSD_GObj_JObjCallback(g, pass);
            }
        }
        if (p->draw_switch.hit_coll) {
            if (Hit_DrawCollision(p->coll, pass) != 0) {
                inv = 1;
            }
        }
        if (p->draw_switch.inhale) {
            if (EventActor_IsInhalable(g) != 0 && Hit_DrawInhaleCapsule(&p->trigger, pass, p->coll_scale) != 0) {
                inv = 1;
            }
        }
        if (p->draw_switch.axes) {
            dbEnemyDrawLine();
            dbEnemyDrawLines();
            if (dbEnemyDrawAxes(g, pass) != 0) {
                inv = 1;
            }
        }
        if (p->draw_switch.velocity) {
            if (dbEnemyDrawVelocity(g, pass) != 0) {
                inv = 1;
            }
        }
        if (inv) {
            HSD_StateInvalidate(-1);
        }
    }
}
