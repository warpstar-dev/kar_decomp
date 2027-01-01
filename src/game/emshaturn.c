#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/emwork.h"
#include "game/empass.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emShaturn_StateTable[] = {
    { -1, { emShaturnSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, emShaturnMove_Phys, emShaturnMove_Coll, emShaturnMove_PostColl } },
};

EmKindDesc emShaturn_KindDesc = {
    emShaturn_StateTable, NULL, emShaturn_Create, emShaturn_CopyAttr, emShaturn_ReloadParam, emShaturn_Free, emShaturnSpawn_Enter, emShaturn_OnCapture, NULL, fn_emShaturn_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emShaturnSt_StateTable[] = {
    { -1, { emShaturnStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emShaturnStWait_Coll, NULL } },
    { 14, { NULL, emShaturnStFlee_Phys, emShaturnStFlee_Coll, emShaturnStFlee_PostColl } },
};

EmKindDesc emShaturnSt_KindDesc = {
    emShaturnSt_StateTable, NULL, emShaturnSt_Create, emShaturnSt_CopyAttr, emShaturnSt_ReloadParam, emShaturnSt_Free, emShaturnStSpawn_Enter, emShaturnSt_OnCapture, NULL, fn_emShaturnSt_Resume,
};

void emShaturn_Create(EmWork* p) {
    EmShaturnParams* prm;
    f32 v;

    prm = p->data->params.shaturn;
    p->yaku_release_cb = p->rail_exit_cb = p->var_superjump_end_cb = fn_emShaturn_Resume;
    Enemy_Hide(p->gobj);
    if (HSD_Randi(2) != 0) {
        v = prm->side_speed;
    } else {
        v = -prm->side_speed;
    }
    p->kind_tail.shaturn.side_speed = v;
    EnemyPath_SetEaseSide(p, 1);
}

void emShaturn_CopyAttr(EmWork* p) {
    *p->kind_work.shaturn = *p->data->params.shaturn;
}

void emShaturn_ReloadParam(EmWork* p) {
    *p->kind_work.shaturn = *p->data->params.shaturn;
}

void emShaturn_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emShaturn_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emShaturn_Resume(EmWork* p) {
    emShaturnMove_Enter(p);
}

void emShaturnSpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
    EnemyPath_SetEaseSide(p, 1);
}

void emShaturnSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emShaturnMove_Enter(p);
    }
}

void emShaturnMove_Enter(EmWork* p) {
    EmShaturnParams* prm;
    f32 v;

    prm = p->data->params.shaturn;
    p->ground_offset = p->attr.ground_offset;
    if (p->ground_or_air == 0) {
        p->ground_or_air = 0;
        Enemy_AlignToGround(p, 5.0f, 1.0f);
        Enemy_SnapToGround(p, p->ground_offset);
    }
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0xF, 0.0f, 6, 1.0f, 0.0f);
    EnemyPath_SetEaseSide(p, 0);
    if (HSD_Randi(2) != 0) {
        v = prm->side_speed;
    } else {
        v = -prm->side_speed;
    }
    p->kind_tail.shaturn.side_speed = v;
}

void emShaturnMove_Phys(EmWork* p) {
    f32 v;
    v = p->kind_tail.shaturn.side_speed;
    v = p->pass.side + v;
    p->pass.side = v;
    if (p->pass.side < 0.05f) {
        p->pass.side = 0.05f;
        p->kind_tail.shaturn.side_speed *= -1.0f;
    } else if (p->pass.side > 0.95f) {
        p->pass.side = 0.95f;
        p->kind_tail.shaturn.side_speed *= -1.0f;
    }
    EnemyActor_CombatMovement(p);
}

void emShaturnMove_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emShaturnMove_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void emShaturnSt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emShaturnSt_CopyAttr(EmWork* p) {
    *p->kind_work.shaturnSt = *p->data->params.shaturnSt;
}

void emShaturnSt_ReloadParam(EmWork* p) {
    *p->kind_work.shaturnSt = *p->data->params.shaturnSt;
}

void emShaturnSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emShaturnSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emShaturnSt_Resume(EmWork* p) {
    emShaturnStWait_Enter(p);
}

void emShaturnStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 0;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emShaturnStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case 0x2C:
        emShaturnStWait_Enter(p);
        break;
    case 0x44:
        emShaturnStFlee_Enter(p);
        break;
    }
}

void emShaturnStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emShaturnStWait_Coll(EmWork* p)
{
}

void emShaturnStFlee_Enter(EmWork* p) {
    f32 s;

    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    s = p->attr.speed;
    p->vel.x = p->dir.x * s;
    p->vel.y = p->dir.y * s;
    p->vel.z = p->dir.z * s;
}

void emShaturnStFlee_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emShaturnStFlee_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emShaturnStFlee_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}

