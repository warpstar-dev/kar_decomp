#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"
#include "game/hitcoll.h"
#include "sysdolphin/baselib/gobjtypes.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emVclSword_StateTable[] = {
    { 14, { NULL, NULL, NULL, emVclSword_CopyParentState } },
    { 14, { NULL, NULL, NULL, emVclSword_CopyParentState } },
    { 14, { NULL, NULL, NULL, emVclSword_CopyParentState } },
};

EmKindDesc emVclSword_KindDesc = {
    emVclSword_StateTable, NULL, NULL, emVclSword_CopyAttr, emVclSword_ReloadParam, emVclSword_Free, emVclSword_FollowParent, NULL, NULL, fn_emVclSword_Resume,
};

void emVclSword_CopyAttr(EmWork* p) {
    *p->kind_work.vclSword = *p->data->params.vclSword;
}

void emVclSword_ReloadParam(EmWork* p) {
    *p->kind_work.vclSword = *p->data->params.vclSword;
}

void emVclSword_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void fn_emVclSword_Resume(EmWork* p) {
    emVclSword_FollowParent(p);
}

void emVclSword_FollowParent(EmWork* p) {
    f32 t = -Enemy_GetFrameRate(p->parent);
    Enemy_ActionStateChange(p, 0xE, t, 0, 0.0f, 0.0f);
    Enemy_SetJointAnimRate(p, 0, p->frame_rate = Enemy_GetFrameRate(p->parent));
    HurtData_BeginIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
    emVclSword_CopyParentState(p);
}

void emVclSwordChase_Enter(EmWork* p) {
    f32 t = -Enemy_GetFrameRate(p->parent);
    Enemy_ActionStateChange(p, 0xF, t, 0, 0.0f, 0.0f);
    Enemy_SetJointAnimRate(p, 0, p->frame_rate = Enemy_GetFrameRate(p->parent));
    emVclSword_CopyParentState(p);
}

void emVclSword_CopyParentState(EmWork* p) {
    if (p->parent != NULL) {
        EmWork* o = (EmWork*)p->parent->user_data;
        p->dir = o->dir;
        p->up = o->up;
        Enemy_SetOrientation(p, (Vec3*)(&p->dir), (Vec3*)(&p->up));
        p->ground_offset = o->ground_offset;
        p->pos = o->pos;
    }
}
