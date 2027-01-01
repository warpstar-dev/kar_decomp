#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"

void ifShowKeyLever(s32 i) {
    IfWork* w = ifGetWork();
    if (w->keylever.gobj[i] != NULL) {
        ifSetVisible(w->keylever.gobj[i]);
    }
}

void ifHideKeyLever(s32 i) {
    IfWork* w = ifGetWork();
    if (w->keylever.gobj[i] != NULL) {
        ifSetHidden(w->keylever.gobj[i]);
    }
}

static void ifKeyLeverThink(HSD_GObj* o) {
    s32 idx;
    HSD_JObj* jobj;

    ifGetWork();
    jobj = GET_JOBJ(o);
    idx = ((IfData*)o->user_data)->player;
    HSD_JObjAnimAll(jobj);
    if (JObj_IsAnimPlaying(jobj) == 0) {
        HSD_JObjReqAnimAll(jobj, 0.0f);
    }
    if (plIsShowKeylever(idx) == 0) {
        ifDestroyKeyLever(idx);
    }
}

void ifLoadKeyLeverSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->keylever, "ScInfKeyLever_scene_models", 0);
}

void ifCreateKeyLever(s32 a, s32 idx)
{
    IfWork* w = ifGetWork();
    IfPlySceneSet* s = &w->keylever;
    if (s->gobj[idx] != NULL) {
        return;
    }
    if (a >= 4 || idx >= 4) {
        return;
    }
    {
        HSD_GObj* obj = ifCreatePlayerGObj(idx, (*s->scene_models)->joint);
        HSD_JObj* jobj = obj->hsd_obj;
        IfData* f;
        HSD_GObj_SetupProc(obj, ifKeyLeverThink, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 1.0f);
        f = ifAddData(obj, 0x1B, a, idx);
        f->shown = ((IfData*)w->citystats_gobj[idx]->user_data)->shown;
        s->gobj[idx] = obj;
    }
}

void ifDestroyKeyLever(s32 i) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + i * 4);
    if (w->keylever.gobj[0] != NULL) {
        ifDestroyGObj(w->keylever.gobj[0]);
        w->keylever.gobj[0] = NULL;
    }
}

void ifDestroyAllKeyLever(void) {
    s32 i;

    ifGetWork();
    for (i = 0; i < 4; i++) {
        ifDestroyKeyLever(i);
    }
}
