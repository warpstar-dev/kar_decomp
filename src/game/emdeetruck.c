#include "types.h"
#include "game/flagbits.h"
#include "game/emwork.h"
#include "game/enemy.h"
#include "game/empass.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/random.h"

#define SETB(p, n) Enemy_ActionStateChange(p, n, 0.0f, 0, 1.0f, 0.0f)

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emDeeTruck_StateTable[] = {
    { -1, { emDeeTruckSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emDeeTruckDrive_Anim, emDeeTruckDrive_Phys, emDeeTruckDrive_Coll, NULL } },
    { 19, { NULL, emDeeTruckFall_Phys, emDeeTruckFall_Coll, NULL } },
    { 15, { fn_emDeeTruckAction_Anim, emDeeTruckDrive_Phys, emDeeTruckDrive_Coll, NULL } },
    { 16, { fn_emDeeTruckAction_Anim, emDeeTruckDrive_Phys, emDeeTruckDrive_Coll, NULL } },
    { 17, { emDeeTruckLand_Anim, emDeeTruckLand_Phys, emDeeTruckLand_Coll, NULL } },
    { 18, { emDeeTruckLand_Anim, emDeeTruckLand_Phys, emDeeTruckLand_Coll, NULL } },
};

EmKindDesc emDeeTruck_KindDesc = {
    emDeeTruck_StateTable, NULL, emDeeTruck_Create, emDeeTruck_CopyAttr, emDeeTruck_ReloadParam, emDeeTruck_Free, emDeeTruckSpawn_Enter, emDeeTruck_OnCapture, NULL, fn_emDeeTruck_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emDeeTruckSt_StateTable[] = {
    { -1, { emDeeTruckStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emDeeTruckStWait_Coll, NULL } },
    { 15, { NULL, emDeeTruckStFlee_Phys, emDeeTruckStFlee_Coll, emDeeTruckStFlee_PostColl } },
};

EmKindDesc emDeeTruckSt_KindDesc = {
    emDeeTruckSt_StateTable, NULL, emDeeTruckSt_Create, emDeeTruckSt_CopyAttr, emDeeTruckSt_ReloadParam, emDeeTruckSt_Free, emDeeTruckStSpawn_Enter, emDeeTruckSt_OnCapture, NULL, fn_emDeeTruckSt_Resume,
};

void emDeeTruck_Create(EmWork* p) {
    Enemy_CreateLinkedEnemy(p);
    Enemy_SnapToGround(p, p->attr.ground_offset);
    p->yaku_release_cb = p->rail_exit_cb = p->var_superjump_end_cb = fn_emDeeTruck_Resume;
    Enemy_Hide(p->gobj);
}

void emDeeTruck_CopyAttr(EmWork* p) {
    *p->kind_work.deeTruck = *p->data->params.deeTruck;
}

void emDeeTruck_ReloadParam(EmWork* p) {
    *p->kind_work.deeTruck = *p->data->params.deeTruck;
}

void emDeeTruck_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emDeeTruck_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
    Enemy_ReleaseLinkedEnemy(p);
}

void fn_emDeeTruck_Resume(EmWork* p) {
    if (p->ground_or_air == 0) {
        emDeeTruckDrive_Enter(p);
    } else {
        emDeeTruckFall_Enter(p);
    }
}

void emDeeTruckSpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_Hide(p);
    SETB(p, 0xE);
    EnemyPath_FollowUpdate(p, 0);
}

void emDeeTruckSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    Enemy_FadeIn(p->linked_enemy->user_data);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emDeeTruckDrive_Enter(p);
    }
}

static inline void enterDrive(EmWork* p) {
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_SnapToGround(p, p->attr.ground_offset);
    p->ground_or_air = 0;
    Enemy_AlignToGround(p, 5.0f, 1.0f);
    EnemyPath_FollowUpdate(p, 0);
    SETB(p, 0xF);
    if (p->linked_enemy != NULL) {
        emVclDeeTruck_FollowParent(p->linked_enemy->user_data);
    }
}

void emDeeTruckDrive_Enter(EmWork* p) {
    enterDrive(p);
}

void emDeeTruckDrive_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p) != 0) {
        switch (HSD_Randi(12)) {
        case 3:
            SETB(p, 0x11);
            if (p->linked_enemy != NULL) {
                fn_emVclDeeTruckAction_Enter(p->linked_enemy->user_data);
            }
            break;
        case 7:
            SETB(p, 0x12);
            if (p->linked_enemy != NULL) {
                fn_emVclDeeTruckAction_Enter(p->linked_enemy->user_data);
            }
            break;
        }
    }
}

void fn_emDeeTruckAction_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p) != 0) {
        enterDrive(p);
    }
}

void emDeeTruckDrive_Phys(EmWork* p) {
    if (EnemyPath_GroundMove(p) == 0) {
        emDeeTruckFall_Enter(p);
    }
}

void emDeeTruckDrive_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emDeeTruckFall_Enter(EmWork* p) {
    p->ground_or_air = 1;
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0x10, 0.0f, 2, 1.0f, 0.0f);
    if (p->linked_enemy != NULL) {
        emVclDeeTruck_FollowParent(p->linked_enemy->user_data);
    }
    p->kind_tail.deetruck.air_frames = 0;
}

void emDeeTruckFall_Phys(EmWork* p) {
    EmDeeTruckParams* params = p->data->params.deeTruck;
    p->kind_tail.deetruck.air_frames++;
    if (EnemyPath_AirMove(p) == 0) {
        if (p->kind_tail.deetruck.air_frames < params->min_air_frames) {
            enterDrive(p);
        } else if (HSD_Randi(2) == 0) {
            emDeeTruckLand_Enter(p);
        } else {
            emDeeTruckLandAlt_Enter(p);
        }
    }
}

void emDeeTruckFall_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
    if (Enemy_IsCarriedByGimmick(p) == 0 && p->ground_or_air == 0) {
        if (p->kind_tail.deetruck.air_frames < p->data->params.deeTruck->min_air_frames) {
            enterDrive(p);
        } else if (HSD_Randi(2) == 0) {
            emDeeTruckLand_Enter(p);
        } else {
            emDeeTruckLandAlt_Enter(p);
        }
    }
}

void emDeeTruckLand_Enter(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    p->ground_or_air = 0;
    Enemy_AlignToGround(p, 5.0f, 1.0f);
    SETB(p, 0x13);
    if (p->linked_enemy != NULL) {
        emVclDeeTruckLand_Enter(p->linked_enemy->user_data);
    }
}

void emDeeTruckLandAlt_Enter(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    p->ground_or_air = 0;
    Enemy_AlignToGround(p, 5.0f, 1.0f);
    SETB(p, 0x14);
    if (p->linked_enemy != NULL) {
        emVclDeeTruckLandAlt_Enter(p->linked_enemy->user_data);
    }
}

void emDeeTruckLand_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p) != 0) {
        enterDrive(p);
    }
}

void emDeeTruckLand_Phys(EmWork* p) {
    if (EnemyPath_GroundMove(p) == 0) {
        p->ground_or_air = 1;
        p->coll_response = 1;
        p->pass.var_moving = 1;
        Enemy_ActionStateChange(p, 0x10, 0.0f, 2, 1.0f, 0.0f);
        if (p->linked_enemy != NULL) {
            emVclDeeTruck_FollowParent(p->linked_enemy->user_data);
        }
        p->kind_tail.deetruck.air_frames = 0;
    }
}

void emDeeTruckLand_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emDeeTruckSt_Create(EmWork* p) {
    Enemy_CreateLinkedEnemy(p);
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emDeeTruckSt_CopyAttr(EmWork* p) {
    *p->kind_work.deeTruckSt = *p->data->params.deeTruckSt;
}

void emDeeTruckSt_ReloadParam(EmWork* p) {
    *p->kind_work.deeTruckSt = *p->data->params.deeTruckSt;
}

void emDeeTruckSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emDeeTruckSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
    Enemy_ReleaseLinkedEnemy(p);
}

void fn_emDeeTruckSt_Resume(EmWork* p) {
    emDeeTruckStWait_Enter(p);
}

void emDeeTruckStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 0;
    EventActor_Hide(p);
    SETB(p, 0xE);
}

void emDeeTruckStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    Enemy_FadeIn(p->linked_enemy->user_data);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case 0x2E:
        emDeeTruckStWait_Enter(p);
        break;
    case 0x46:
        emDeeTruckStFlee_Enter(p);
        break;
    }
}

void emDeeTruckStWait_Enter(EmWork* p) {
    SETB(p, 0xF);
    if (p->linked_enemy != NULL) {
        emVclDeeTruck_FollowParent(p->linked_enemy->user_data);
    }
}

void emDeeTruckStWait_Coll(EmWork* p)
{
}

void emDeeTruckStFlee_Enter(EmWork* p) {
    f32 s;
    SETB(p, 0x10);
    s = p->attr.speed;
    p->vel.x = p->dir.x * s;
    p->vel.y = p->dir.y * s;
    p->vel.z = p->dir.z * s;
    if (p->linked_enemy != NULL) {
        emVclDeeTruck_FollowParent(p->linked_enemy->user_data);
    }
}

void emDeeTruckStFlee_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emDeeTruckStFlee_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emDeeTruckStFlee_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}
