#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"

void mnResultSicon2Think(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnResultSicon2Panel* w;
    Vec3 pos;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetResultAllrank2SiconPos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultSicon2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.sicon2, "ScMenResultSicon2_scene_models", 0);
}

void mnCreateResultSicon2(s8 icon, s8 slot) {
    MnPlySceneSet* s = &mnGetGlobal()->result.sicon2;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultSicon2Panel* w;
    Vec3 pos;
    Vec3 scl;

    if (icon != -1) {
        gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, mnResultSicon2Think, 1);
        mnAddAnim(jobj, *s->scene_models, icon, 0.0f);
        w = mnAddElementData(gobj, 0x78);
        w->slot = slot;
        w->icon = icon;
        mnGetResultAllrank2SiconPos(slot, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        mnGetResultAllrank2SiconScale(slot, &scl);
        HSD_JObjSetScale(jobj, &scl);
        s->gobj[slot] = gobj;
    }
}

static inline void del(s8 i) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj** g = s->result.sicon2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroyResultSicon2(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        del(i);
    }
}
