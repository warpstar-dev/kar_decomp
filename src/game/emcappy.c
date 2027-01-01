#include "types.h"
#include "game/emwork.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/flagbits.h"
#include "dolphin/mtxtypes.h"
#include "game/lbairride.h"
#include "game/enemy.h"
#include "game/empass.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/hsdtypes.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emCappy_StateTable[] = {
    { -1, { emCappySpawn_Anim, NULL, NULL, NULL } },
    { 14, { emCappyWait_Anim, NULL, NULL, NULL } },
    { 15, { emCappyLiftHat_Anim, NULL, NULL, NULL } },
    { 16, { NULL, NULL, NULL, NULL } },
    { 17, { emCappyLoseHat_Anim, NULL, NULL, NULL } },
};

EmKindDesc emCappy_KindDesc = {
    emCappy_StateTable, NULL, emCappy_Create, emCappy_CopyAttr, emCappy_ReloadParam, emCappy_Free, emCappySpawn_Enter, emCappy_OnCapture, NULL, fn_emCappy_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emCappySt_StateTable[] = {
    { -1, { emCappyStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emCappyStWait_Anim, NULL, fn_emCappySt_Coll, NULL } },
    { 15, { emCappyStLiftHat_Anim, NULL, fn_emCappySt_Coll, NULL } },
    { 16, { NULL, NULL, fn_emCappySt_Coll, NULL } },
    { 17, { emCappyStLoseHat_Anim, NULL, fn_emCappyStLoseHat_Coll, NULL } },
};

EmKindDesc emCappySt_KindDesc = {
    emCappySt_StateTable, NULL, emCappySt_Create, emCappySt_CopyAttr, emCappySt_ReloadParam, emCappySt_Free, emCappyStSpawn_Enter, emCappySt_OnCapture, NULL, fn_emCappySt_Resume,
};

static inline HSD_GObj* spawnHat(EmWork* p) {
    EmSpawnDesc d;
    p->kind_tail.cappy.spawned = 1;
    d.kind = EMKIND_CAPPYHAT;
    JObj_GetWorldPosition(p->joints[8], NULL, &d.pos);
    d.dir = p->dir;
    d.up = p->up;
    d.scale = p->spawn_scale;
    d.spawn_slot = -1;
    d.spawn_tag = p->spawn_tag;
    d.spawn_index = -1;
    d.lifetime = -1;
    d.ground_or_air = 1;
    d.spawn_param = 0;
    d.bound_radius = p->bound_radius;
    d.bound_center = p->bound_center;
    d.course_pos = p->course_pos;
    return Enemy_Create(&d);
}

HSD_GObj* emCappy_TakeHat(HSD_GObj* g) {
    EmWork* p = g->user_data;
    s32 flag = 0;
    HSD_GObj* r = NULL;
    s32 hit = 0;
    if (p->kind_tail.cappy.spawned == 0) {
        switch (p->state) {
        case 0xF:
            hit = 1;
            break;
        case 0x10:
            hit = 1;
            if (p->kind_tail.cappy.timer == 1) {
                flag = 1;
            }
            break;
        case 0x11:
            break;
        }
        if (hit == 1) {
            HSD_GObj* hat;
            hat = r = spawnHat(p);
            if (flag == 1) {
                ((EmWork*)hat->user_data)->vel.y = p->kind_tail.cappy.joint8_y - p->kind_tail.cappy.joint8_prev_y;
                r = g;
            }
        }
    }
    emCappy_UpdateHatVisibility(p);
    return r;
}

void emCappy_UpdateHatVisibility(EmWork* p) {
    if (p->kind_tail.cappy.spawned == 0) {
        Enemy_ShowJObj(p->joints[8]);
    } else {
        Enemy_HideJObj(p->joints[8]);
    }
}

void emCappy_OnDamage(EmWork* p, HitDamage* q) {
    EmWork* o = p->gobj->user_data;
    s32 hit = 0;
    if (o->kind_tail.cappy.spawned == 0) {
        switch (o->state) {
        case 0xF:
            break;
        case 0x10:
            if (o->kind_tail.cappy.timer == 1) {
                hit = 1;
            }
            break;
        case 0x11:
            break;
        }
        if (hit == 1) {
            spawnHat(o);
        }
    }
    emCappy_UpdateHatVisibility(o);
    emCappy_UpdateHatVisibility(p);
    EnemyKnockback_Default(p, q);
}

void emCappy_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
    p->draw_cb = emCappy_UpdateHatVisibility;
    if (p->kind_tail.cappy.spawned == 0) {
        Enemy_ShowJObj(p->joints[8]);
    } else {
        Enemy_HideJObj(p->joints[8]);
    }
}

void emCappy_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    p->var_default_damage_cb = emCappy_OnDamage;
    p->damage_cb = emCappy_OnDamage;
    Enemy_Hide(p->gobj);
}

void emCappy_CopyAttr(EmWork* p) {
    *p->kind_work.cappy = *p->data->params.cappy;
}

void emCappy_ReloadParam(EmWork* p) {
    *p->kind_work.cappy = *p->data->params.cappy;
}

void emCappy_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void fn_emCappy_Resume(EmWork* p) {
    if (p->kind_tail.cappy.spawned == 0) {
        emCappyWait_Enter(p);
    } else {
        emCappyBare_Enter(p);
    }
}

#define SETST(p, n) Enemy_ActionStateChange(p, n, 0.0f, 0, 1.0f, 0.0f)

void emCappySpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_SnapToGround(p, p->ground_offset);
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_Hide(p);
    EnemyPath_FollowUpdate(p, 1);
    p->kind_tail.cappy.spawned = 0;
    p->kind_tail.cappy.timer = 0;
    p->kind_tail.cappy.joint8_y = 0.0f;
    p->kind_tail.cappy.joint8_prev_y = 0.0f;
    SETST(p, 0xE);
}

void emCappySpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emCappyWait_Enter(p);
}

void emCappyWait_Enter(EmWork* p) {
    Enemy_SnapToGround(p, p->ground_offset);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_EnableRendering(p->gobj);
    SETST(p, 0xF);
    p->kind_tail.cappy.spawned = 0;
    p->kind_tail.cappy.timer = 0;
    emCappy_UpdateHatVisibility(p);
}

void emCappyBare_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    EventActor_EnableRendering(p->gobj);
    SETST(p, 0x11);
    p->kind_tail.cappy.spawned = 1;
    emCappy_UpdateHatVisibility(p);
}

void emCappyWait_Anim(EmWork* p) {
    EmCappyParams* t = p->data->params.cappy;
    if (p->kind_tail.cappy.timer >= t->min_wait && EventActor_JObjCheck(p) != 0) {
        if (HSD_Randi(100) < t->chance) {
            Enemy_ClearAccelAndVelocity(p);
            EventActor_EnableRendering(p->gobj);
            SETST(p, 0x10);
            p->kind_tail.cappy.spawned = 0;
            p->kind_tail.cappy.timer = 0;
            p->kind_tail.cappy.joint8_y = p->kind_tail.cappy.joint8_prev_y = p->joints[8]->translate.y;
            emCappy_UpdateHatVisibility(p);
        } else {
            p->kind_tail.cappy.timer = 0;
        }
    }
    p->kind_tail.cappy.timer++;
}

void emCappyLiftHat_Anim(EmWork* p) {
    if (p->joints[8]->translate.y < 1.5f) {
        p->kind_tail.cappy.timer = 0;
    } else {
        p->kind_tail.cappy.timer = 1;
    }
    p->kind_tail.cappy.joint8_prev_y = p->kind_tail.cappy.joint8_y;
    p->kind_tail.cappy.joint8_y = p->joints[8]->translate.y;
    if (EventActor_JObjCheck(p) != 0) {
        Enemy_SnapToGround(p, p->ground_offset);
        Enemy_ClearAccelAndVelocity(p);
        EventActor_EnableRendering(p->gobj);
        SETST(p, 0xF);
        p->kind_tail.cappy.spawned = 0;
        p->kind_tail.cappy.timer = 0;
        emCappy_UpdateHatVisibility(p);
    }
}

void emCappyLoseHat_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    EventActor_EnableRendering(p->gobj);
    SETST(p, 0x12);
    p->kind_tail.cappy.spawned = 1;
    emCappy_UpdateHatVisibility(p);
}

void emCappyLoseHat_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p) != 0) {
        Enemy_ClearAccelAndVelocity(p);
        EventActor_EnableRendering(p->gobj);
        SETST(p, 0x11);
        p->kind_tail.cappy.spawned = 1;
        emCappy_UpdateHatVisibility(p);
    }
}

void emCappySt_Create(EmWork* p) {
    EmDamageFn f;
    Enemy_SnapToGround(p, p->attr.ground_offset);
    f = emCappySt_OnDamage;
    p->var_default_damage_cb = f;
    p->damage_cb = f;
    Enemy_Hide(p->gobj);
}

void emCappySt_CopyAttr(EmWork* p) {
    *p->kind_work.cappySt = *p->data->params.cappySt;
}

void emCappySt_ReloadParam(EmWork* p) {
    *p->kind_work.cappySt = *p->data->params.cappySt;
}

void emCappySt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emCappySt_OnDamage(EmWork* p, HitDamage* damage) {
    EmSpawnDesc d;
    s32 flag = 0;
    EmWork* q = p->gobj->user_data;
    if (q->kind_tail.cappy.spawned == 0) {
        switch (q->state) {
        case 0x10:
            if (q->kind_tail.cappy.timer == 1) {
                flag = 1;
            }
            break;
        case 15:
        case 17:
        default:
            break;
        }
        if (flag == 1) {
            q->kind_tail.cappy.spawned = 1;
            d.kind = EMKIND_CAPPYHAT;
            JObj_GetWorldPosition(q->joints[8], NULL, &d.pos);
            d.dir = q->dir;
            d.up = q->up;
            d.scale = q->spawn_scale;
            d.spawn_slot = -1;
            d.spawn_tag = q->spawn_tag;
            d.spawn_index = -1;
            d.lifetime = -1;
            d.ground_or_air = 1;
            d.spawn_param = 0;
            d.bound_radius = q->bound_radius;
            d.bound_center = q->bound_center;
            d.course_pos = q->course_pos;
            Enemy_Create(&d);
        }
    }
    emCappy_UpdateHatVisibility(q);
    emCappy_UpdateHatVisibility(p);
    EnemyKnockback_Default(p, damage);
}

void emCappySt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
    p->draw_cb = emCappy_UpdateHatVisibility;
    emCappy_UpdateHatVisibility(p);
}

void fn_emCappySt_Resume(EmWork* p) {
    if (p->kind_tail.cappy.spawned == 0) {
        emCappyStWait_Enter(p);
    } else {
        emCappyStBare_Enter(p);
    }
}

void emCappyStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 0;
    EventActor_Hide(p);
    SETST(p, 0xE);
}

void emCappyStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emCappyStWait_Enter(p);
}

void emCappyStWait_Enter(EmWork* p) {
    EventActor_EnableRendering(p->gobj);
    SETST(p, 0xF);
    p->kind_tail.cappy.spawned = 0;
    p->kind_tail.cappy.timer = 0;
    emCappy_UpdateHatVisibility(p);
}

void emCappyStBare_Enter(EmWork* p) {
    SETST(p, 0x11);
    p->kind_tail.cappy.spawned = 1;
    emCappy_UpdateHatVisibility(p);
}

void emCappyStWait_Anim(EmWork* p) {
    EmCappyStParams* t = p->data->params.cappySt;
    if (p->kind_tail.cappy.timer >= t->min_wait && EventActor_JObjCheck(p) != 0) {
        if (HSD_Randi(100) < t->chance) {
            SETST(p, 0x10);
            p->kind_tail.cappy.spawned = 0;
            p->kind_tail.cappy.timer = 0;
            p->kind_tail.cappy.joint8_y = p->kind_tail.cappy.joint8_prev_y = p->joints[8]->translate.y;
            emCappy_UpdateHatVisibility(p);
        } else {
            p->kind_tail.cappy.timer = 0;
        }
    }
    p->kind_tail.cappy.timer++;
}

void emCappyStLiftHat_Anim(EmWork* p) {
    if (p->joints[8]->translate.y < 1.5f) {
        p->kind_tail.cappy.timer = 0;
    } else {
        p->kind_tail.cappy.timer = 1;
    }
    p->kind_tail.cappy.joint8_prev_y = p->kind_tail.cappy.joint8_y;
    p->kind_tail.cappy.joint8_y = p->joints[8]->translate.y;
    if (EventActor_JObjCheck(p) != 0) {
        EventActor_EnableRendering(p->gobj);
        SETST(p, 0xF);
        p->kind_tail.cappy.spawned = 0;
        p->kind_tail.cappy.timer = 0;
        emCappy_UpdateHatVisibility(p);
    }
}

void fn_emCappySt_Coll(EmWork* p)
{
}

void emCappyStLoseHat_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p) != 0) {
        SETST(p, 0x11);
        p->kind_tail.cappy.spawned = 1;
        emCappy_UpdateHatVisibility(p);
    }
}

void fn_emCappyStLoseHat_Coll(EmWork* p)
{
}
