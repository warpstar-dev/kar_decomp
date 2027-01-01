#include "types.h"
#include "game/emwork.h"
#include "game/empass.h"
#include "sysdolphin/baselib/random.h"
#include "game/hitcoll.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emGordo_StateTable[] = {
    { -1, { emGordoSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emGordoWait_Anim, NULL, NULL, emGordoWait_PostColl } },
    { 15, { fn_emGordoFidget_Anim, NULL, NULL, fn_emGordoFidget_PostColl } },
};

EmKindDesc emGordo_KindDesc = {
    emGordo_StateTable, NULL, emGordo_Create, emGordo_CopyAttr, emGordo_ReloadParam, emGordo_Free, emGordoSpawn_Enter, NULL, NULL, NULL,
};

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emGordoSt_StateTable[] = {
    { -1, { emGordoStSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emGordoStWait_Anim, NULL, emGordoStWait_Coll, NULL } },
    { 15, { fn_emGordoStFidget_Anim, NULL, fn_emGordoStFidget_Coll, NULL } },
};

EmKindDesc emGordoSt_KindDesc = {
    emGordoSt_StateTable, NULL, emGordoSt_Create, emGordoSt_CopyAttr, emGordoSt_ReloadParam, emGordoSt_Free, emGordoStSpawn_Enter, NULL, NULL, NULL,
};

void emGordo_Create(EmWork* p) {
    Enemy_Hide(p->gobj);
}

void emGordo_CopyAttr(EmWork* p) {
    *p->kind_work.gordo = *p->data->params.gordo;
}

void emGordo_ReloadParam(EmWork* p) {
    *p->kind_work.gordo = *p->data->params.gordo;
}

void emGordo_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emGordoSpawn_Enter(EmWork* p) {
    EnemyPath_StartMove(p);
    p->coll_response = 0;
    p->pass.var_moving = 0;
    p->ground_or_air = 1;
    Enemy_AlignToGround(p, 5.0f, 1.0f);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_Hide(p);
    HurtData_BeginInvincibility(p->coll);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emGordoSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emGordoWait_Enter(p);
    HurtData_BeginInvincibility(p->coll);
}

void emGordoWait_Enter(EmWork* p) {
    p->ground_or_air = 1;
    Enemy_ClearAccelAndVelocity(p);
    EventActor_DisableRendering(p->gobj);
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.gordo.timer = 0;
    HurtData_BeginInvincibility(p->coll);
}

void emGordoWait_Anim(EmWork* p) {
    EmGordoParams* prm = p->data->params.gordo;
    HurtData_BeginInvincibility(p->coll);
    if (prm->timer_per_frame == 0) {
        if (EventActor_JObjCheck(p) != 0) {
            p->kind_tail.gordo.timer++;
        }
    } else {
        p->kind_tail.gordo.timer++;
    }
    if (p->kind_tail.gordo.timer >= prm->roll_frames) {
        p->kind_tail.gordo.timer = 0;
        if (HSD_Randi(100) < prm->roll_chance) {
            fn_emGordoFidget_Enter(p);
        }
    }
}

void emGordoWait_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void fn_emGordoFidget_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.gordo.loops_left = HSD_Randi(4) + 3;
}

void fn_emGordoFidget_Anim(EmWork* p) {
    HurtData_BeginInvincibility(p->coll);
    if (EventActor_JObjCheck(p) != 0) {
        p->kind_tail.gordo.loops_left--;
        if (p->kind_tail.gordo.loops_left <= 0) {
            p->ground_or_air = 1;
            Enemy_ClearAccelAndVelocity(p);
            EventActor_DisableRendering(p->gobj);
            Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
            p->kind_tail.gordo.timer = 0;
            HurtData_BeginInvincibility(p->coll);
        }
    }
}

void fn_emGordoFidget_PostColl(EmWork* p) {
    EnemyActor_FindNearestPlayerFOV(p, emCommonData->leash_range);
}

void emGordoSt_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    Enemy_Hide(p->gobj);
}

void emGordoSt_CopyAttr(EmWork* p) {
    *p->kind_work.gordoSt = *p->data->params.gordoSt;
}

void emGordoSt_ReloadParam(EmWork* p) {
    *p->kind_work.gordoSt = *p->data->params.gordoSt;
}

void emGordoSt_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emGordoStSpawn_Enter(EmWork* p) {
    p->ground_or_air = 1;
    EventActor_Hide(p);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emGordoStSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emGordoStWait_Enter(p);
    HurtData_BeginInvincibility(p->coll);
}

void emGordoStWait_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.gordo.timer = 0;
    HurtData_BeginInvincibility(p->coll);
}

void emGordoStWait_Anim(EmWork* p) {
    EmGordoStParams* prm = p->data->params.gordoSt;
    if (prm->timer_per_frame == 0) {
        if (EventActor_JObjCheck(p) != 0) {
            p->kind_tail.gordo.timer++;
        }
    } else {
        p->kind_tail.gordo.timer++;
    }
    if (p->kind_tail.gordo.timer >= prm->roll_frames) {
        p->kind_tail.gordo.timer = 0;
        if (HSD_Randi(100) < prm->roll_chance) {
            fn_emGordoStFidget_Enter(p);
        }
    }
}

void emGordoStWait_Coll(EmWork* p)
{
}

void fn_emGordoStFidget_Enter(EmWork* p) {
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    HurtData_BeginInvincibility(p->coll);
    p->kind_tail.gordo.loops_left = HSD_Randi(4);
}

void fn_emGordoStFidget_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p) != 0) {
        p->kind_tail.gordo.loops_left--;
        if (p->kind_tail.gordo.loops_left <= 0) {
            Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
            p->kind_tail.gordo.timer = 0;
            HurtData_BeginInvincibility(p->coll);
        }
    }
}

void fn_emGordoStFidget_Coll(EmWork* p)
{
}
