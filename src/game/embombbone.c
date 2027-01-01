#include "types.h"
#include "game/emwork.h"
#include "game/empass.h"
#include "sysdolphin/baselib/random.h"
#include "game/hitcoll.h"
#include "game/enemy.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emBombbone_StateTable[] = {
    { -1, { NULL, emBombboneSpawn_Phys, NULL, NULL } },
    { 14, { NULL, emBombboneWalk_Phys, emBombboneWalk_Coll, NULL } },
    { 15, { emBombboneBomb_Anim, NULL, NULL, NULL } },
};

EmKindDesc emBombbone_KindDesc = {
    emBombbone_StateTable, NULL, emBombbone_Create, emBombbone_CopyAttr, emBombbone_ReloadParam, emBombbone_Free, emBombboneSpawn_Enter, emBombbone_OnCapture, NULL, fn_emBombbone_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emBombboneSt_StateTable[] = {
    { -1, { emBombboneStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emBombboneStWait_Coll, NULL } },
    { 14, { NULL, emBombboneStFlee_Phys, emBombboneStFlee_Coll, emBombboneStFlee_PostColl } },
    { 15, { emBombboneStBomb_Anim, NULL, NULL, NULL } },
};

EmKindDesc emBombboneSt_KindDesc = {
    emBombboneSt_StateTable, NULL, emBombboneSt_Create, emBombboneSt_CopyAttr, emBombboneSt_ReloadParam, emBombboneSt_Free, emBombboneStSpawn_Enter, emBombboneSt_OnCapture, NULL, fn_emBombboneSt_Resume,
};

void emBombbone_Create(EmWork* p) {
    p->yaku_release_cb = p->rail_exit_cb = p->var_superjump_end_cb = fn_emBombbone_Resume;
    p->custom_death_callback = (u8*)emBombboneBomb_Enter;
    Enemy_Hide(p->gobj);
    EnemyPath_EnablePitch(p);
}

void emBombbone_CopyAttr(EmWork* p) {
    *p->kind_work.bombbone = *p->data->params.bombbone;
}

void emBombbone_ReloadParam(EmWork* p) {
    *p->kind_work.bombbone = *p->data->params.bombbone;
}

void emBombbone_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emBombbone_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emBombbone_Resume(EmWork* p) {
    emBombboneWalk_Enter(p);
}

void emBombboneSpawn_Enter(EmWork* p) {
    EmBombboneParams* t = p->data->params.bombbone;
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 0;
    EventActor_Hide(p);
    if (HSD_Randi(100) < t->chance) {
        EnemyPath_FollowUpdate(p, 1);
    }
    Enemy_StopWander(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.bombbone.wander_speed_step = 1.0f / t->wander_frames;
}

void emBombboneSpawn_Phys(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emBombboneWalk_Enter(p);
    }
}

void emBombboneWalk_Enter(EmWork* p) {
    EmBombboneParams* t = p->data->params.bombbone;
    p->ground_offset = p->attr.ground_offset;
    if (p->ground_or_air == 0) {
        p->ground_or_air = 0;
        Enemy_SnapToGround(p, p->ground_offset);
    }
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0xF, 0.0f, 2, 1.0f, 0.0f);
    EnemyPath_SetEaseSide(p, 1);
    p->kind_tail.bombbone.wander_speed_step = 1.0f / t->wander_frames;
}

void emBombboneWalk_Phys(EmWork* p) {
    f32 v;
    p->idle_wander_speed += p->kind_tail.bombbone.wander_speed_step;
    if (p->idle_wander_speed >= 1.0f) {
        p->idle_wander_speed = 1.0f;
        v = p->kind_tail.bombbone.wander_speed_step;
        if (v < 0.0f) {
            v = -v;
        }
        p->kind_tail.bombbone.wander_speed_step = -v;
    } else if (p->idle_wander_speed <= 0.001f) {
        p->idle_wander_speed = 0.001f;
        v = p->kind_tail.bombbone.wander_speed_step;
        if (v < 0.0f) {
            v = -v;
        }
        p->kind_tail.bombbone.wander_speed_step = v;
    }
    EnemyActor_CombatMovement(p);
}

void emBombboneWalk_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emBombboneBomb_Enter(EmWork* p) {
    Enemy_DestroyEfGroup(p);
    Enemy_DestroyStateEfGroup(p);
    Enemy_ResetAllColAnim(p);
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    HurtData_BeginIntangibility(p->coll);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_DisableRendering(p->gobj);
    Enemy_Hide(p->gobj);
    Enemy_SetVisible(p, p->joints[0], 0);
    p->kind_tail.bombbone.timer = 0;
    p->remove_request = 0;
    p->death_effect = p->death_sfx = -1;
}

void emBombboneBomb_Anim(EmWork* p) {
    p->kind_tail.bombbone.timer++;
    if (p->remove_request) {
        EventActor_Destroy(p->gobj);
    } else if (p->kind_tail.bombbone.timer > 300) {
        EventActor_Destroy(p->gobj);
    }
}

void emBombboneSt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    p->custom_death_callback = (u8*)emBombboneStBomb_Enter;
    Enemy_Hide(p->gobj);
}

void emBombboneSt_CopyAttr(EmWork* p) {
    *p->kind_work.bombboneSt = *p->data->params.bombboneSt;
}

void emBombboneSt_ReloadParam(EmWork* p) {
    *p->kind_work.bombboneSt = *p->data->params.bombboneSt;
}

void emBombboneSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emBombboneSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
}

void fn_emBombboneSt_Resume(EmWork* p) {
    emBombboneStWait_Enter(p);
}

void emBombboneStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emBombboneStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case 0x27:
        emBombboneStWait_Enter(p);
        break;
    case 0x3F:
        emBombboneStFlee_Enter(p);
        break;
    }
}

void emBombboneStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emBombboneStWait_Coll(EmWork* p)
{
}

void emBombboneStFlee_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    {
        f32 s = p->attr.speed;
        p->vel.x = p->dir.x * s;
        p->vel.y = p->dir.y * s;
        p->vel.z = p->dir.z * s;
    }
}

void emBombboneStFlee_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emBombboneStFlee_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emBombboneStFlee_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}

void emBombboneStBomb_Enter(EmWork* p) {
    Enemy_DestroyEfGroup(p);
    Enemy_DestroyStateEfGroup(p);
    Enemy_ResetAllColAnim(p);
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0, 1.0f, 0.0f);
    HurtData_BeginIntangibility(p->coll);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_DisableRendering(p->gobj);
    Enemy_Hide(p->gobj);
    Enemy_SetVisible(p, p->joints[0], 0);
    p->kind_tail.bombbone.timer = 0;
    p->remove_request = 0;
    p->death_effect = p->death_sfx = -1;
}

void emBombboneStBomb_Anim(EmWork* p) {
    p->kind_tail.bombbone.timer++;
    if (p->remove_request) {
        EventActor_Destroy(p->gobj);
    } else if (p->kind_tail.bombbone.timer > 300) {
        EventActor_Destroy(p->gobj);
    }
}

