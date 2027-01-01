#include "types.h"
#include "game/emwork.h"
#include "game/empass.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emFlappy_StateTable[] = {
    { -1, { emFlappySpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, emFlappyFly_Phys, emFlappyFly_Coll, NULL } },
};

EmKindDesc emFlappy_KindDesc = {
    emFlappy_StateTable, NULL, emFlappy_Create, emFlappy_CopyAttr, emFlappy_ReloadParam, emFlappy_Free, emFlappySpawn_Enter, emFlappy_OnCapture, NULL, fn_emFlappy_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emFlappySt_StateTable[] = {
    { -1, { emFlappyStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emFlappyStWait_Coll, NULL } },
    { 14, { NULL, emFlappyStFly_Phys, emFlappyStFly_Coll, emFlappyStFly_PostColl } },
};

EmKindDesc emFlappySt_KindDesc = {
    emFlappySt_StateTable, NULL, emFlappySt_Create, emFlappySt_CopyAttr, emFlappySt_ReloadParam, emFlappySt_Free, emFlappyStSpawn_Enter, emFlappySt_OnCapture, NULL, fn_emFlappySt_Resume,
};

void emFlappy_Create(EmWork* p) {
    EmWorkFn f;
    f = fn_emFlappy_Resume;
    p->var_superjump_end_cb = f;
    p->rail_exit_cb = f;
    p->yaku_release_cb = f;
    Enemy_Hide(p->gobj);
    EnemyPath_EnablePitch(p);
}

void emFlappy_CopyAttr(EmWork* p) {
    *p->kind_work.flappy = *p->data->params.flappy;
}

void emFlappy_ReloadParam(EmWork* p) {
    *p->kind_work.flappy = *p->data->params.flappy;
}

void emFlappy_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emFlappy_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emFlappy_Resume(EmWork* p) {
    emFlappyFly_Enter(p);
}

void emFlappySpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emFlappySpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emFlappyFly_Enter(p);
    }
}

void emFlappyFly_Enter(EmWork* p) {
    p->ground_offset = p->attr.ground_offset;
    if (p->ground_or_air == 0) {
        p->ground_or_air = 0;
        Enemy_SnapToGround(p, p->ground_offset);
    }
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0xF, 0.0f, 2, 1.0f, 0.0f);
    EnemyPath_SetEaseSide(p, 1);
}

void emFlappyFly_Phys(EmWork* p) {
    EnemyActor_CombatMovement(p);
}

void emFlappyFly_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emFlappySt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emFlappySt_CopyAttr(EmWork* p) {
    *p->kind_work.flappySt = *p->data->params.flappySt;
}

void emFlappySt_ReloadParam(EmWork* p) {
    *p->kind_work.flappySt = *p->data->params.flappySt;
}

void emFlappySt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emFlappySt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emFlappySt_Resume(EmWork* p) {
    emFlappyStWait_Enter(p);
}

void emFlappyStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emFlappyStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case 0x24:
        emFlappyStWait_Enter(p);
        break;
    case 0x3C:
        emFlappyStFly_Enter(p);
        break;
    }
}

void emFlappyStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emFlappyStWait_Coll(EmWork* p)
{
}

void emFlappyStFly_Enter(EmWork* p) {
    f32 s;
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    s = p->attr.speed;
    p->vel.x = p->dir.x * s;
    p->vel.y = p->dir.y * s;
    p->vel.z = p->dir.z * s;
}

void emFlappyStFly_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emFlappyStFly_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emFlappyStFly_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}

