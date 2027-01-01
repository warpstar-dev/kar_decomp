#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/flagbits.h"
#include "msl/string.h"
#include "game/lbairride.h"
#include "game/hitcoll.h"
#include "game/wnwork.h"
#include "game/wnlib.h"
#include "game/clobject.h"
#include "game/wneffect.h"
#include "game/lbdebug.h"
#include "game/lbarchive.h"

extern void** wnDataCommon;

HSD_ObjAllocData wnWorkPool;
HSD_ObjAllocData wnJointPool;
HSD_ObjAllocData wnGuidedPool;
HSD_ObjAllocData wnParamsPool;

void wnInitPools(void) {
    s32 i;
    void (*f)(void);
    HSD_ObjAllocInit(&wnWorkPool, 0x220, 4);
    wnClearKindDataTable();
    wnLoadCommon();
    HSD_ObjAllocInit(&wnJointPool, 0x28, 4);
    wnInitParamsPool();
    HSD_ObjAllocInit(&wnGuidedPool, 0x5C, 4);
    for (i = 0; i < 0x11; i++) {
        f = wnKindDescTable[i]->init;
        if (f != NULL) {
            f();
        }
    }
}

void wnInitRuntimeState(WnWork* p) {
    p->scale = p->scale_default;
    p->coll_desc_dirty = 0;
    p->anim_frame = 0.0f;
    p->anim_frame_ofs = 0.0f;
    p->anim_rate = 1.0f;
    p->script_signals.word = 0;
    p->script_timer = 0.0f;
    p->lifetime = p->common.lifetime;
    if (p->common.shadow_size <= 0.0f) {
        wnSetNoShadow(p);
    } else {
        wnClearNoShadow(p);
    }
    p->owner_can_hit = 0;
    p->own_weapons_can_hit = 0;
    p->team_can_hit = 0;
    p->hits_owner = 0;
    p->hits_own_weapons = 0;
    p->hits_team = 0;
    p->damage = 0.0f;
    p->var_frame_damage = 0;
    p->b80 = 0;
    p->in_hitlag = 0;
    p->owner_hitlag = 0;
    p->owner_hitlag_victim = 0;
    p->hitlag = 0;
    p->hitlag_frames = 0;
    p->hitlag_victim = 0;
    p->no_hitlag = 0;
    p->pos_delta.x = p->pos_delta.y = p->pos_delta.z = 0.0f;
    p->frame = 0;
    p->expired = 0;
    p->env_contact = 0;
    p->attached = 0;
    p->var_owner_hidden_set = 0;
    p->owner_hidden = 0;
    p->at_rest = 0;
}

HSD_GObj* wnCreate(BulletSpawn* desc) {
    HSD_GObj* gobj;
    WnWork* q;
    WnWork* p;
    WnModelDesc* t;
    WnWorkFn f;

    gobj = GObj_Create(0x17, 0xE, 0);
    GObj_SetupGXLink(gobj, wnGX, 0xB, 1);
    p = HSD_ObjAlloc(&wnWorkPool);
    GObj_InitUserData(gobj, 0x17, wnUserDataDtor, p);
    q = gobj->user_data;
    memset(q, 0, 0x220);
    q->kind = desc->kind;
    q->owner = desc->owner;
    q->owner2 = desc->owner2;
    q->uses_hitlag = desc->uses_hitlag;
    q->scale_default = desc->scale;
    q->gobj = gobj;
    q->data = wnKindData[q->kind];
    q->common_num = 0;
    q->states_kind = wnKindDescTable[q->kind]->states;
    q->pos = desc->pos;
    q->prev_pos = q->pos;
    q->spawn_vel = desc->vel;
    wnSetOrientation(q, &desc->dir_a, &desc->dir_b);
    q->coll_ground_or_air = desc->coll_ground_or_air;
    q->joint_pos = q->pos;
    q->offense = desc->offense;
    q->in_view = 1;
    q->draw_switch.model = 1;
    wnAllocParams(p);
    wnCopyAttr(p);
    t = p->data->model;
    if (t != NULL) {
        *(WnModelDesc*)&p->joint_desc = *t;
    } else {
        p->joint_desc = wnDataCommon[1];
        p->parts_num = 1;
        p->joint_idx = 0;
    }
    GObj_AddObject(p->gobj, HSD_GObj_JObjKind, HSD_JObjLoadJoint(p->joint_desc));
    wnAllocJoints(p);
    wnCollectWeaponParts(p);
    wnAllocEfGroups(p);
    wnCreateSimpleShadowGObj(p);
    wnAllocEnvSphere(p);
    wnInitAudio(p);
    f = wnKindDescTable[p->kind]->create;
    if (f != NULL) {
        f(p);
    }
    wnInitHurtData(p);
    HSD_GObj_SetupProc(gobj, wnThink, 0);
    HSD_GObj_SetupProc(gobj, wnAnimThink, 1);
    HSD_GObj_SetupProc(gobj, wnPhysicsThink, 4);
    HSD_GObj_SetupProc(gobj, wnEnvCollThink, 5);
    HSD_GObj_SetupProc(gobj, wnPostColl, 6);
    HSD_GObj_SetupProc(gobj, wnTriggerThink, 7);
    HSD_GObj_SetupProc(gobj, fn_8021FC70, 8);
    HSD_GObj_SetupProc(gobj, wnUpdateHitColl, 9);
    HSD_GObj_SetupProc(gobj, wnDmgApply, 0xA);
    HSD_GObj_SetupProc(gobj, wnUpdatePrevPos, 0x15);
    wnInitRuntimeState(p);
    wnUpdateModelTransform(p);
    wnReloadParam(p);
    wnClearAccelVel(p);
    wnRebuildCollShape(p);
    wnUpdateGravity(p);
    wnResetCollisionHandle(p);
    wnResetScript(p);
    wnClearAtkRec(p);
    f = wnKindDescTable[p->kind]->postcreate;
    if (f != NULL) {
        f(p);
    }
    return gobj;
}

void wnSetState(WnWork* p, s32 state, s32 flags, f32 fa, f32 fb, f32 fc) {
    WnStateDesc* e;
    HitAtkId c;

    p->state = state;
    wnUpdateModelTransform(p);
    clobject_DisableAllHitSlots(p->coll);
    if (p->coll_desc_dirty) {
        wnRefreshCollisionSegments(p);
    }
    if (!(flags & 4)) {
        if (p->coll->base_state != 0) {
            p->coll->base_state = 0;
        }
        clobject_ResetSegmentsState(p->coll);
    }
    if (!(flags & 1)) {
        wnDestroyStateEfGroup(p);
    }
    p->model_hidden = 0;
    if (state >= p->common_num) {
        e = &p->states_kind[state - p->common_num];
    } else {
        e = &p->states_common[state];
    }
    p->anim = e->anim;
    if (p->anim != -1) {
        p->anim_row = &p->data->anims[p->anim];
        wnBindJobjAnimation(p, fa, fb);
        wnAdvanceAnim(p);
        wnSetFrameCommandStream(p, p->anim_row->cmds);
        wnRunFrameCommands(p);
    } else {
        p->anim_row = NULL;
        wnRemoveJobjAnim(p);
        wnResetScript(p);
    }
    c = p->atk_rec.id;
    wnSetAttackId(p, e->atk_id);
    if (!(flags & 0x10)) {
        plRecordAttack(p->owner, &p->atk_rec.id, c);
    }
    p->cb.anim = e->cb.anim;
    p->cb.phys = e->cb.phys;
    p->cb.coll = e->cb.coll;
    p->cb.postcoll = e->cb.postcoll;
    p->think = NULL;
    p->trigger_cb = NULL;
    p->hurtbox_detect_cb = NULL;
    p->damage_cb = NULL;
    p->clash_cb = NULL;
    p->pre_hitlag_cb = 0;
    p->post_hitlag_cb = 0;
}

void wnThink(HSD_GObj* gobj) {
    WnWork* p = gobj->user_data;
    WnWorkFn f;
    p->frame++;
    wnClearAccel(p);
    clobject_ClearDamage(p->coll);
    wnUpdateHitlagTimer(p);
    f = p->think;
    if (f != NULL) {
        f(p);
    }
}

void wnAnimThink(HSD_GObj* gobj) {
    WnWork* p = gobj->user_data;
    WnWorkFn f;
    HurtData_TickTimers(p->coll);
    wnUpdateHitlag(p);
    if (!p->in_hitlag) {
        wnUpdateAnim(p);
        f = p->cb.anim;
        if (f != NULL) {
            f(p);
        }
        if (p->lifetime != 0) {
            p->lifetime--;
            if (p->lifetime == 0) {
                wnDespawn(p);
            }
        }
    }
}

void wnPhysicsThink(HSD_GObj* gobj) {
    WnWork* p = gobj->user_data;
    WnWorkFn f = p->cb.phys;
    if (f != NULL) {
        f(p);
    }
    p->vel.x = p->vel.x + p->accel.x;
    p->vel.y = p->vel.y + p->accel.y;
    p->vel.z = p->vel.z + p->accel.z;
    p->pos.x = p->pos.x + p->vel.x;
    p->pos.y = p->pos.y + p->vel.y;
    p->pos.z = p->pos.z + p->vel.z;
}

void wnEnvCollThink(HSD_GObj* gobj) {
    WnWork* p = gobj->user_data;
    WnWorkFn f;
    p->env_contact = 0;
    f = p->cb.coll;
    if (f != NULL) {
        f(p);
    }
}

void wnPostColl(HSD_GObj* gobj) {
    WnWork* p = gobj->user_data;
    WnWorkFn f = p->cb.postcoll;
    if (f != NULL) {
        f(p);
    }
    wnUpdateModelTransform(p);
    JObj_GetWorldPosition(p->joints[p->joint_idx], NULL, &p->joint_pos);
}

void wnTriggerThink(HSD_GObj* gobj) {
    WnWork* p = gobj->user_data;
    WnWorkFn f = p->trigger_cb;
    if (f != NULL) {
        f(p);
    }
    if (p->pos.y < -1000.0f) {
        HSD_GObjFree(p->gobj);
    } else {
        clobject_Update(p->coll, NULL, p->scale, p->coll_ground_or_air, NULL);
        wnUpdateAudioEmitter(p);
        wnUpdateGravity(p);
    }
}

void fn_8021FC70(HSD_GObj* gobj)
{
}

void wnUpdateHitColl(HSD_GObj* gobj) {
    WnWork* p = gobj->user_data;
    HitColl_Init(p->coll);
    wnCheckRiderCollision(p);
    wnCheckMachineCollision(p);
    wnCheckProjectileCollision(p);
    wnCheckEventActorCollision(p);
    wnCheckStageHazardColl(p);
    HitColl_ActOnCollision(p->coll);
}

void wnDmgApply(HSD_GObj* gobj) {
    HitDamage* r;
    WnWork* p;
    s32 val;
    s32 flag;
    s32 a;
    s32 b;
    f32 f0;
    f32 f1;
    HitObject* q;
    HitDealt* v;
    WnHitFn f;
    WnDamageFn g;
    f32 zero = 0.0f; /* the pooled 0.0f read once: literal compares swap the fcmpu operands */

    p = gobj->user_data;
    val = 0;
    flag = 0;
    q = p->coll;
    v = &q->dealt;
    r = &q->damage;
    a = v->max_dealt;
    b = v->max_clash;
    f0 = r->amount;
    f1 = r->taken;

    if (f0 != zero) {
        wnAddDamage(p, f1);
        g = p->damage_cb;
        if (g != NULL && g(p, r) != 0) {
            HSD_GObjFree(p->gobj);
            return;
        }
        val = r->max_taken;
        flag = 1;
    } else if (b != 0) {
        f = p->clash_cb;
        if (f != NULL && f(p, v) != 0) {
            HSD_GObjFree(p->gobj);
            return;
        }
        val = b;
    } else if (a != 0) {
        f = wnKindDescTable[p->kind]->hit;
        if (f != NULL && f(p, v) != 0) {
            HSD_GObjFree(p->gobj);
            return;
        }
        val = a;
    } else if (q->detect_owner != NULL) {
        f = p->hurtbox_detect_cb;
        if (f != NULL && f(p, v) != 0) {
            HSD_GObjFree(p->gobj);
            return;
        }
    }
    if (f0 == zero && f1 != zero) {
        wnAddDamage(p, f1);
    }
    p->var_frame_damage = 0;
    if (val != 0 && p->uses_hitlag != 0) {
        wnSetHitlag(p, val, flag, 1.0f);
    }
}

void wnUpdatePrevPos(HSD_GObj* gobj) {
    WnWork* p = gobj->user_data;
    p->pos_delta.x = p->pos.x - p->prev_pos.x;
    p->pos_delta.y = p->pos.y - p->prev_pos.y;
    p->pos_delta.z = p->pos.z - p->prev_pos.z;
    p->prev_pos = p->pos;
    wnUpdateOwnerHidden(p);
    wnUpdateShadowSizeAndVis(p);
}

void wnUserDataDtor(void* user_data) {
    WnWork* p = user_data;
    WnWorkFn f;
    wnFreeCollisionHandle(p);
    wnFreeEfGroups(p);
    HSD_GObjFree(p->shadow_gobj);
    wnFreeAudio(p);
    f = wnKindDescTable[p->kind]->free;
    if (f != NULL) {
        f(p);
    }
    HSD_ObjFree(&wnJointPool, p->joints);
    HSD_ObjFree(&wnParamsPool, p->params.raw);
    wnFreeEnvSphere(p);
    HSD_ObjFree(&wnWorkPool, p);
}

void wnGX(HSD_GObj* gobj, u32 pass) {
    WnWork* p = gobj->user_data;
    u32 dirty;

    if (pass == 3) {
        wnIsInView(p, HSD_CObjGetCurrent());
        wnUpdateSimpleShadowRender(p);
    } else if (p->in_view) {
        dirty = 0;
        if (p->draw_switch.model && !p->model_hidden && !p->owner_hidden) {
            HSD_GObj_JObjCallback(gobj, pass);
        }
        if (p->draw_switch.hit_coll && Hit_DrawCollision(p->coll, pass) != 0) {
            dirty = 1;
        }
        if (p->draw_switch.axes && dbWeaponDrawAxes(gobj, pass) != 0) {
            dirty = 1;
        }
        if (p->draw_switch.velocity && dbWeaponDrawVelocity(gobj, pass) != 0) {
            dirty = 1;
        }
        if (dirty) {
            HSD_StateInvalidate(-1);
        }
    }
}

void wnClearKindDataTable(void) {
    int i;
    for (i = 0; i < 0x11; i++) {
        wnKindData[i] = NULL;
    }
}

void* wnCommonParam;
void** wnDataCommon;

WnKindDesc* wnKindDescTable[17] = {
    &wnSpitSmall_KindDesc,
    &wnSpitLarge_KindDesc,
    &wnFireBullet_KindDesc,
    &wnFire_KindDesc,
    &wnBomb_KindDesc,
    &wnPlasmaShot_KindDesc,
    &wnPlasmaShot_KindDesc,
    &wnPlasmaShot3_KindDesc,
    &wnPlasmaShot3_KindDesc,
    &wnPlasmaShot4_KindDesc,
    &wnPlasmaShot5_KindDesc,
    &var_wnSpitAbility_KindDesc,
    &wnNeedle_KindDesc,
    &wnIce_KindDesc,
    &wnCracker_KindDesc,
    &wnTimeBomb_KindDesc,
    &wnGordo_KindDesc,
};

void wnLoadCommon(void) {
    lbLoadArchive(0, "WnCommon.dat", &wnDataCommon, "wnDataCommon", 0);
    wnCommonParam = *wnDataCommon;
}

WnData* wnKindData[18];

/* the weapon data per kind (wnwork.h: WnWork.data = wnKindData[kind]) */

/* registers each entry's data for its kind unless the kind already has data */
void wnRegisterKindData(T_802201E0* t) {
    s32 i;
    T_802201E0_e* e;
    for (i = 0; i < t->n; i++) {
        e = &t->e[i];
        if (wnKindData[e->kind] == NULL) {
            wnKindData[e->kind] = e->data;
        }
    }
}
