#include "types.h"
#include "game/emwork.h"
#include "game/enemy.h"
#include "game/empass.h"
#include "game/emupdate.h"
#include "sysdolphin/baselib/gobjtypes.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emBroom_StateTable[] = {
    { -1, { emBroomSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, emBroomFly_Phys, emBroomFly_Coll, NULL } },
    { 15, { fn_emBroomFall_Anim, fn_emBroomFall_Phys, fn_emBroomFall_Coll, NULL } },
    { 16, { fn_emBroomLand_Anim, fn_emBroomLand_Phys, fn_emBroomLand_Coll, NULL } },
};

EmKindDesc emBroom_KindDesc = {
    emBroom_StateTable, NULL, emBroom_Create, emBroom_CopyAttr, emBroom_ReloadParam, emBroom_Free, emBroomSpawn_Enter, emBroom_OnCapture, NULL, fn_emBroom_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emBroomSt_StateTable[] = {
    { -1, { emBroomStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emBroomStWait_Coll, NULL } },
    { 15, { NULL, emBroomStFly_Phys, emBroomStFly_Coll, emBroomStFly_PostColl } },
};

EmKindDesc emBroomSt_KindDesc = {
    emBroomSt_StateTable, NULL, emBroomSt_Create, emBroomSt_CopyAttr, emBroomSt_ReloadParam, emBroomSt_Free, emBroomStSpawn_Enter, emBroomSt_OnCapture, NULL, fn_emBroomSt_Resume,
};

void emBroom_Create(EmWork* p) {
    Enemy_CreateLinkedEnemy(p);
    p->yaku_release_cb = p->rail_exit_cb = p->var_superjump_end_cb = fn_emBroom_Resume;
    Enemy_Hide(p->gobj);
    EnemyPath_EnablePitch(p);
}

void emBroom_CopyAttr(EmWork* p) {
    *p->kind_work.broom = *p->data->params.broom;
}

void emBroom_ReloadParam(EmWork* p) {
    *p->kind_work.broom = *p->data->params.broom;
}

void emBroom_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emBroom_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
    Enemy_ReleaseLinkedEnemy(p);
}

void fn_emBroom_Resume(EmWork* p) {
    switch (p->kind) {
    case 0:
        emBroomFly_Enter(p);
        break;
    case 1:
        fn_emBroomFall_Enter(p);
        break;
    }
}

void emBroomSpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emBroomSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    Enemy_FadeIn(p->linked_enemy->user_data);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emBroomFly_Enter(p);
    }
}

void emBroomFly_Enter(EmWork* p) {
    EnemyPath_FollowUpdate(p, 0);
    p->ground_offset = p->attr.ground_offset;
    if (p->ground_or_air == 0) {
        p->ground_or_air = 0;
        Enemy_SnapToGround(p, p->ground_offset);
    }
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    EnemyPath_SetEaseSide(p, 1);
    p->kind_tail.broom.timer = 0;
    if (p->linked_enemy != NULL) {
        emVclBroom_FollowParent(p->linked_enemy->user_data);
    }
}

void emBroomFly_Phys(EmWork* p) {
    EnemyActor_FlyForward(p);
    EnemyActor_CombatMovement(p);
}

void emBroomFly_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void fn_emBroomFall_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 4.0f, 0.0f);
    p->kind_tail.broom.timer = 0;
    if (p->linked_enemy != NULL) {
        fn_emVclBroomFall_Enter(p->linked_enemy->user_data);
    }
}

void fn_emBroomFall_Anim(EmWork* p) {
    p->ground_offset = p->ground_offset - (0.05f * p->attr.ground_offset + 0.01f);
    if (p->ground_offset <= 0.1f) {
        p->ground_offset = 0.1f;
        fn_emBroomLand_Enter(p);
    }
    if (p->kind_tail.broom.timer > 300) {
        p->ground_offset = 0.1f;
        fn_emBroomLand_Enter(p);
    }
    p->kind_tail.broom.timer = p->kind_tail.broom.timer + 1;
}

void fn_emBroomFall_Phys(EmWork* p) {
    if (EnemyPath_GroundMove(p) == 0) {
        fn_emBroomLand_Enter(p);
    }
}

void fn_emBroomFall_Coll(EmWork* p) {
    Enemy_GroundEnvColl(p, NULL);
}

void fn_emBroomLand_Enter(EmWork* p) {
    Enemy_DestroyEfGroup(p);
    Enemy_DestroyStateEfGroup(p);
    Enemy_ResetAllColAnim(p);
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0, 1.0f, 0.0f);
    Enemy_ReleaseLinkedEnemy(p);
    p->kind_tail.broom.timer = 0;
    p->remove_request = 0;
}

void fn_emBroomLand_Anim(EmWork* p) {
    p->kind_tail.broom.timer = p->kind_tail.broom.timer + 1;
    if (p->remove_request) {
        Enemy_EnterRemoved(p);
    } else if (p->kind_tail.broom.timer > 300) {
        Enemy_EnterRemoved(p);
    }
}

void fn_emBroomLand_Phys(EmWork* p) {
    EnemyActor_CombatMovement(p);
}

void fn_emBroomLand_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emBroomSt_Create(EmWork* p) {
    Enemy_CreateLinkedEnemy(p);
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emBroomSt_CopyAttr(EmWork* p) {
    *p->kind_work.broomSt = *p->data->params.broomSt;
}

void emBroomSt_ReloadParam(EmWork* p) {
    *p->kind_work.broomSt = *p->data->params.broomSt;
}

void emBroomSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emBroomSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
    Enemy_ReleaseLinkedEnemy(p);
}

void fn_emBroomSt_Resume(EmWork* p) {
    emBroomStWait_Enter(p);
}

void emBroomStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emBroomStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    Enemy_FadeIn(p->linked_enemy->user_data);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case 0x18:
    case 0x19:
        emBroomStWait_Enter(p);
        break;
    case 0x30:
    case 0x31:
        emBroomStFly_Enter(p);
        break;
    }
}

void emBroomStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    if (p->linked_enemy != NULL) {
        emVclBroom_FollowParent(p->linked_enemy->user_data);
    }
}

void emBroomStWait_Coll(EmWork* p)
{
}

void emBroomStFly_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    {
        f32 s = p->attr.speed;
        p->vel.x = p->dir.x * s;
        p->vel.y = p->dir.y * s;
        p->vel.z = p->dir.z * s;
    }
    if (p->linked_enemy != NULL) {
        emVclBroom_FollowParent(p->linked_enemy->user_data);
    }
}

void emBroomStFly_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emBroomStFly_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emBroomStFly_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}
