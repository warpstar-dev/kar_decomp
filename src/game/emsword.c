#include "types.h"
#include "game/emwork.h"
#include "game/emupdate.h"
#include "dolphin/mtxtypes.h"
#include "game/hitcoll.h"
#include "game/enemy.h"
#include "game/empass.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbairride.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emSword_StateTable[] = {
    { -1, { emSwordSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emSwordScan_Anim, emSwordScan_Phys, emSwordScan_Coll, emSword_AimAtTarget } },
    { 15, { emSwordChase_Anim, emSwordChase_Phys, emSwordChase_Coll, emSword_AimAtTarget } },
    { 16, { emSwordAttack_Anim, emSwordAttack_Phys, emSwordAttack_Coll, emSword_AimAtTarget } },
};

EmKindDesc emSword_KindDesc = {
    emSword_StateTable, NULL, emSword_Create, emSword_CopyAttr, emSword_ReloadParam, emSword_Free, emSwordSpawn_Enter, emSword_OnCapture, NULL, fn_emSword_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emSwordSt_StateTable[] = {
    { -1, { emSwordStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emSwordStWait_Coll, NULL } },
    { 14, { NULL, emSwordStFlee_Phys, emSwordStFlee_Coll, emSwordStFlee_PostColl } },
};

EmKindDesc emSwordSt_KindDesc = {
    emSwordSt_StateTable, NULL, emSwordSt_Create, emSwordSt_CopyAttr, emSwordSt_ReloadParam, emSwordSt_Free, emSwordStSpawn_Enter, emSwordSt_OnCapture, NULL, fn_emSwordSt_Resume,
};

void emSword_Create(EmWork* p) {
    Enemy_CreateLinkedEnemy(p);
    p->var_superjump_end_cb = fn_emSword_Resume;
    p->rail_exit_cb = fn_emSword_Resume;
    p->yaku_release_cb = fn_emSword_Resume;
    Enemy_Hide(p->gobj);
}

void emSword_CopyAttr(EmWork* p) {
    *p->kind_work.sword = *p->data->params.sword;
}

void emSword_ReloadParam(EmWork* p) {
    *p->kind_work.sword = *p->data->params.sword;
}

void emSword_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emSword_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
    Enemy_ReleaseLinkedEnemy(p);
}

void fn_emSword_Resume(EmWork* p) {
    if (p->kind_tail.sword.target == -1) {
        emSwordScan_Enter(p);
    } else {
        emSwordChase_Enter(p);
    }
}

void emSwordSpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_StopWander(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
    EnemyPath_FollowUpdate(p, 0);
    p->kind_tail.sword.target = -1;
    p->kind_tail.sword.aim_angle = 1.0f;
    p->idle_wander_speed = 1.0f;
}

void emSwordSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    Enemy_FadeIn(p->linked_enemy->user_data);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emSwordScan_Enter(p);
    }
}

 void emSwordScan_Enter(EmWork* p) {
    p->ground_offset = p->attr.ground_offset;
    if (p->ground_or_air == 0) {
        p->ground_or_air = 0;
        Enemy_AlignToGround(p, 5.0f, 1.0f);
        Enemy_SnapToGround(p, p->ground_offset);
    }
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    EnemyPath_SetEaseSide(p, 1);
    EnemyPath_FollowUpdate(p, 0);
    p->kind_tail.sword.target = -1;
    p->kind_tail.sword.behind[0] = -1;
    p->kind_tail.sword.behind[1] = -1;
    p->kind_tail.sword.behind[2] = -1;
    p->kind_tail.sword.behind[3] = -1;
    p->kind_tail.sword.timer = 0;
    p->kind_tail.sword.state_frame = 0;
    if (p->linked_enemy != NULL) {
        emVclSword_FollowParent(p->linked_enemy->user_data);
    }
}

static inline f32 absf(f32 x) {
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

void emSwordScan_Anim(EmWork* p) {
    EmSwordParams* t = p->data->params.sword;
    f32 d;
    f32 best;
    s32 i;
    s32 bi;
    s32 r;
    p->kind_tail.sword.aim_angle -= 10.0f;
    if (p->kind_tail.sword.aim_angle < 1.0f) {
        p->kind_tail.sword.aim_angle = 1.0f;
    }
    p->idle_wander_speed -= t->wander_speed_step;
    if (p->idle_wander_speed < 1.0f) {
        p->idle_wander_speed = 1.0f;
    }
    p->kind_tail.sword.state_frame += 1;
    if (p->kind_tail.sword.state_frame > t->scan_wait) {
        if (p->kind_tail.sword.target == -1) {
            best = t->range;
            for (i = 0; i < 4; i++) {
                r = EnemyActor_PlayerAheadDist(p, i, &d);
                if (p->kind_tail.sword.behind[i] == 1 && r == 0) {
                    d = absf(d);
                    if (d < best) {
                        best = d;
                        bi = i;
                    }
                }
                p->kind_tail.sword.behind[i] = r;
            }
            if (best < t->range) {
                p->kind_tail.sword.target = bi;
            }
        } else {
            p->kind_tail.sword.timer += 1;
            if (p->kind_tail.sword.timer > t->lock_frames) {
                if (EnemyActor_PlayerAheadDist(p, p->kind_tail.sword.target, &d) == 0) {
                    emSwordChase_Enter(p);
                }
            }
        }
    }
}

void emSwordScan_Phys(EmWork* p) {
    if (p->ground_or_air == 1) {
        p->idle_wander_speed = 1.0f;
    }
    EnemyActor_CombatMovement(p);
}

void emSwordScan_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emSword_AimAtTarget(EmWork* p) {
    if (p->kind_tail.sword.target != -1) {
        Enemy_YawJointAtPlayer(p, p->joints[1], p->kind_tail.sword.target, p->kind_tail.sword.aim_angle);
    } else {
        Enemy_TurnJointBack(p, p->joints[1], 0.1f);
    }
}

void emSwordChase_Enter(EmWork* p) {
    EmSwordParams* t = p->data->params.sword;
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, t->wander_speed_max, 0.0f);
    EnemyPath_SetEaseSide(p, 0);
    p->kind_tail.sword.timer = 0;
    p->kind_tail.sword.aim_angle = 1.0f;
    if (p->linked_enemy != NULL) {
        emVclSwordChase_Enter(p->linked_enemy->user_data);
    }
}

void emSwordChase_Anim(EmWork* p) {
    p->kind_tail.sword.aim_angle += 10.0f;
    if (p->kind_tail.sword.aim_angle > 180.0f) {
        p->kind_tail.sword.aim_angle = 180.0f;
    }
}

void emSwordChase_Phys(EmWork* p) {
    EmSwordParams* t = p->data->params.sword;
    f32 d;
    Vec3 v;
    f32 s;
    f32 a;
    if (p->kind_tail.sword.target != -1) {
        switch (EnemyActor_PlayerAheadDist(p, p->kind_tail.sword.target, &d)) {
        case 0:
            if (p->ground_or_air == 0) {
                p->idle_wander_speed += t->wander_speed_step;
                if (p->idle_wander_speed > t->wander_speed_max) {
                    p->idle_wander_speed = t->wander_speed_max;
                }
            } else {
                p->idle_wander_speed -= t->wander_speed_step;
                if (p->idle_wander_speed < 1.0f) {
                    p->idle_wander_speed = 1.0f;
                }
            }
            s = 1.0f / (p->pass.width / t->side_speed);
            switch (EnemyActor_GetPlayerSideDist(p, p->kind_tail.sword.target, &d)) {
            case ENEMY_SIDE_LEFT:
                p->pass.side += s;
                if (p->pass.side > 0.9999f) {
                    p->pass.side = 0.9999f;
                }
                break;
            case ENEMY_SIDE_RIGHT:
                p->pass.side -= s;
                if (p->pass.side < 0.0001f) {
                    p->pass.side = 0.0001f;
                }
                break;
            }
            break;
        case 1:
            v.x = -p->dir.x;
            v.y = -p->dir.y;
            v.z = -p->dir.z;
            if (EnemyActor_IsPlayerInCone(&p->pos, &v, p->kind_tail.sword.target, 30.0f) != 0) {
                if (absf(d) > t->var_lead_dist) {
                    p->idle_wander_speed -= t->wander_speed_step;
                    if (p->idle_wander_speed < 1.0f) {
                        p->idle_wander_speed = 1.0f;
                    }
                } else {
                    emSwordAttack_Enter(p);
                }
            } else {
                if (p->ground_or_air == 0) {
                    p->idle_wander_speed += t->wander_speed_step;
                    if (p->idle_wander_speed > t->wander_speed_max) {
                        p->idle_wander_speed = t->wander_speed_max;
                    }
                } else {
                    p->idle_wander_speed -= t->wander_speed_step;
                    if (p->idle_wander_speed < 1.0f) {
                        p->idle_wander_speed = 1.0f;
                    }
                }
                s = 1.0f / (p->pass.width / t->side_speed);
                if (absf(d) < t->var_lead_dist) {
                    switch (EnemyActor_GetPlayerSideDist(p, p->kind_tail.sword.target, &d)) {
                    case ENEMY_SIDE_LEFT:
                        p->pass.side += s;
                        if (p->pass.side > 0.9999f) {
                            p->pass.side = 0.9999f;
                        }
                        break;
                    case ENEMY_SIDE_RIGHT:
                        p->pass.side -= s;
                        if (p->pass.side < 0.0001f) {
                            p->pass.side = 0.0001f;
                        }
                        break;
                    }
                } else {
                    switch (EnemyActor_GetPlayerSideDist(p, p->kind_tail.sword.target, &d)) {
                    case ENEMY_SIDE_RIGHT:
                        p->pass.side += s;
                        if (p->pass.side > 0.9999f) {
                            p->pass.side = 0.9999f;
                        }
                        break;
                    case ENEMY_SIDE_LEFT:
                        p->pass.side -= s;
                        if (p->pass.side < 0.0001f) {
                            p->pass.side = 0.0001f;
                        }
                        break;
                    }
                }
            }
            break;
        }
    }
    p->kind_tail.sword.timer += 1;
    if (p->kind_tail.sword.timer > t->attack_frames) {
        emSwordScan_Enter(p);
    } else {
        EnemyActor_CombatMovement(p);
    }
}

void emSwordChase_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emSwordAttack_Enter(EmWork* p) {
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0, 1.0f, 0.0f);
    EnemyPath_SetEaseSide(p, 1);
    if (p->linked_enemy != NULL) {
        emVclSword_FollowParent(p->linked_enemy->user_data);
    }
}

void emSwordAttack_Anim(EmWork* p) {
    p->idle_wander_speed = p->idle_wander_speed - p->data->params.sword->wander_speed_step;
    if (p->idle_wander_speed < 1.0f) {
        p->idle_wander_speed = 1.0f;
    }
    p->kind_tail.sword.aim_angle += 10.0f;
    if (p->kind_tail.sword.aim_angle > 180.0f) {
        p->kind_tail.sword.aim_angle = 180.0f;
    }
    if (EventActor_JObjCheck(p) != 0) {
        emSwordScan_Enter(p);
    }
}

void emSwordAttack_Phys(EmWork* p) {
    EnemyActor_CombatMovement(p);
}

void emSwordAttack_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emSwordSt_Create(EmWork* p) {
    Enemy_CreateLinkedEnemy(p);
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emSwordSt_CopyAttr(EmWork* p) {
    *p->kind_work.swordSt = *p->data->params.swordSt;
}

void emSwordSt_ReloadParam(EmWork* p) {
    *p->kind_work.swordSt = *p->data->params.swordSt;
}

void emSwordSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emSwordSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
    Enemy_ReleaseLinkedEnemy(p);
}

void fn_emSwordSt_Resume(EmWork* p) {
    emSwordStWait_Enter(p);
}

void emSwordStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 0;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emSwordStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    Enemy_FadeIn(p->linked_enemy->user_data);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case EMKIND_SWORD_ST:
        emSwordStWait_Enter(p);
        break;
    case EMKIND_SWORD_ST2:
        emSwordStFlee_Enter(p);
        break;
    }
}

void emSwordStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    if (p->linked_enemy != NULL) {
        emVclSword_FollowParent(p->linked_enemy->user_data);
    }
}

void emSwordStWait_Coll(EmWork* p)
{
}

void emSwordStFlee_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    {
        f32 s = p->attr.speed;
        p->vel.x = p->dir.x * s;
        p->vel.y = p->dir.y * s;
        p->vel.z = p->dir.z * s;
    }
    if (p->linked_enemy != NULL) {
        emVclSword_FollowParent(p->linked_enemy->user_data);
    }
}

void emSwordStFlee_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emSwordStFlee_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emSwordStFlee_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}
