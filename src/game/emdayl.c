#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"
#include "game/enemy.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/random.h"
#include "game/hitcoll.h"
#include "game/empass.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emDayl_StateTable[] = {
    { -1, { emDaylSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, NULL, NULL } },
    { 15, { emDaylDead_Anim, NULL, NULL, NULL } },
};

EmKindDesc emDayl_KindDesc = {
    emDayl_StateTable, NULL, emDayl_Create, emDayl_CopyAttr, emDayl_ReloadParam, emDayl_Free, emDaylSpawn_Enter, emDayl_OnCapture, NULL, fn_emDayl_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emDaylSt_StateTable[] = {
    { -1, { emDaylStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, NULL, NULL } },
    { 15, { emDaylStDead_Anim, NULL, NULL, NULL } },
};

EmKindDesc emDaylSt_KindDesc = {
    emDaylSt_StateTable, NULL, emDaylSt_Create, emDaylSt_CopyAttr, emDaylSt_ReloadParam, emDaylSt_Free, emDaylStSpawn_Enter, emDaylSt_OnCapture, NULL, fn_emDaylSt_Resume,
};

void emDayl_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    p->custom_death_callback = (u8*)emDaylDead_Enter;
    Enemy_Hide(p->gobj);
}

void emDayl_CopyAttr(EmWork* p) {
    *p->kind_work.dayl = *p->data->params.dayl;
}

void emDayl_ReloadParam(EmWork* p) {
    *p->kind_work.dayl = *p->data->params.dayl;
}

void emDayl_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emDayl_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emDayl_Resume(EmWork* p) {
    emDaylWait_Enter(p);
}

void emDaylSpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_Hide(p);
    EnemyPath_FollowUpdate(p, 6);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emDaylSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emDaylWait_Enter(p);
    }
}

void emDaylWait_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    EnemyPath_FollowUpdate(p, 6);
}

void emDaylDead_Enter(EmWork* p) {
    Vec3 pos;
    Vec3 dir;
    EmSpawnDesc d;
    EmDaylParams* prm;
    s32 n;
    s32 i;
    HSD_GObj* r;
    EmWork* q;

    Enemy_DestroyEfGroup(p);
    Enemy_DestroyStateEfGroup(p);
    Enemy_ResetAllColAnim(p);
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    HurtData_BeginIntangibility(p->coll);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_DisableRendering(p->gobj);
    Enemy_Hide(p->gobj);
    Enemy_SetVisible(p, p->joints[0], 0);
    p->kind_tail.dayl.timer = 0;
    p->remove_request = 0;
    prm = p->data->params.dayl;
    if (prm->spawn_count_rand == 0) {
        n = prm->spawn_count;
    } else {
        n = prm->spawn_count + HSD_Randi(prm->spawn_count_rand);
    }
    if (n > 0) {
        dir = p->dir;
        Enemy_GetCenter(p->gobj, &pos);
        for (i = 0; i < n; i++) {
            lbvector_RotateAboutAxis(&dir, &p->up, 6.2831855f / (f32)n);
            d.kind = EMKIND_CODAYL;
            d.pos = pos;
            d.dir = dir;
            d.up = p->up;
            d.scale = p->spawn_scale;
            d.spawn_slot = -1;
            d.spawn_tag = p->spawn_tag;
            d.spawn_index = -1;
            d.lifetime = 0x7D00;
            d.ground_or_air = 1;
            d.spawn_param = 0;
            d.bound_radius = p->bound_radius;
            d.bound_center = p->bound_center;
            d.course_pos = p->course_pos;
            r = Enemy_Create(&d);
            if (r != NULL) {
                q = r->user_data;
                q->dir = p->dir;
                q->up = p->up;
            }
        }
    }
    p->death_effect = p->death_sfx = -1;
}

void emDaylDead_Anim(EmWork* p) {
    p->kind_tail.dayl.timer++;
    if (p->kind_tail.dayl.timer > 900) {
        EventActor_Destroy(p->gobj);
    }
}

void emDaylSt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    p->custom_death_callback = (u8*)emDaylStDead_Enter;
    Enemy_Hide(p->gobj);
}

void emDaylSt_CopyAttr(EmWork* p) {
    *p->kind_work.daylSt = *p->data->params.daylSt;
}

void emDaylSt_ReloadParam(EmWork* p) {
    *p->kind_work.daylSt = *p->data->params.daylSt;
}

void emDaylSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emDaylSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emDaylSt_Resume(EmWork* p) {
    emDaylStWait_Enter(p);
}

void emDaylStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 0;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emDaylStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emDaylStWait_Enter(p);
}

void emDaylStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emDaylStDead_Enter(EmWork* p) {
    Vec3 pos;
    Vec3 dir;
    EmSpawnDesc d;
    EmDaylStParams* prm;
    s32 n;
    s32 i;
    HSD_GObj* r;
    EmWork* q;

    Enemy_DestroyEfGroup(p);
    Enemy_DestroyStateEfGroup(p);
    Enemy_ResetAllColAnim(p);
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    HurtData_BeginIntangibility(p->coll);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_DisableRendering(p->gobj);
    Enemy_Hide(p->gobj);
    Enemy_SetVisible(p, p->joints[0], 0);
    p->kind_tail.dayl.timer = 0;
    p->remove_request = 0;
    prm = p->data->params.daylSt;
    if (prm->spawn_count_rand == 0) {
        n = prm->spawn_count;
    } else {
        n = prm->spawn_count + HSD_Randi(prm->spawn_count_rand);
    }
    if (n > 0) {
        dir = p->dir;
        Enemy_GetCenter(p->gobj, &pos);
        for (i = 0; i < n; i++) {
            lbvector_RotateAboutAxis(&dir, &p->up, 6.2831855f / (f32)n);
            d.kind = EMKIND_CODAYL;
            d.pos = pos;
            d.dir = dir;
            d.up = p->up;
            d.scale = p->spawn_scale;
            d.spawn_slot = -1;
            d.spawn_tag = p->spawn_tag;
            d.spawn_index = -1;
            d.lifetime = 0x7D00;
            d.ground_or_air = 1;
            d.spawn_param = 0;
            d.bound_radius = p->bound_radius;
            d.bound_center = p->bound_center;
            d.course_pos = p->course_pos;
            r = Enemy_Create(&d);
            if (r != NULL) {
                q = r->user_data;
                q->dir = p->dir;
                q->up = p->up;
            }
        }
    }
    p->death_effect = p->death_sfx = -1;
}

void emDaylStDead_Anim(EmWork* p) {
    p->kind_tail.dayl.timer++;
    if (p->kind_tail.dayl.timer > 600) {
        EventActor_Destroy(p->gobj);
    }
}

