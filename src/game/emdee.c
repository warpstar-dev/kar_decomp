#include "types.h"
#include "game/emwork.h"
#include "game/empass.h"
#include "game/lbvector.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emDee_StateTable[] = {
    { -1, { emDeeSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emDeeWait_Coll, emDeeWait_PostColl } },
    { 15, { emDeeNotice_Anim, emDeeNotice_Phys, emDeeNotice_Coll, NULL } },
    { 16, { emDeeSideStep_Anim, emDeeSideStep_Phys, emDeeSideStep_Coll, emDeeSideStep_PostColl } },
    { 17, { fn_emDeeTurnBack_Anim, NULL, fn_emDeeTurnBack_Coll, fn_emDeeTurnBack_PostColl } },
};

EmKindDesc emDee_KindDesc = {
    emDee_StateTable, NULL, emDee_Create, emDee_CopyAttr, emDee_ReloadParam, emDee_Free, emDeeSpawn_Enter, emDee_OnCapture, NULL, fn_emDee_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emDeeSt_StateTable[] = {
    { -1, { emDeeStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emDeeStWait_Coll, NULL } },
};

EmKindDesc emDeeSt_KindDesc = {
    emDeeSt_StateTable, NULL, emDeeSt_Create, emDeeSt_CopyAttr, emDeeSt_ReloadParam, emDeeSt_Free, emDeeStSpawn_Enter, emDeeSt_OnCapture, NULL, fn_emDeeSt_Resume,
};

void emDee_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    EnemyPath_FollowUpdate(p, 1);
    Enemy_Hide(p->gobj);
}

void emDee_CopyAttr(EmWork* p) {
    *p->kind_work.dee = *p->data->params.dee;
}

void emDee_ReloadParam(EmWork* p) {
    *p->kind_work.dee = *p->data->params.dee;
}

void emDee_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emDee_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emDee_Resume(EmWork* p) {
    emDeeWait_Enter(p);
}

void emDeeSpawn_Enter(EmWork* p) {
    f32 f;
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    EventActor_Hide(p);
    p->ground_or_air = 0;
    Enemy_AlignToGround(p, 5.0f, 1.0f);
    EnemyPath_SetEaseSide(p, 0);
    EnemyPath_FollowUpdate(p, 1);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
    f = p->pass.side;
    if (f < 0.0f || f > 1.0f) {
        p->kind_tail.dee.triggered = 1;
    } else {
        p->kind_tail.dee.triggered = 0;
    }
    p->kind_tail.dee.saved_dir = p->dir;
}

void emDeeSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emDeeWait_Enter(p);
}

void emDeeWait_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    EnemyPath_FollowUpdate(p, 1);
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    p->dir = p->kind_tail.dee.saved_dir;
}

void emDeeWait_Coll(EmWork* p) {
    Enemy_GroundEnvColl(p, NULL);
}

void emDeeWait_PostColl(EmWork* p) {
    s32 h = p->kind_tail.dee.triggered;
    EmDeeParams* q = p->data->params.dee;
    if (h == 0) {
        if (EnemyActor_FindNearestPlayerAhead(&p->pos, &p->dir, 90.0f, q->detect_dist) != -1) {
            emDeeNotice_Enter(p);
        }
    }
}

void emDeeNotice_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.dee.triggered = 1;
}

void emDeeNotice_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p) != 0) {
        emDeeSideStep_Enter(p);
    }
}

void emDeeNotice_Phys(EmWork* p)
{
}

void emDeeNotice_Coll(EmWork* p) {
    if (p->ground_or_air == 0) {
        Enemy_GroundEnvColl(p, 0);
    } else {
        Enemy_AirEnvColl(p, 0);
    }
}

void emDeeSideStep_Enter(EmWork* p) {
    EmDeeParams* q = p->data->params.dee;
    p->coll_response = 1;
    p->pass.var_moving = 1;
    p->ground_or_air = 0;
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.dee.turn_target = p->pass.side_target < 0.5f ? (-1.5707963267948966) : 1.5707963267948966;
    p->kind_tail.dee.turn_angle = 0.0f;
    p->kind_tail.dee.turn_frame = 0;
    p->kind_tail.dee.side_speed = 0.0f;
    p->kind_tail.dee.side_accel = p->pass.side_target < 0.5f ? -q->side_accel : q->side_accel;
    p->kind_tail.dee.saved_dir = p->dir;
}

void emDeeSideStep_Anim(EmWork* p) {
    EmDeeParams* q = p->data->params.dee;
    p->kind_tail.dee.turn_frame++;
    if (p->kind_tail.dee.turn_frame >= q->turn_frames) {
        p->kind_tail.dee.turn_frame = q->turn_frames;
        p->kind_tail.dee.turn_angle = p->kind_tail.dee.turn_target;
    } else {
        p->kind_tail.dee.turn_angle = p->kind_tail.dee.turn_target * ((f32)p->kind_tail.dee.turn_frame / (f32)q->turn_frames);
    }
}

void emDeeSideStep_Phys(EmWork* p) {
    EmDeeParams* q = p->data->params.dee;
    f32 f;
    p->kind_tail.dee.side_speed = p->kind_tail.dee.side_speed + p->kind_tail.dee.side_accel;
    f = p->kind_tail.dee.side_speed;
    if (f < 0.0f) {
        if (f < -q->side_speed_max) {
            p->kind_tail.dee.side_speed = -q->side_speed_max;
        }
    } else if (f > q->side_speed_max) {
        p->kind_tail.dee.side_speed = q->side_speed_max;
    }
    { f32 d = 1.0f / p->pass.width; p->pass.side = d * p->kind_tail.dee.side_speed + p->pass.side; }
    EnemyPath_PlaceAtSide(p);
    if (p->pass.side < 0.005f || p->pass.side > 0.995f) {
        fn_emDeeTurnBack_Enter(p);
    }
}

void emDeeSideStep_Coll(EmWork* p) {
    Enemy_GroundEnvColl(p, 0);
    Enemy_SnapToGround(p, p->attr.ground_offset);
}

void emDeeSideStep_PostColl(EmWork* p) {
    p->dir = p->kind_tail.dee.saved_dir;
    lbvector_RotateAboutAxis(&p->dir, &p->up, p->kind_tail.dee.turn_angle);
}

void fn_emDeeTurnBack_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x12, 0.0f, 0, 1.0f, 0.0f);
    Enemy_SnapToGround(p, p->attr.ground_offset);
    p->kind_tail.dee.turn_target = p->pass.side_target < 0.5f ? (-1.5707963267948966) : 1.5707963267948966;
    p->kind_tail.dee.turn_angle = 0.0f;
    p->kind_tail.dee.turn_frame = 0;
}

void fn_emDeeTurnBack_Anim(EmWork* p) {
    EmDeeParams* prm = p->data->params.dee;

    p->kind_tail.dee.turn_frame = p->kind_tail.dee.turn_frame + 1;
    if (p->kind_tail.dee.turn_frame >= prm->turn_frames) {
        p->kind_tail.dee.turn_frame = prm->turn_frames;
        p->kind_tail.dee.turn_angle = p->kind_tail.dee.turn_target;
    } else {
        p->kind_tail.dee.turn_angle = p->kind_tail.dee.turn_target *
            ((f32)p->kind_tail.dee.turn_frame / (f32)prm->turn_frames);
    }
    if (EventActor_JObjCheck(p) != 0) {
        Enemy_ClearAccelAndVelocity(p);
        EnemyPath_FollowUpdate(p, 1);
        Enemy_ActionStateChange(p, 0xf, 0.0f, 0,
                    1.0f, 0.0f);
        p->dir = p->kind_tail.dee.saved_dir;
    }
}

void fn_emDeeTurnBack_Coll(EmWork* p) {
    Enemy_GroundEnvColl(p, NULL);
}

void fn_emDeeTurnBack_PostColl(EmWork* p) {
    p->dir = p->kind_tail.dee.saved_dir;
    if (p->kind_tail.dee.turn_target < 0.0f) {
        lbvector_RotateAboutAxis(&p->dir, &p->up, (-1.5707963267948966) - p->kind_tail.dee.turn_angle);
    } else {
        lbvector_RotateAboutAxis(&p->dir, &p->up, 1.5707963267948966 - p->kind_tail.dee.turn_angle);
    }
}

void emDeeSt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emDeeSt_CopyAttr(EmWork* p) {
    *p->kind_work.deeSt = *p->data->params.deeSt;
}

void emDeeSt_ReloadParam(EmWork* p) {
    *p->kind_work.deeSt = *p->data->params.deeSt;
}

void emDeeSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emDeeSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emDeeSt_Resume(EmWork* p) {
    emDeeStWait_Enter(p);
}

void emDeeStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 0;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emDeeStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emDeeStWait_Enter(p);
}

void emDeeStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emDeeStWait_Coll(EmWork* p)
{
}
