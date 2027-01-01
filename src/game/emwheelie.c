#include "types.h"
#include "game/emwork.h"
#include "game/empass.h"

#define SETST2(p, n) Enemy_ActionStateChange(p, n, 0.0f, 0, 1.0f, 0.0f)

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emWheelie_StateTable[] = {
    { -1, { emWheelieSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, emWheelieRun_Phys, emWheelieRun_Coll, NULL } },
    { 15, { NULL, emWheelieFall_Phys, emWheelieFall_Coll, NULL } },
};

EmKindDesc emWheelie_KindDesc = {
    emWheelie_StateTable, NULL, emWheelie_Create, emWheelie_CopyAttr, emWheelie_ReloadParam, emWheelie_Free, emWheelieSpawn_Enter, emWheelie_OnCapture, NULL, fn_emWheelie_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emWheelieSt_StateTable[] = {
    { -1, { emWheelieStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emWheelieStWait_Coll, NULL } },
    { 15, { NULL, emWheelieStRun_Phys, emWheelieStRun_Coll, emWheelieStRun_PostColl } },
};

EmKindDesc emWheelieSt_KindDesc = {
    emWheelieSt_StateTable, NULL, emWheelieSt_Create, emWheelieSt_CopyAttr, emWheelieSt_ReloadParam, emWheelieSt_Free, emWheelieStSpawn_Enter, emWheelieSt_OnCapture, NULL, fn_emWheelieSt_Resume,
};

void emWheelie_Create(EmWork* p) {
    EmWorkFn f;
    Enemy_SnapToGround(p, p->attr.ground_offset);
    f = fn_emWheelie_Resume;
    p->var_superjump_end_cb = f;
    p->rail_exit_cb = f;
    p->yaku_release_cb = f;
    Enemy_Hide(p->gobj);
    EnemyPath_EnablePitch(p);
}

void emWheelie_CopyAttr(EmWork* p) {
    *p->kind_work.wheelie = *p->data->params.wheelie;
}

void emWheelie_ReloadParam(EmWork* p) {
    *p->kind_work.wheelie = *p->data->params.wheelie;
}

void emWheelie_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emWheelie_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emWheelie_Resume(EmWork* p) {
    if (p->ground_or_air == 0) {
        emWheelieRun_Enter(p);
    } else {
        emWheelieFall_Enter(p);
    }
}

void emWheelieSpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_Hide(p);
    SETST2(p, 0xE);
    EnemyPath_FollowUpdate(p, 0);
}

void emWheelieSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emWheelieRun_Enter(p);
    }
}

void emWheelieRun_Enter(EmWork* p) {
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_SnapToGround(p, p->attr.ground_offset);
    p->ground_or_air = 0;
    Enemy_AlignToGround(p, 5.0f, 1.0f);
    EnemyPath_FollowUpdate(p, 0);
    SETST2(p, 0xF);
}

void emWheelieRun_Phys(EmWork* p) {
    if (EnemyPath_GroundMove(p) == 0) {
        emWheelieFall_Enter(p);
    }
}

void emWheelieRun_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emWheelieFall_Enter(EmWork* p) {
    p->coll_response = 1;
    p->pass.var_moving = 1;
    p->ground_or_air = 1;
    Enemy_ActionStateChange(p, 0x10, 0.0f, 2, 1.0f, 0.0f);
}

void emWheelieFall_Phys(EmWork* p) {
    if (EnemyPath_AirMove(p) == 0) {
        p->coll_response = 1;
        p->pass.var_moving = 1;
        Enemy_SnapToGround(p, p->attr.ground_offset);
        p->ground_or_air = 0;
        Enemy_AlignToGround(p, 5.0f, 1.0f);
        EnemyPath_FollowUpdate(p, 0);
        SETST2(p, 0xF);
    }
}

void emWheelieFall_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
    if (Enemy_IsCarriedByGimmick(p) == 0 && p->ground_or_air == 0) {
        p->coll_response = 1;
        p->pass.var_moving = 1;
        Enemy_SnapToGround(p, p->attr.ground_offset);
        p->ground_or_air = 0;
        Enemy_AlignToGround(p, 5.0f, 1.0f);
        EnemyPath_FollowUpdate(p, 0);
        SETST2(p, 0xF);
    }
}

void emWheelieSt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emWheelieSt_CopyAttr(EmWork* p) {
    *p->kind_work.wheelieSt = *p->data->params.wheelieSt;
}

void emWheelieSt_ReloadParam(EmWork* p) {
    *p->kind_work.wheelieSt = *p->data->params.wheelieSt;
}

void emWheelieSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emWheelieSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emWheelieSt_Resume(EmWork* p) {
    emWheelieStWait_Enter(p);
}

void emWheelieStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 0;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xe, 0.0f, 0, 1.0f, 0.0f);
}

void emWheelieStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case 0x20:
        emWheelieStWait_Enter(p);
        break;
    case 0x38:
        emWheelieStRun_Enter(p);
        break;
    }
}

void emWheelieStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xf, 0.0f, 0, 1.0f, 0.0f);
}

void emWheelieStWait_Coll(EmWork* p)
{
}

void emWheelieStRun_Enter(EmWork* p) {
    f32 s;
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    s = p->attr.speed;
    p->vel.x = p->dir.x * s;
    p->vel.y = p->dir.y * s;
    p->vel.z = p->dir.z * s;
}

void emWheelieStRun_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emWheelieStRun_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emWheelieStRun_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}
