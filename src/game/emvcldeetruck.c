#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"
#include "game/hitcoll.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grcoll.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emVclDeeTruck_StateTable[] = {
    { 14, { NULL, NULL, NULL, emVclDeeTruck_CopyParentState } },
    { 15, { NULL, NULL, NULL, emVclDeeTruck_CopyParentState } },
    { 16, { NULL, NULL, NULL, emVclDeeTruck_CopyParentState } },
    { 17, { NULL, NULL, NULL, emVclDeeTruck_CopyParentState } },
};

EmKindDesc emVclDeeTruck_KindDesc = {
    emVclDeeTruck_StateTable, NULL, NULL, emVclDeeTruck_CopyAttr, emVclDeeTruck_ReloadParam, emVclDeeTruck_Free, emVclDeeTruck_FollowParent, NULL, NULL, fn_emVclDeeTruck_Resume,
};

void emVclDeeTruck_CopyAttr(EmWork* p) {
    *p->kind_work.vclDeeTruck = *p->data->params.vclDeeTruck;
}

void emVclDeeTruck_ReloadParam(EmWork* p) {
    *p->kind_work.vclDeeTruck = *p->data->params.vclDeeTruck;
}

void emVclDeeTruck_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void fn_emVclDeeTruck_Resume(EmWork* p) {
    emVclDeeTruck_FollowParent(p);
}

void emVclDeeTruck_FollowParent(EmWork* p) {
    f32 t = -Enemy_GetFrameRate(p->parent);
    Enemy_ActionStateChange(p, 0xE, t, 0, 0.0f, 0.0f);
    Enemy_SetJointAnimRate(p, 0, p->frame_rate = Enemy_GetFrameRate(p->parent));
    HurtData_BeginIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
    emVclDeeTruck_CopyParentState(p);
}

void fn_emVclDeeTruckAction_Enter(EmWork* p) {
    f32 t = -Enemy_GetFrameRate(p->parent);
    Enemy_ActionStateChange(p, 0xF, t, 0, 0.0f, 0.0f);
    Enemy_SetJointAnimRate(p, 0, p->frame_rate = Enemy_GetFrameRate(p->parent));
    emVclDeeTruck_CopyParentState(p);
}

void emVclDeeTruckLand_Enter(EmWork* p) {
    f32 t = -Enemy_GetFrameRate(p->parent);
    Enemy_ActionStateChange(p, 0x10, t, 0, 0.0f, 0.0f);
    Enemy_SetJointAnimRate(p, 0, p->frame_rate = Enemy_GetFrameRate(p->parent));
    emVclDeeTruck_CopyParentState(p);
}

void emVclDeeTruckLandAlt_Enter(EmWork* p) {
    f32 t = -Enemy_GetFrameRate(p->parent);
    Enemy_ActionStateChange(p, 0x11, t, 0, 0.0f, 0.0f);
    Enemy_SetJointAnimRate(p, 0, p->frame_rate = Enemy_GetFrameRate(p->parent));
    emVclDeeTruck_CopyParentState(p);
}

void emVclDeeTruck_CopyParentState(EmWork* p) {
    EmWork* q;
    if (p->parent != NULL) {
        q = (EmWork*)p->parent->user_data;
        p->dir = q->dir;
        p->up = q->up;
        Enemy_SetOrientation(p, (Vec3*)(&p->dir), (Vec3*)(&p->up));
        p->ground_offset = q->ground_offset;
        p->pos = q->pos;
    }
}

void fn_emTac_OnLandOrFall(EmWork* p)
{
}
