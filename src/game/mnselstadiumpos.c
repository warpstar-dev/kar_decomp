#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"

void mnGetSelstadiumPosPos(s8 idx, Vec3* out) {
    HSD_GObj* gobj = mnGetGlobal()->selstadium.pos.gobj[0];
    Vec3* v;

    if (gobj != NULL) {
        v = ((MnSelstadiumPosPanel*)gobj->user_data)->pos;
        *out = v[idx];
    }
}

static inline void updatePositions(HSD_GObj* gobj) {
    s32 i;
    MnSelstadiumPosPanel* d = gobj->user_data;
    for (i = 0; i < 8; i++) {
        JObj_GetWorldPosition(d->jobjs[i], NULL, &d->pos[i]);
    }
}
void mnSelstadiumPosThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
    updatePositions(gobj);
}

void mnLoadSelstadiumPosSceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelstadiumArchive(), &p->selstadium.pos, "ScMenSelstadiumPos_scene_models", 0);
}

void mnCreateSelstadiumPos(void) {
    MnGlobal* p;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelstadiumPosPanel* d;

    p = mnGetGlobal();
    gobj = mnCreateElementGObj((*p->selstadium.pos.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelstadiumPosThink, 1);
    mnAddAnim(jobj, *p->selstadium.pos.scene_models, 0.0f, 1.0f);
    d = mnAddElementData(gobj, 0x1C);
    d->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    d->jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
    d->jobjs[2] = GObj_GetJObjAtIndex(gobj, 3);
    d->jobjs[3] = GObj_GetJObjAtIndex(gobj, 4);
    d->jobjs[4] = GObj_GetJObjAtIndex(gobj, 5);
    d->jobjs[5] = GObj_GetJObjAtIndex(gobj, 6);
    d->jobjs[6] = GObj_GetJObjAtIndex(gobj, 7);
    d->jobjs[7] = GObj_GetJObjAtIndex(gobj, 8);
    updatePositions(gobj);
    p->selstadium.pos.gobj[0] = gobj;
}

void mnDestroySelstadiumPos(void) {
    MnGlobal* p = mnGetGlobal();
    if (p->selstadium.pos.gobj[0] != NULL) {
        HSD_GObjFree(p->selstadium.pos.gobj[0]);
        p->selstadium.pos.gobj[0] = NULL;
    }
}
