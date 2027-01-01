#include "types.h"
#include "game/emwork.h"
#include "game/empass.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emPlasma_StateTable[] = {
    { -1, { emPlasmaSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, emPlasmaFloat_Phys, emPlasmaFloat_Coll, emPlasmaFloat_PostColl } },
};

EmKindDesc emPlasma_KindDesc = {
    emPlasma_StateTable, NULL, emPlasma_Create, emPlasma_CopyAttr, emPlasma_ReloadParam, emPlasma_Free, emPlasmaSpawn_Enter, emPlasma_OnCapture, NULL, fn_emPlasma_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emPlasmaSt_StateTable[] = {
    { -1, { emPlasmaStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, emPlasmaStFloat_Phys, fn_emPlasmaStFloat_Coll, NULL } },
    { 14, { NULL, emPlasmaStFlee_Phys, emPlasmaStFlee_Coll, emPlasmaStFlee_PostColl } },
};

EmKindDesc emPlasmaSt_KindDesc = {
    emPlasmaSt_StateTable, NULL, emPlasmaSt_Create, emPlasmaSt_CopyAttr, emPlasmaSt_ReloadParam, emPlasmaSt_Free, emPlasmaStSpawn_Enter, emPlasmaSt_OnCapture, NULL, fn_emPlasmaSt_Resume,
};

void emPlasma_Create(EmWork* p) {
    Enemy_Hide(p->gobj);
}

void emPlasma_CopyAttr(EmWork* p) {
    *p->kind_work.plasma = *p->data->params.plasma;
}

void emPlasma_ReloadParam(EmWork* p) {
    *p->kind_work.plasma = *p->data->params.plasma;
}

void emPlasma_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emPlasma_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
}

void fn_emPlasma_Resume(EmWork* p) {
    emPlasmaFloat_Enter(p);
}

void emPlasmaSpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emPlasmaSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emPlasmaFloat_Enter(p);
    }
}

void emPlasmaFloat_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emPlasmaFloat_Phys(EmWork* p) {
    EnemyActor_FlyMovement(p);
}

void emPlasmaFloat_Coll(EmWork* p) {
    Enemy_AirEnvColl(p, NULL);
}

void emPlasmaFloat_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void emPlasmaSt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emPlasmaSt_CopyAttr(EmWork* p) {
    *p->kind_work.plasmaSt = *p->data->params.plasmaSt;
}

void emPlasmaSt_ReloadParam(EmWork* p) {
    *p->kind_work.plasmaSt = *p->data->params.plasmaSt;
}

void emPlasmaSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emPlasmaSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p,p->joints[2]);
}

void fn_emPlasmaSt_Resume(EmWork* p) {
    emPlasmaStFloat_Enter(p);
}

void emPlasmaStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emPlasmaStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case 0x25:
        emPlasmaStFloat_Enter(p);
        break;
    case 0x3D:
        emPlasmaStFlee_Enter(p);
        break;
    }
}

void emPlasmaStFloat_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emPlasmaStFloat_Phys(EmWork* p) {
    EnemyActor_FlyMovement(p);
}

void fn_emPlasmaStFloat_Coll(EmWork* p)
{
}

void emPlasmaStFlee_Enter(EmWork* p) {
    f32 s;
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    s = p->attr.speed;
    p->vel.x = p->dir.x * s;
    p->vel.y = p->dir.y * s;
    p->vel.z = p->dir.z * s;
}

void emPlasmaStFlee_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emPlasmaStFlee_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emPlasmaStFlee_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}

