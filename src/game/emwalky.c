#include "types.h"
#include "game/emwork.h"
#include "game/empass.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emWalky_StateTable[] = {
    { -1, { emWalkySpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, NULL, NULL } },
};

EmKindDesc emWalky_KindDesc = {
    emWalky_StateTable, NULL, emWalky_Create, emWalky_CopyAttr, emWalky_ReloadParam, emWalky_Free, emWalkySpawn_Enter, emWalky_OnCapture, NULL, fn_emWalky_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emWalkySt_StateTable[] = {
    { -1, { emWalkyStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emWalkyStWait_Coll, NULL } },
};

EmKindDesc emWalkySt_KindDesc = {
    emWalkySt_StateTable, NULL, emWalkySt_Create, emWalkySt_CopyAttr, emWalkySt_ReloadParam, emWalkySt_Free, emWalkyStSpawn_Enter, emWalkySt_OnCapture, NULL, fn_emWalkySt_Resume,
};

void emWalky_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emWalky_CopyAttr(EmWork* p) {
    *p->kind_work.walky = *p->data->params.walky;
}

void emWalky_ReloadParam(EmWork* p) {
    *p->kind_work.walky = *p->data->params.walky;
}

void emWalky_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emWalky_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emWalky_Resume(EmWork* p) {
    emWalkyWait_Enter(p);
}

void emWalkySpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_AlignToGround(p, 5.0f, 1.0f);
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_Hide(p);
    EnemyPath_FollowUpdate(p, 1);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emWalkySpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emWalkyWait_Enter(p);
}

void emWalkyWait_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    EnemyPath_FollowUpdate(p, 1);
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emWalkySt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emWalkySt_CopyAttr(EmWork* p) {
    *p->kind_work.walkySt = *p->data->params.walkySt;
}

void emWalkySt_ReloadParam(EmWork* p) {
    *p->kind_work.walkySt = *p->data->params.walkySt;
}

void emWalkySt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emWalkySt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emWalkySt_Resume(EmWork* p) {
    emWalkyStWait_Enter(p);
}

void emWalkyStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 0;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emWalkyStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emWalkyStWait_Enter(p);
}

void emWalkyStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emWalkyStWait_Coll(EmWork* p)
{
}
