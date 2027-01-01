#include "types.h"
#include "game/emwork.h"
#include "game/emupdate.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/enemy.h"
#include "game/empass.h"
#include "sysdolphin/baselib/hsdtypes.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emBront_StateTable[] = {
    { -1, { emBrontSpawn_Anim, NULL, NULL, NULL } },
    { 16, { NULL, emBrontFly_Phys, emBrontFly_Coll, emBrontFly_PostColl } },
    { 14, { emBrontWait_Anim, NULL, emBrontWait_Coll, emBrontWait_PostColl } },
    { 15, { emBrontTakeOff_Anim, emBrontTakeOff_Phys, emBrontTakeOff_Coll, emBrontTakeOff_PostColl } },
    { 17, { NULL, emBrontHover_Phys, emBrontHover_Coll, emBrontHover_PostColl } },
};

EmKindDesc emBront_KindDesc = {
    emBront_StateTable, NULL, emBront_Create, emBront_CopyAttr, emBront_ReloadParam, emBront_Free, emBrontSpawn_Enter, emBront_OnCapture, NULL, fn_emBront_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emBrontSt_StateTable[] = {
    { -1, { emBrontStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emBrontStWait_Coll, emBrontStWait_PostColl } },
    { 15, { emBrontStTakeOff_Anim, NULL, emBrontStTakeOff_Coll, NULL } },
    { 16, { NULL, emBrontStFly_Phys, emBrontStFly_Coll, emBrontStFly_PostColl } },
    { 16, { NULL, emBrontStHover_Phys, emBrontStHover_Coll, NULL } },
};

EmKindDesc emBrontSt_KindDesc = {
    emBrontSt_StateTable, NULL, emBrontSt_Create, emBrontSt_CopyAttr, emBrontSt_ReloadParam, emBrontSt_Free, emBrontStSpawn_Enter, emBrontSt_OnCapture, NULL, fn_emBrontSt_Resume,
};

void emBront_Create(EmWork* p) {
    p->yaku_release_cb = p->rail_exit_cb = p->var_superjump_end_cb = fn_emBront_Resume;
    Enemy_Hide(p->gobj);
}

void emBront_CopyAttr(EmWork* p) {
    *p->kind_work.bront = *p->data->params.bront;
}

void emBront_ReloadParam(EmWork* p) {
    *p->kind_work.bront = *p->data->params.bront;
}

void emBront_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emBront_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
}

void fn_emBront_Resume(EmWork* p) {
    switch (p->kind) {
    case EMKIND_BRONT:
        emBrontFly_Enter(p);
        break;
    case EMKIND_BRONTSTAY:
        emBrontWait_Enter(p);
        break;
    }
}

void emBrontSpawn_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    switch (p->kind) {
    case EMKIND_BRONT:
        p->ground_or_air = 0;
        break;
    case EMKIND_BRONTSTAY:
        if (!p->var_upright) {
            p->ground_or_air = 0;
            p->ground_offset = 0.1f;
            Enemy_SnapToGround(p, p->ground_offset);
        }
        break;
    }
    EventActor_Hide(p);
    EnemyPath_FollowUpdate(p, 1);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emBrontSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        switch (p->kind) {
        case EMKIND_BRONT:
            emBrontFly_Enter(p);
            break;
        case EMKIND_BRONTSTAY:
            emBrontWait_Enter(p);
            break;
        }
    }
}

void emBrontFly_Enter(EmWork* p) {
    p->ground_offset = p->attr.ground_offset;
    if (p->ground_or_air == 0) {
        p->ground_or_air = 0;
        Enemy_SnapToGround(p, p->ground_offset);
    }
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0xF, 0.0f, 6, 1.0f, 0.0f);
}

void emBrontFly_Phys(EmWork* p) {
    EnemyActor_FlyForward(p);
    EnemyActor_CombatMovement(p);
}

void emBrontFly_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emBrontFly_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void emBrontWait_Enter(EmWork* p) {
    p->coll_response = 0;
    p->pass.var_moving = 0;
    p->ground_or_air = 0;
    Enemy_ClearAccelAndVelocity(p);
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
}

void emBrontWait_Anim(EmWork* p) {
    EmBrontParams* q = p->data->params.bront;
    if (p->joints[3]->translate.y < 0.1f) {
        if ((p->ply = EnemyActor_FindDiveTarget(p, 180.0f, q->search_dist)) != -1) {
            emBrontTakeOff_Enter(p);
        }
    }
}

void emBrontWait_Coll(EmWork* p) {
    Enemy_GroundEnvColl(p, NULL);
}

void emBrontWait_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void emBrontTakeOff_Enter(EmWork* p) {
    p->ground_or_air = 1;
    Enemy_ClearAccelAndVelocity(p);
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0, 1.0f, 0.0f);
}

void emBrontTakeOff_Anim(EmWork* p) {
    if (p->local_move.y < 0.0f) {
        p->local_move.y = 0.0f;
    }
    if (EventActor_JObjCheck(p) != 0) {
        emBrontHover_Enter(p);
    }
}

void emBrontTakeOff_Phys(EmWork* p) {
    EnemyActor_FlyForward(p);
}

void emBrontTakeOff_Coll(EmWork* p) {
    Enemy_AirEnvColl(p, NULL);
}

void emBrontTakeOff_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void emBrontHover_Enter(EmWork* p) {
    p->ground_or_air = 1;
    Enemy_ClearAccelAndVelocity(p);
    Enemy_ActionStateChange(p, 0x12, 0.0f, 0, 1.0f, 0.0f);
    p->pos_initial = p->pos;
}

void emBrontHover_Phys(EmWork* p) {
    EnemyActor_FlyMovement(p);
}

void emBrontHover_Coll(EmWork* p)
{
}

void emBrontHover_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void emBrontSt_Create(EmWork* p) {
    switch (p->kind) {
    case EMKIND_BRONT_ST:
    case EMKIND_BRONT_ST2:
        Enemy_SnapToGround(p, p->attr.ground_offset);
        break;
    case EMKIND_BRONTSTAY_ST:
    case EMKIND_BRONTSTAY_ST2:
        p->ground_offset = 0.1f;
        Enemy_SnapToGround(p, p->ground_offset);
        break;
    }
    Enemy_Hide(p->gobj);
}

void emBrontSt_CopyAttr(EmWork* p) {
    *p->kind_work.brontSt = *p->data->params.brontSt;
}

void emBrontSt_ReloadParam(EmWork* p) {
    *p->kind_work.brontSt = *p->data->params.brontSt;
}

void emBrontSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emBrontSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
}

void fn_emBrontSt_Resume(EmWork* p) {
    emBrontStWait_Enter(p);
}

void emBrontStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emBrontStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case EMKIND_BRONT_ST:
        emBrontStHover_Enter(p);
        if (p->spawn_param & 4) {
            p->pos = p->pos_initial;
        }
        break;
    case EMKIND_BRONT_ST2:
        emBrontStFly_Enter(p);
        break;
    case EMKIND_BRONTSTAY_ST:
    case EMKIND_BRONTSTAY_ST2:
        emBrontStWait_Enter(p);
        break;
    }
}

void emBrontStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emBrontStWait_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emBrontStWait_PostColl(EmWork* p) {
    if ((p->ply = EnemyActor_FindNearestPlayerWithin(p, p->data->params.brontSt->search_dist)) != -1) {
        emBrontStTakeOff_Enter(p);
    }
}

void emBrontStTakeOff_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
}

void emBrontStTakeOff_Anim(EmWork* p) {
    if (p->local_move.y < 0.0f) {
        p->local_move.y = 0.0f;
    }
    if (EventActor_JObjCheck(p) != 0) {
        switch (p->kind) {
        case EMKIND_BRONT_ST:
        case EMKIND_BRONTSTAY_ST:
            emBrontStHover_Enter(p);
            break;
        case EMKIND_BRONT_ST2:
        case EMKIND_BRONTSTAY_ST2:
            emBrontStFly_Enter(p);
            break;
        }
    }
}

void emBrontStTakeOff_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
    p->pos.x += p->local_move.x;
    p->pos.y += p->local_move.y;
    p->pos.z += p->local_move.z;
}

void emBrontStFly_Enter(EmWork* p) {
    f32 s;
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0, 1.0f, 0.0f);
    Enemy_SnapToGround(p, p->attr.ground_offset);
    s = p->attr.speed;
    p->vel.x = p->dir.x * s;
    p->vel.y = p->dir.y * s;
    p->vel.z = p->dir.z * s;
}

void emBrontStFly_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emBrontStFly_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emBrontStFly_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}

void emBrontStHover_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x12, 0.0f, 0, 1.0f, 0.0f);
}

void emBrontStHover_Phys(EmWork* p) {
    p->pos.x += p->local_move.x;
    p->pos.y += p->local_move.y;
    p->pos.z += p->local_move.z;
}

void emBrontStHover_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}
