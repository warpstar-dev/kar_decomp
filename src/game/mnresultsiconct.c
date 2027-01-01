#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnShowResultSiconCt(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->resultct.sicon.gobj[i] != NULL) {
        mnShowElement(t->resultct.sicon.gobj[i]);
    }
}

void mnResultSiconCtThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultCtSiconPanel* w = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultAllrankCtSiconPos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultSiconCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.sicon, "ScMenResultSiconCt_scene_models", 0);
}

void mnCreateResultSiconCt(s8 icon, s8 slot)
{
    MnPlySceneSet* g;
    HSD_GObj* obj;
    HSD_JObj* jobj;
    MnResultCtSiconPanel* info;
    Vec3 pos;
    Vec3 scale;

    g = &mnGetGlobal()->resultct.sicon;
    if (icon == -1) {
        return;
    }
    obj = (HSD_GObj*)mnCreateGObj((*g->scene_models)->joint, 2, 0);
    jobj = obj->hsd_obj;
    HSD_GObj_SetupProc((HSD_GObj*)obj, mnResultSiconCtThink, 1);
    mnAddAnim(jobj, *g->scene_models, icon, 0.0f);
    info = mnAddElementData((HSD_GObj*)obj, 0x8F);
    info->slot = slot;
    info->icon = icon;
    mnGetResultAllrankCtSiconPos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    mnGetResultAllrankCtSiconScale(slot, &scale);
    HSD_JObjSetScale(jobj, &scale);
    mnHideElement((HSD_GObj*)obj);
    g->gobj[slot] = obj;
}

static inline void destroy(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->resultct.sicon.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultSiconCt(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
