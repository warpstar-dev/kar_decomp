#include "types.h"
#include "game/emwork.h"
#include "game/emupdate.h"
#include "dolphin/mtxtypes.h"
#include "game/empass.h"
#include "game/hitcoll.h"
#include "game/enemy.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/dobj.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emScarfy_StateTable[] = {
    { -1, { emScarfySpawn_Anim, NULL, NULL, NULL } },
    { 14, { emScarfyFloat_Anim, emScarfyFloat_Phys, emScarfyFloat_Coll, Scarfy_TargetFOV } },
    { 16, { fn_802102C4, fn_802102C8, fn_802102CC, fn_802102D0 } },
    { 15, { emScarfyChase_Anim, emScarfyChase_Phys, emScarfyChase_Coll, emScarfyChase_PostColl } },
    { 17, { fn_emScarfyCountdown_Anim, fn_emScarfyCountdown_Phys, fn_emScarfyCountdown_Coll, fn_emScarfyCountdown_PostColl } },
    { 18, { emScarfyBomb_Anim, NULL, NULL, NULL } },
};

EmKindDesc emScarfy_KindDesc = {
    emScarfy_StateTable, NULL, emScarfy_Create, emScarfy_CopyAttr, emScarfy_ReloadParam, emScarfy_Free, emScarfySpawn_Enter, emScarfy_OnCapture, NULL, fn_emScarfy_Resume,
};

/* emScarfy_UpdateModelDisp's model display table: [DObj 0..5][lod 0..2 + 3 * alt_model], 1 = shown (HSD_DObjClearFlags 1), else hidden */
s32 emScarfy_ModelDispTable[6][6] = {
    { 0, 0, 0, 1, 0, 0 },
    { 0, 0, 0, 0, 1, 0 },
    { 0, 0, 0, 0, 0, 1 },
    { 1, 0, 0, 0, 0, 0 },
    { 0, 1, 0, 0, 0, 0 },
    { 0, 0, 1, 0, 0, 0 },
};

EmStateDesc emScarfySt_StateTable[] = {
    { -1, { emScarfyStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, emScarfyStFloat_Phys, emScarfyStFloat_Coll, NULL } },
    { 14, { NULL, emScarfyStFlee_Phys, fn_emScarfyStFlee_Coll, emScarfyStFlee_PostColl } },
};

EmKindDesc emScarfySt_KindDesc = {
    emScarfySt_StateTable, NULL, emScarfySt_Create, emScarfySt_CopyAttr, emScarfySt_ReloadParam, emScarfySt_Free, emScarfyStSpawn_Enter, emScarfySt_OnCapture, NULL, fn_emScarfySt_Resume,
};

void emScarfy_Create(EmWork* p) {
    p->yaku_release_cb = p->rail_exit_cb = p->var_superjump_end_cb = emScarfyChase_Enter;
    p->fadein_cb = emScarfy_OnFadeIn;
    p->kind_tail.scarfy.alt_model = 0;
    p->draw_cb = emScarfy_UpdateModelDisp;
    emScarfy_UpdateModelDisp(p);
    p->inhaled = 0;
    Enemy_Hide(p->gobj);
}

void emScarfy_CopyAttr(EmWork* p) {
    *p->kind_work.scarfy = *p->data->params.scarfy;
}

void emScarfy_ReloadParam(EmWork* p) {
    *p->kind_work.scarfy = *p->data->params.scarfy;
}

void emScarfy_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emScarfy_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
}

void fn_emScarfy_Resume(EmWork* p) {
    emScarfyChase_Enter(p);
}

void emScarfy_OnFadeIn(EmWork* p) {
    Enemy_ActionStateChange(p, p->state, p->frame, 0x10, p->frame_rate, 0.0f);
    p->kind_tail.scarfy.alt_model = 0;
    p->draw_cb = emScarfy_UpdateModelDisp;
    emScarfy_UpdateModelDisp(p);
}

void emScarfySpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_Hide(p);
    EnemyPath_FollowUpdate(p, 1);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0x10, 1.0f, 0.0f);
    p->kind_tail.scarfy.alt_model = 0;
    emScarfy_UpdateModelDisp(p);
    p->draw_cb = emScarfy_UpdateModelDisp;
}

void emScarfySpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emScarfyFloat_Enter(p);
    }
}

void emScarfyFloat_Enter(EmWork* p) {
    p->ground_or_air = 1;
    Enemy_ClearAccelAndVelocity(p);
    EventActor_EnableRendering(p->gobj);
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0x10, 1.0f, 0.0f);
    EnemyPath_FollowUpdate(p, 1);
    EnemyPath_SetEaseSide(p, 1);
    p->kind_tail.scarfy.alt_model = 0;
    p->draw_cb = emScarfy_UpdateModelDisp;
    emScarfy_UpdateModelDisp(p);
    p->pos_initial = p->pos;
}

void emScarfyFloat_Anim(EmWork* p) {
    p->kind_tail.scarfy.alt_model = 0;
    p->draw_cb = emScarfy_UpdateModelDisp;
    emScarfy_UpdateModelDisp(p);
    if (p->inhaled != 0) {
        fn_emScarfyFloat_OnInhaled(p);
    }
}

void emScarfyFloat_Phys(EmWork* p) {
    EnemyActor_FlyMovement(p);
}

void emScarfyFloat_Coll(EmWork* p) {
    Enemy_AirEnvColl(p, NULL);
}

void Scarfy_TargetFOV(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void fn_emScarfyFloat_OnInhaled(EmWork* p) {
    emScarfyChase_Enter(p);
}

void fn_802102C4(EmWork* p)
{
}

void fn_802102C8(EmWork* p)
{
}

void fn_802102CC(EmWork* p)
{
}

void fn_802102D0(EmWork* p)
{
}

void emScarfyChase_Enter(EmWork* p) {
    p->ground_offset = p->attr.ground_offset;
    if (p->ground_or_air == 0) {
        p->ground_or_air = 0;
        Enemy_SnapToGround(p, p->ground_offset);
    }
    p->coll_response = 1;
    p->pass.var_moving = 1;
    EventActor_DisableRendering(p->gobj);
    Enemy_StopWander(p);
    EnemyPath_DisablePitch(p);
    p->pass.dir = 1;
    EnemyPath_FollowUpdate(p, 0);
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0x10, 1.0f, 0.0f);
    EnemyPath_SetEaseSide(p, 0);
    p->kind_tail.scarfy.alt_model = 0;
    p->draw_cb = emScarfy_UpdateModelDisp;
    emScarfy_UpdateModelDisp(p);
    p->kind_tail.scarfy.phase = p->kind_tail.scarfy.state_frame = p->kind_tail.scarfy.timer = 0;
}

void emScarfyChase_Anim(EmWork* p) {
    s16 c = p->kind_tail.scarfy.timer;
    EmScarfyParams* d = p->data->params.scarfy;
    s32 n = d->blink_frames;
    if (c <= n) {
        s32 m = d->blink_period;
        if ((s32)((f32)m * ((f32)c / (f32)n)) >= c % m) {
            p->kind_tail.scarfy.alt_model = 1;
        } else {
            p->kind_tail.scarfy.alt_model = 0;
        }
    } else {
        p->kind_tail.scarfy.alt_model = 1;
    }
    emScarfy_UpdateModelDisp(p);
    p->kind_tail.scarfy.timer++;
}

void emScarfyChase_Phys(EmWork* p) {
    f32 out;
    Vec3 v;
    f32 rate;
    f32 a;
    EmScarfyParams* d;

    d = p->data->params.scarfy;
    if (p->inhale_ply != -1) {
    switch (EnemyActor_PlayerAheadDist(p, p->inhale_ply, &out)) {
    case 0:
        p->kind_tail.scarfy.phase = 0;
        p->idle_wander_speed += d->wander_speed_step;
        if (p->idle_wander_speed > d->wander_speed_max) {
            p->idle_wander_speed = d->wander_speed_max;
        }
        rate = 1.0f / (p->pass.width / d->side_speed);
        switch (EnemyActor_GetPlayerSideDist(p, p->inhale_ply, &out)) {
        case 2:
            p->pass.side += rate;
            if (p->pass.side > 0.9999f) {
                p->pass.side = 0.9999f;
            }
            break;
        case 3:
            p->pass.side -= rate;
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
        if (EnemyActor_IsPlayerInCone(&p->pos, &v, p->inhale_ply, 30.0f) != 0) {
            switch (p->kind_tail.scarfy.phase) {
            case 0:
                a = out;
                if (a < 0.0f) {
                    a = -a;
                }
                if (a > d->var_lead_dist) {
                    p->kind_tail.scarfy.phase = 1;
                } else {
                    p->idle_wander_speed += d->wander_speed_step;
                    if (p->idle_wander_speed > d->wander_speed_max) {
                        p->idle_wander_speed = d->wander_speed_max;
                    }
                }
                break;
            case 1:
                a = out;
                if (a < 0.0f) {
                    a = -a;
                }
                if (a > d->var_countdown_dist) {
                    p->idle_wander_speed -= d->wander_speed_step;
                    if (p->idle_wander_speed < 1.0f) {
                        p->idle_wander_speed = 1.0f;
                    }
                } else {
                    fn_emScarfyCountdown_Enter(p);
                }
                break;
            }
        } else {
            p->kind_tail.scarfy.phase = 0;
            p->idle_wander_speed += d->wander_speed_step;
            if (p->idle_wander_speed > d->wander_speed_max) {
                p->idle_wander_speed = d->wander_speed_max;
            }
            rate = 1.0f / (p->pass.width / d->side_speed);
            a = out;
            if (a < 0.0f) {
                a = -a;
            }
            if (a < d->var_lead_dist) {
                switch (EnemyActor_GetPlayerSideDist(p, p->inhale_ply, &out)) {
                case 2:
                    p->pass.side += rate;
                    if (p->pass.side > 0.9999f) {
                        p->pass.side = 0.9999f;
                    }
                    break;
                case 3:
                    p->pass.side -= rate;
                    if (p->pass.side < 0.0001f) {
                        p->pass.side = 0.0001f;
                    }
                    break;
                }
            } else {
                switch (EnemyActor_GetPlayerSideDist(p, p->inhale_ply, &out)) {
                case 3:
                    p->pass.side += rate;
                    if (p->pass.side > 0.9999f) {
                        p->pass.side = 0.9999f;
                    }
                    break;
                case 2:
                    p->pass.side -= rate;
                    if (p->pass.side < 0.0001f) {
                        p->pass.side = 0.0001f;
                    }
                    break;
                }
            }
        }
        break;
    }
    } else {
        fn_emScarfyCountdown_Enter(p);
        return;
    }
    p->kind_tail.scarfy.state_frame++;
    if (p->kind_tail.scarfy.state_frame > d->chase_frames) {
        fn_emScarfyCountdown_Enter(p);
    } else {
        EnemyActor_CombatMovement(p);
    }
}

void emScarfyChase_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void emScarfyChase_PostColl(EmWork* p) {
    Enemy_AimJointAtPlayer(p, p->joints[2], p->inhale_ply, 180.0f);
}

void fn_emScarfyCountdown_Enter(EmWork* p) {
    EmScarfyParams* d = p->data->params.scarfy;
    p->coll_response = 1;
    p->pass.var_moving = 1;
    EventActor_DisableRendering(p->gobj);
    Enemy_ActionStateChange(p, 0x12, 0.0f, 0x14, 2.0f, 0.0f);
    EnemyPath_SetEaseSide(p, 1);
    p->kind_tail.scarfy.alt_model = 1;
    p->draw_cb = emScarfy_UpdateModelDisp;
    emScarfy_UpdateModelDisp(p);
    p->idle_wander_speed = d->wander_speed_max;
    p->kind_tail.scarfy.phase = 0;
}

void fn_emScarfyCountdown_Anim(EmWork* p) {
    EmScarfyParams* d = p->data->params.scarfy;
    if (EventActor_JObjCheck(p) != 0) {
        p->kind_tail.scarfy.phase++;
    }
    if (p->inhale_ply != -1) {
        switch (p->kind_tail.scarfy.phase) {
        case 0:
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            if (EnemyActor_DistToPlayer(p->inhale_ply, &p->pos) < d->bomb_dist) {
                emScarfyBomb_Enter(p);
            }
            break;
        default:
            emScarfyBomb_Enter(p);
            break;
        }
    } else {
        emScarfyBomb_Enter(p);
    }
}

void fn_emScarfyCountdown_Phys(EmWork* p) {
    p->idle_wander_speed -= p->data->params.scarfy->wander_speed_step;
    if (p->idle_wander_speed < 1.0f) {
        p->idle_wander_speed = 1.0f;
    }
    EnemyActor_CombatMovement(p);
}

void fn_emScarfyCountdown_Coll(EmWork* p) {
    EnemyActor_CombatAI(p);
}

void fn_emScarfyCountdown_PostColl(EmWork* p) {
    Enemy_AimJointAtPlayer(p, p->joints[2], p->inhale_ply, 180.0f);
}

void emScarfyBomb_Enter(EmWork* p) {
    Enemy_DestroyEfGroup(p);
    Enemy_DestroyStateEfGroup(p);
    Enemy_ResetAllColAnim(p);
    Enemy_ActionStateChange(p, 0x13, 0.0f, 0x10, 1.0f, 0.0f);
    HurtData_BeginIntangibility(p->coll);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_DisableRendering(p->gobj);
    Enemy_Hide(p->gobj);
    Enemy_SetVisible(p, p->joints[0], 0);
    p->kind_tail.scarfy.state_frame = 0;
    p->remove_request = 0;
}

void emScarfyBomb_Anim(EmWork* p) {
    p->kind_tail.scarfy.state_frame++;
    if (p->remove_request) {
        EventActor_Destroy(p->gobj);
    } else if (p->kind_tail.scarfy.state_frame > 300) {
        EventActor_Destroy(p->gobj);
    }
}

void emScarfy_UpdateModelDisp(EmWork* p) {
    s32* t;
    HSD_DObj* d;
    s32 i;
    s32 k;
    d = GET_JOBJ(p->gobj)->u.dobj;
    k = p->lod;
    if (k < 0) {
        k = 0;
    } else if (k > 2) {
        k = 2;
    }
    k += (p->kind_tail.scarfy.alt_model & 1) * 3;
    t = &emScarfy_ModelDispTable[0][k];
    for (i = 0; i < 6; i++) {
        if (t[0] == 1) {
            HSD_DObjClearFlags(d, 1);
        } else {
            HSD_DObjSetFlags(d, 1);
        }
        d = d->next;
        t += 6;
    }
}

void emScarfySt_Create(EmWork* p) {
    p->kind_tail.scarfy.alt_model = 0;
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emScarfySt_CopyAttr(EmWork* p) {
    *p->kind_work.scarfySt = *p->data->params.scarfySt;
}

void emScarfySt_ReloadParam(EmWork* p) {
    *p->kind_work.scarfySt = *p->data->params.scarfySt;
}

void emScarfySt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emScarfySt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
}

void fn_emScarfySt_Resume(EmWork* p) {
    emScarfyStFloat_Enter(p);
}

void emScarfyStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.scarfy.alt_model = 0;
    p->draw_cb = emScarfy_UpdateModelDisp;
    emScarfy_UpdateModelDisp(p);
}

void emScarfyStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case 0x1C:
        emScarfyStFloat_Enter(p);
        break;
    case 0x34:
        emScarfyStFlee_Enter(p);
        break;
    }
}

void emScarfyStFloat_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.scarfy.alt_model = 0;
    p->draw_cb = emScarfy_UpdateModelDisp;
    emScarfy_UpdateModelDisp(p);
}

void emScarfyStFloat_Phys(EmWork* p) {
    EnemyActor_FlyForward(p);
}

void emScarfyStFloat_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
    p->draw_cb = emScarfy_UpdateModelDisp;
    emScarfy_UpdateModelDisp(p);
}

void emScarfyStFlee_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.scarfy.alt_model = 0;
    p->draw_cb = emScarfy_UpdateModelDisp;
    emScarfy_UpdateModelDisp(p);
    {
        f32 s = p->attr.speed;
        p->vel.x = p->dir.x * s;
        p->vel.y = p->dir.y * s;
        p->vel.z = p->dir.z * s;
    }
}

void emScarfyStFlee_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void fn_emScarfyStFlee_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emScarfyStFlee_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}

