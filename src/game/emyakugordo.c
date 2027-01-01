#include "types.h"
#include "game/emwork.h"
#include "game/hitcoll.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emYakuGordo_StateTable[] = {
    { -1, { emYakuGordoSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emYakuGordoWait_Anim, NULL, NULL, NULL } },
};

EmKindDesc emYakuGordo_KindDesc = {
    emYakuGordo_StateTable, NULL, emYakuGordo_Create, emYakuGordo_CopyAttr, emYakuGordo_ReloadParam, emYakuGordo_Free, emYakuGordoSpawn_Enter, NULL, NULL, NULL,
};

void emYakuGordo_Create(EmWork* p) {
    Enemy_Hide(p->gobj);
}

void emYakuGordo_CopyAttr(EmWork* p) {
    *p->kind_work.yakuGordo = *p->data->params.yakuGordo;
}

void emYakuGordo_ReloadParam(EmWork* p) {
    *p->kind_work.yakuGordo = *p->data->params.yakuGordo;
}

void emYakuGordo_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emYakuGordoSpawn_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    EventActor_Hide(p);
    HurtData_BeginIntangibility(p->coll);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
}

void emYakuGordoSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    emYakuGordoWait_Enter(p);
}

void emYakuGordoWait_Enter(EmWork* p) {
    f32 s;
    p->ground_or_air = 0;
    Enemy_ClearAccelAndVelocity(p);
    EventActor_DisableRendering(p->gobj);
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    s = p->attr.ground_offset;
    p->pos.x = p->up.x * s + p->pos_initial.x;
    p->pos.y = p->up.y * s + p->pos_initial.y;
    p->pos.z = p->up.z * s + p->pos_initial.z;
}

void emYakuGordoWait_Anim(EmWork* p)
{
}
