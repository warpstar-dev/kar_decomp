#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnGetResultPosCtLabelPos(s8 i, Vec3* out) {
    HSD_GObj* g = mnGetGlobal()->resultct.pos.gobj[0];
    if (g != NULL) {
        MnResultCtPosPanel* d = g->user_data;
        *out = d->var_label_pos[i];
    }
}

void mnGetResultPosCtPos(s8 idx, Vec3* out) {
    HSD_GObj* gobj = mnGetGlobal()->resultct.pos.gobj[0];
    Vec3* v;

    if (gobj != NULL) {
        v = ((MnResultCtPosPanel*)gobj->user_data)->pos;
        *out = v[idx];
    }
}

static inline void upd(MnResultCtPosPanel* d)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(d->jobjs[i], NULL, &d->pos[i]);
    }
    for (i = 0; i < 2; i++) {
        JObj_GetWorldPosition(d->var_label_jobj[i], NULL, &d->var_label_pos[i]);
    }
}
void mnResultPosCtThink(HSD_GObj* gobj)
{
    HSD_JObjAnimAll(gobj->hsd_obj);
    upd(gobj->user_data);
}

void mnLoadResultPosCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.pos, "ScMenResultPosCt_scene_models", 0);
}

void mnCreateResultPosCt(void) {
    HSD_GObj* gobj;
    HSD_JObj* hsd;
    MnGlobal* m;
    MnResultCtPosPanel* d;

    m = mnGetGlobal();
    gobj = mnCreateGObj((*m->resultct.pos.scene_models)->joint, 2, 0);
    hsd = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultPosCtThink, 1);
    mnAddAnim(hsd, *m->resultct.pos.scene_models, 0.0f, 1.0f);
    d = (MnResultCtPosPanel*)mnAddElementData(gobj, 0x92);
    d->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    d->jobjs[1] = GObj_GetJObjAtIndex(gobj, 4);
    d->jobjs[2] = GObj_GetJObjAtIndex(gobj, 5);
    d->jobjs[3] = GObj_GetJObjAtIndex(gobj, 6);
    d->var_label_jobj[0] = GObj_GetJObjAtIndex(gobj, 2);
    d->var_label_jobj[1] = GObj_GetJObjAtIndex(gobj, 3);
    m->resultct.pos.gobj[0] = gobj;
    d = gobj->user_data;
    upd(d);
}

void mnDestroyResultPosCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultct.pos.gobj[0] != NULL) {
        HSD_GObjFree(d->resultct.pos.gobj[0]);
        d->resultct.pos.gobj[0] = NULL;
    }
}
