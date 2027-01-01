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
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSkipResultRetire2Intro(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.retire2.gobj[i];
    if (g != NULL) {
        JObj_SetFrameAndRate(g->hsd_obj, 0x32, 0.0f);
    }
}

static void mnResultRetire2Think(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnResultRetire2Panel* w;
    Vec3 pos;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetResultPos2Pos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultRetire2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.retire2, "ScMenResultRetire2_scene_models", 0);
}

void mnCreateResultRetire2(s8 slot) {
    MnSceneSet2* s = &mnGetGlobal()->result.retire2;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultRetire2Panel* w;
    Vec3 pos;

    if (s->gobj[slot] != NULL) {
        HSD_GObjFree(s->gobj[slot]);
        s->gobj[slot] = NULL;
    }
    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultRetire2Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 1.0f);
    w = mnAddElementData(gobj, 0x7C);
    w->slot = slot;
    mnGetResultPos2Pos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[slot] = gobj;
}

void mnDestroyResultRetire2(s8 i) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj** g = s->result.retire2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllResultRetire2(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        mnDestroyResultRetire2(i);
    }
}
