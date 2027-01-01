#include "types.h"
#include "game/lbvector.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"
#include "game/empass.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emPichicri_StateTable[] = {
    { -1, { emPichicriSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emPichicriWait_Coll, NULL } },
    { 14, { NULL, emPichicriCircle_Phys, emPichicriCircle_Coll, NULL } },
};

EmKindDesc emPichicri_KindDesc = {
    emPichicri_StateTable, NULL, emPichicri_Create, emPichicri_CopyAttr, emPichicri_ReloadParam, emPichicri_Free, emPichicriSpawn_Enter, emPichicri_OnCapture, NULL, fn_emPichicri_Resume,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emPichicriSt_StateTable[] = {
    { -1, { emPichicriStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { NULL, NULL, emPichicriStWait_Coll, NULL } },
    { 14, { NULL, emPichicriStFlee_Phys, emPichicriStFlee_Coll, emPichicriStFlee_PostColl } },
};

EmKindDesc emPichicriSt_KindDesc = {
    emPichicriSt_StateTable, NULL, emPichicriSt_Create, emPichicriSt_CopyAttr, emPichicriSt_ReloadParam, emPichicriSt_Free, emPichicriStSpawn_Enter, emPichicriSt_OnCapture, NULL, fn_emPichicriSt_Resume,
};

void emPichicri_Create(EmWork* p) {
    Vec3 v;
    f32 s = p->data->params.pichicri->radius;
    p->kind_tail.pichicri.speed = p->attr.speed;
    p->kind_tail.pichicri.turn_deg = 1.0f / ((360.0f * ((11.428572f * s) / 100.0f)) / (10.0f * p->kind_tail.pichicri.speed) / 360.0f);
    if (p->kind == EMKIND_PICHICRI_R) {
        p->kind_tail.pichicri.turn_deg *= -1.0f;
    }
    lbvector_CrossNormalize(&p->up, &p->dir, &v);
    if (p->kind_tail.pichicri.turn_deg > 0.0f) {
        v.x *= -1.0f;
        v.y *= -1.0f;
        v.z *= -1.0f;
    }
    p->pos.x = v.x * s + p->pos.x;
    p->pos.y = v.y * s + p->pos.y;
    p->pos.z = v.z * s + p->pos.z;
    Enemy_Hide(p->gobj);
}

void emPichicri_CopyAttr(EmWork* p) {
    *p->kind_work.pichicri = *p->data->params.pichicri;
}

void emPichicri_ReloadParam(EmWork* p) {
    *p->kind_work.pichicri = *p->data->params.pichicri;
}

void emPichicri_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emPichicri_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emPichicri_Resume(EmWork* p) {
    switch (p->kind) {
    case EMKIND_PICHICRI:
        emPichicriCircle_Enter(p);
        break;
    case EMKIND_PICHICRI_R:
        emPichicriCircle_Enter(p);
        break;
    }
}

void emPichicriSpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_Show(p->gobj);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emPichicriSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emPichicriCircle_Enter(p);
}

void emPichicriWait_Coll(EmWork* p) {
    Enemy_AirEnvColl(p, NULL);
}

void emPichicriCircle_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
}

void emPichicriCircle_Phys(EmWork* p) {
    Enemy_AlignToGround(p, 10.0f, 0.2f);
    lbvector_RotateAboutAxis(&p->dir, &p->up, 0.017453292f * p->kind_tail.pichicri.turn_deg);
    Enemy_SetVelAlongDir(p, p->kind_tail.pichicri.speed);
    Enemy_SetOrientation(p, &p->vel, &p->up);
}

void emPichicriCircle_Coll(EmWork* p) {
    Enemy_UpdateEnvColl(p);
}

void emPichicriSt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emPichicriSt_CopyAttr(EmWork* p) {
    *p->kind_work.pichicriSt = *p->data->params.pichicriSt;
}

void emPichicriSt_ReloadParam(EmWork* p) {
    *p->kind_work.pichicriSt = *p->data->params.pichicriSt;
}

void emPichicriSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emPichicriSt_OnCapture(EmWork* p) {
    Enemy_RestoreJointAim(p, p->joints[2]);
}

void fn_emPichicriSt_Resume(EmWork* p) {
    emPichicriStWait_Enter(p);
}

void emPichicriStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emPichicriStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    switch (p->kind) {
    case EMKIND_PICHICRI_ST:
    case EMKIND_PICHICRIR_ST:
        emPichicriStWait_Enter(p);
        break;
    case EMKIND_PICHICRI_ST2:
    case EMKIND_PICHICRIR_ST2:
        emPichicriStFlee_Enter(p);
        break;
    }
}

void emPichicriStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
}

void emPichicriStWait_Coll(EmWork* p)
{
}

void emPichicriStFlee_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    {
        f32 s = p->attr.speed;
        p->vel.x = p->dir.x * s;
        p->vel.y = p->dir.y * s;
        p->vel.z = p->dir.z * s;
    }
}

void emPichicriStFlee_Phys(EmWork* p) {
    EnemyActor_TurnMovement(p);
}

void emPichicriStFlee_Coll(EmWork* p) {
    Enemy_StEnvColl(p);
}

void emPichicriStFlee_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayer(p);
}
