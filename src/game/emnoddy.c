#include "types.h"
#include "game/emwork.h"
#include "game/emupdate.h"
#include "game/empass.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emNoddy_StateTable[] = {
    { -1, { emNoddySpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, NULL, NULL } },
};

EmKindDesc emNoddy_KindDesc = {
    emNoddy_StateTable, NULL, emNoddy_Create, emNoddy_CopyAttr, emNoddy_ReloadParam, emNoddy_Free, emNoddySpawn_Enter, emNoddy_OnCapture, NULL, fn_emNoddy_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emNoddySt_StateTable[] = {
    { -1, { emNoddyStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emNoddyStWait_Coll, NULL } },
};

EmKindDesc emNoddySt_KindDesc = {
    emNoddySt_StateTable, NULL, emNoddySt_Create, emNoddySt_CopyAttr, emNoddySt_ReloadParam, emNoddySt_Free, emNoddyStSpawn_Enter, emNoddySt_OnCapture, NULL, fn_emNoddySt_Resume,
};

void emNoddy_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    EnemyPath_FollowUpdate(p, 1);
    Enemy_Hide(p->gobj);
}

void emNoddy_CopyAttr(EmWork* p) {
    *p->kind_work.noddy = *p->data->params.noddy;
}

void emNoddy_ReloadParam(EmWork* p) {
    *p->kind_work.noddy = *p->data->params.noddy;
}

void emNoddy_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emNoddy_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emNoddy_Resume(EmWork* p) {
    emNoddyWait_Enter(p);
}

void emNoddySpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    EventActor_Hide(p);
    EnemyPath_FollowUpdate(p, 1);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emNoddySpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emNoddyWait_Enter(p);
}

void emNoddyWait_Enter(EmWork* p) {
    p->ground_or_air = 0;
    Enemy_AlignToGround(p, 5.0f, 1.0f);
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emNoddySt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emNoddySt_CopyAttr(EmWork* p) {
    *p->kind_work.noddySt = *p->data->params.noddySt;
}

void emNoddySt_ReloadParam(EmWork* p) {
    *p->kind_work.noddySt = *p->data->params.noddySt;
}

void emNoddySt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emNoddySt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emNoddySt_Resume(EmWork* p) {
    emNoddyStWait_Enter(p);
}

void emNoddyStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 0;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emNoddyStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emNoddyStWait_Enter(p);
}

void emNoddyStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emNoddyStWait_Coll(EmWork* p)
{
}
