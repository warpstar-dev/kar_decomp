#include "types.h"
#include "game/emwork.h"
#include "game/empass.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emChilly_StateTable[] = {
    { -1, { emChillySpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, emChillyMove_Phys, emChillyMove_Coll, NULL } },
    { 15, { NULL, emChillyFall_Phys, emChillyFall_Coll, NULL } },
};

EmKindDesc emChilly_KindDesc = {
    emChilly_StateTable, NULL, emChilly_Create, emChilly_CopyAttr, emChilly_ReloadParam, emChilly_Free, emChillySpawn_Enter, emChilly_OnCapture, NULL, fn_emChilly_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emChillySt_StateTable[] = {
    { -1, { emChillyStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emChillyStWait_Coll, NULL } },
    { 15, { NULL, emChillyStFlee_Phys, emChillyStFlee_Coll, emChillyStFlee_PostColl } },
};

EmKindDesc emChillySt_KindDesc = {
    emChillySt_StateTable, NULL, emChillySt_Create, emChillySt_CopyAttr, emChillySt_ReloadParam, emChillySt_Free, emChillyStSpawn_Enter, emChillySt_OnCapture, NULL, fn_emChillySt_Resume,
};

void emChilly_Create(EmWork* p) {
    EmWorkFn f;
    Enemy_SnapToGround(p, p->attr.ground_offset);
    f = fn_emChilly_Resume;
    p->var_superjump_end_cb = f;
    p->rail_exit_cb = f;
    p->yaku_release_cb = f;
    Enemy_Hide(p->gobj);
}

void emChilly_CopyAttr(EmWork* p) {
    *p->kind_work.chilly = *p->data->params.chilly;
}

void emChilly_ReloadParam(EmWork* p) {
    *p->kind_work.chilly = *p->data->params.chilly;
}

void emChilly_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emChilly_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emChilly_Resume(EmWork* p) {
    if (p->ground_or_air == 0) {
        emChillyMove_Enter(p);
    } else {
        emChillyFall_Enter(p);
    }
}

void emChillySpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emChillySpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emChillyMove_Enter(p);
    }
}

void emChillyMove_Enter(EmWork* p) {
    p->coll_response = 1;
    p->pass.var_moving = 1;
    p->ground_or_air = 0;
    Enemy_AlignToGround(p, 5.0f, 1.0f);
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    EnemyPath_SetEaseSide(p, 1);
}

void emChillyMove_Phys(EmWork* p) {
    if (EnemyPath_GroundMove(p) == 0) {
        emChillyFall_Enter(p);
    }
}

void emChillyMove_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emChillyFall_Enter(EmWork* p) {
    p->ground_or_air = 1;
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0x10, 0.0f, 2, 1.0f, 0.0f);
}

void emChillyFall_Phys(EmWork* p) {
    if (EnemyPath_AirMove(p) == 0) {
        emChillyMove_Enter(p);
    }
}

void emChillyFall_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
    if (Enemy_IsCarriedByGimmick(p) == 0 && p->ground_or_air == 0) {
        emChillyMove_Enter(p);
    }
}

void emChillySt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emChillySt_CopyAttr(EmWork* p) {
    *p->kind_work.chillySt = *p->data->params.chillySt;
}

void emChillySt_ReloadParam(EmWork* p) {
    *p->kind_work.chillySt = *p->data->params.chillySt;
}

void emChillySt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emChillySt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emChillySt_Resume(EmWork* p) {
    emChillyStWait_Enter(p);
}

void emChillyStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 0;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emChillyStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case 0x23:
        emChillyStWait_Enter(p);
        break;
    case 0x3B:
        emChillyStFlee_Enter(p);
        break;
    }
}

void emChillyStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emChillyStWait_Coll(EmWork* p)
{
}

void emChillyStFlee_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    {
        f32 s = p->attr.speed;
        p->vel.x = p->dir.x * s;
        p->vel.y = p->dir.y * s;
        p->vel.z = p->dir.z * s;
    }
}

void emChillyStFlee_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emChillyStFlee_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emChillyStFlee_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}
