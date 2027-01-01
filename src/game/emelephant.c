#include "types.h"
#include "game/emwork.h"
#include "game/emupdate.h"
#include "sysdolphin/baselib/random.h"
#include "game/empass.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emElephant_StateTable[] = {
    { -1, { emElephantSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emElephantWait_Anim, NULL, emElephantWait_Coll, emElephantWait_PostColl } },
    { 16, { emElephantWalk_Anim, emElephantWalk_Phys, emElephantWalk_Coll, emElephantWalk_PostColl } },
    { 15, { emElephantWalkStart_Anim, emElephantWalkStart_Phys, emElephantWalkStart_Coll, emElephantWalkStart_PostColl } },
    { 17, { fn_emElephantAction_Anim, fn_emElephantAction_Phys, fn_emElephantAction_Coll, fn_emElephantAction_PostColl } },
};

EmKindDesc emElephant_KindDesc = {
    emElephant_StateTable, NULL, emElephant_Create, emElephant_CopyAttr, emElephant_ReloadParam, emElephant_Free, emElephantSpawn_Enter, emElephant_OnCapture, NULL, fn_emElephant_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emElephantSt_StateTable[] = {
    { -1, { emElephantStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emElephantStWait_Anim, NULL, emElephantStWait_Coll, NULL } },
    { 15, { emElephantStWalkStart_Anim, NULL, emElephantStWalkStart_Coll, NULL } },
    { 16, { NULL, emElephantStWalk_Phys, emElephantStWalk_Coll, emElephantStWalk_PostColl } },
    { 16, { NULL, NULL, fn_emElephantStWalkInPlace_Coll, NULL } },
};

EmKindDesc emElephantSt_KindDesc = {
    emElephantSt_StateTable, NULL, emElephantSt_Create, emElephantSt_CopyAttr, emElephantSt_ReloadParam, emElephantSt_Free, emElephantStSpawn_Enter, emElephantSt_OnCapture, NULL, fn_emElephantSt_Resume,
};

void emElephant_Create(EmWork* p) {
    p->yaku_release_cb = p->rail_exit_cb = p->var_superjump_end_cb = fn_emElephant_Resume;
    Enemy_Hide(p->gobj);
}

void emElephant_CopyAttr(EmWork* p) {
    *p->kind_work.elephant = *p->data->params.elephant;
}

void emElephant_ReloadParam(EmWork* p) {
    *p->kind_work.elephant = *p->data->params.elephant;
}

void emElephant_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emElephant_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emElephant_Resume(EmWork* p) {
    switch (p->kind) {
    case 9:
        switch (p->state) {
        case 0xf:
            emElephantWait_Enter(p);
            break;
        case 0x10:
        case 0x11:
        default:
            emElephantWalk_Enter(p);
            break;
        }
        break;
    }
}

void emElephantSpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 0;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xe, 0.0f, 0, 1.0f, 0.0f);
}

void emElephantSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    EnemyPath_GroundMove(p);
    Enemy_GroundEnvColl(p, 0);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emElephantWait_Enter(p);
    }
}

void emElephantWait_Enter(EmWork* p) {
    p->ground_or_air = 0;
    Enemy_AlignToGround(p, 5.0f, 1.0f);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_EnableRendering(p->gobj);
    Enemy_ActionStateChange(p, 0xf, 0.0f, 0, 1.0f, 0.0f);
    p->ground_offset = 0.1f;
    Enemy_SnapToGround(p, p->ground_offset);
    p->movement_speed = 0.0f;
    p->speed_max = 0.0f;
    p->speed_min = 0.0f;
    p->speed_accel = 0.0f;
}

void emElephantWait_Anim(EmWork* p) {
    s32 r = EnemyActor_FindDiveTarget(p, 180.0f, p->data->params.elephant->search_dist);
    p->ply = r;
    if (r != -1) {
        emElephantWalkStart_Enter(p);
    }
}

void emElephantWait_Coll(EmWork* p) {
    Enemy_GroundEnvColl(p, NULL);
}

void emElephantWait_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

static inline void enterWalk(EmWork* p) {
    p->ground_offset = p->attr.ground_offset;
    if (p->ground_or_air == 0) {
        p->ground_or_air = 0;
        Enemy_SnapToGround(p, p->ground_offset);
    }
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.elephant.timer = 0;
}

void emElephantWalk_Enter(EmWork* p) {
    enterWalk(p);
}

void emElephantWalk_Anim(EmWork* p) {
    EmElephantParams* q = p->data->params.elephant;
    p->kind_tail.elephant.timer++;
    if (p->kind_tail.elephant.timer > q->min_wait && EventActor_JObjCheck(p) && HSD_Randi(100) < q->chance) {
        p->kind_tail.elephant.timer = 0;
        fn_emElephantAction_Enter(p);
    }
}

void emElephantWalk_Phys(EmWork* p) {
    EnemyActor_CombatMovement(p);
}

void emElephantWalk_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emElephantWalk_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void emElephantWalkStart_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0, 1.0f, 0.0f);
    Enemy_ClearAccelAndVelocity(p);
    p->movement_speed = 0.01f;
    p->vel.x = p->pass.travel_dir.x * p->movement_speed;
    p->vel.y = p->pass.travel_dir.y * p->movement_speed;
    p->vel.z = p->pass.travel_dir.z * p->movement_speed;
    p->speed_max = EnemyPath_DistToParam(p, p->attr.speed_max);
    p->speed_min = EnemyPath_DistToParam(p, p->attr.speed);
    p->speed_accel = EnemyPath_DistToParam(p, p->attr.speed_accel);
    p->coll_response = 1;
    p->pass.var_moving = 1;
}

void emElephantWalkStart_Anim(EmWork* p) {
    if (p->local_move.y < 0.0f) {
        p->local_move.y = 0.0f;
    }
    if (EventActor_JObjCheck(p)) {
        enterWalk(p);
    }
}

void emElephantWalkStart_Phys(EmWork* p) {
    EnemyActor_FlyForward(p);
    EnemyActor_CombatMovement(p);
}

void emElephantWalkStart_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emElephantWalkStart_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void fn_emElephantAction_Enter(EmWork* p) {
    p->ground_or_air = 1;
    p->ground_offset = p->attr.ground_offset;
    Enemy_SnapToGround(p, p->ground_offset);
    Enemy_ActionStateChange(p, 0x12, 0.0f, 0, 1.0f, 0.0f);
}

void fn_emElephantAction_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p)) {
        enterWalk(p);
    }
}

void fn_emElephantAction_Phys(EmWork* p) {
    EnemyActor_CombatMovement(p);
}

void fn_emElephantAction_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void fn_emElephantAction_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void emElephantSt_Create(EmWork* p) {
    p->ground_offset = 0.1f;
    Enemy_SnapToGround(p, 0.1f);
    Enemy_Hide(p->gobj);
}

void emElephantSt_CopyAttr(EmWork* p) {
    *p->kind_work.elephantSt = *p->data->params.elephantSt;
}

void emElephantSt_ReloadParam(EmWork* p) {
    *p->kind_work.elephantSt = *p->data->params.elephantSt;
}

void emElephantSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emElephantSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emElephantSt_Resume(EmWork* p) {
    emElephantStWait_Enter(p);
}

void emElephantStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xe, 0.0f, 0, 1.0f, 0.0f);
}

void emElephantStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case 0x21:
    case 0x39:
        emElephantStWait_Enter(p);
        break;
    }
}

void emElephantStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xf, 0.0f, 0, 1.0f, 0.0f);
}

void emElephantStWait_Anim(EmWork* p) {
    s32 r;
    EmElephantStParams* q = p->data->params.elephantSt;
    switch (p->kind) {
    case 0x21:
    case 0x39:
        r = EnemyActor_FindNearestPlayerWithin(p, q->search_dist);
        p->ply = r;
        if (r != -1) {
            emElephantStWalkStart_Enter(p);
        }
        break;
    }
}

void emElephantStWait_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emElephantStWalkStart_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
}

void emElephantStWalkStart_Anim(EmWork* p) {
    if (p->local_move.y < 0.0f) {
        p->local_move.y = 0.0f;
    }
    if (EventActor_JObjCheck(p)) {
        switch (p->kind) {
        case 0x21:
            fn_emElephantStWalkInPlace_Enter(p);
            break;
        case 0x39:
            emElephantStWalk_Enter(p);
            break;
        }
    }
}

void emElephantStWalkStart_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
    p->pos.x = p->pos.x + p->local_move.x;
    p->pos.y = p->pos.y + p->local_move.y;
    p->pos.z = p->pos.z + p->local_move.z;
}

void emElephantStWalk_Enter(EmWork* p) {
    f32 s;
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0, 1.0f, 0.0f);
    Enemy_SnapToGround(p, p->attr.ground_offset);
    s = p->attr.speed;
    p->vel.x = p->dir.x * s;
    p->vel.y = p->dir.y * s;
    p->vel.z = p->dir.z * s;
}

void emElephantStWalk_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emElephantStWalk_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emElephantStWalk_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}

void fn_emElephantStWalkInPlace_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x12, 0.0f, 0, 1.0f, 0.0f);
    Enemy_SnapToGround(p, p->attr.ground_offset);
}

void fn_emElephantStWalkInPlace_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
    p->pos.x = p->pos.x + p->local_move.x;
    p->pos.y = p->pos.y + p->local_move.y;
    p->pos.z = p->pos.z + p->local_move.z;
}

