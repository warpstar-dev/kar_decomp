#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"
#include "game/hitcoll.h"
#include "sysdolphin/baselib/gobjtypes.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emVclBroom_StateTable[] = {
    { 14, { NULL, NULL, NULL, EventActor_CopyParentState } },
    { 14, { NULL, NULL, NULL, EventActor_CopyParentState } },
};

EmKindDesc emVclBroom_KindDesc = {
    emVclBroom_StateTable, NULL, NULL, emVclBroom_CopyAttr, emVclBroom_ReloadParam, emVclBroom_Free, emVclBroom_FollowParent, NULL, NULL, fn_emVclBroom_Resume,
};

void emVclBroom_CopyAttr(EmWork* p) {
    *p->kind_work.vclBroom = *p->data->params.vclBroom;
}

void emVclBroom_ReloadParam(EmWork* p) {
    *p->kind_work.vclBroom = *p->data->params.vclBroom;
}

void emVclBroom_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void fn_emVclBroom_Resume(EmWork* p) {
    emVclBroom_FollowParent(p);
}

void emVclBroom_FollowParent(EmWork* p) {
    f32 t = -Enemy_GetFrameRate(p->parent);
    Enemy_ActionStateChange(p, 0xE, t, 0, 0.0f, 0.0f);
    Enemy_SetJointAnimRate(p, 0, p->frame_rate = Enemy_GetFrameRate(p->parent));
    HurtData_BeginIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
    EventActor_CopyParentState(p);
}

void fn_emVclBroomFall_Enter(EmWork* p) {
    f32 t = -Enemy_GetFrameRate(p->parent);
    Enemy_ActionStateChange(p, 0xF, t, 0, 0.0f, 0.0f);
    Enemy_SetJointAnimRate(p, 0, p->frame_rate = Enemy_GetFrameRate(p->parent));
    EventActor_CopyParentState(p);
}

void EventActor_CopyParentState(EmWork* p) {
    HSD_GObj* g = p->parent;
    if (g != NULL) {
        EmWork* o = (EmWork*)g->user_data;
        p->dir = o->dir;
        p->up = o->up;
        Enemy_SetOrientation(p, (Vec3*)(&p->dir), (Vec3*)(&p->up));
        p->ground_offset = o->ground_offset;
        p->pos = o->pos;
    }
}
