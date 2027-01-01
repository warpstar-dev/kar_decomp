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

void mnResultReady2Think(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnResultReady2Panel* w;
    Vec3 pos;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetResultPos2Pos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultReady2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.ready2, "ScMenResultReady2_scene_models", 0);
}

void mnCreateResultReady2(s8 slot) {
    MnSceneSet2* s = &mnGetGlobal()->result.ready2;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultReady2Panel* w;
    Vec3 pos;

    if (s->gobj[slot] != NULL) {
        HSD_GObjFree(s->gobj[slot]);
        s->gobj[slot] = NULL;
    }
    gobj = mnCreateGObj((*s->scene_models)->joint, 4, 0x50);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultReady2Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 1.0f);
    w = mnAddElementData(gobj, 0x76);
    w->slot = slot;
    mnGetResultPos2Pos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[slot] = gobj;
}

void mnDestroyResultReady2(s8 i) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj** g = s->result.ready2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllResultReady2(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        mnDestroyResultReady2(i);
    }
}
