#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnSkipResultRetire4Intro(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.retire4.gobj[i];
    if (g != NULL) {
        JObj_SetFrameAndRate(g->hsd_obj, 0x32, 0.0f);
    }
}

static void mnResultRetire4Think(HSD_GObj* g) {
    HSD_JObj* jobj = g->hsd_obj;
    MnResultRetire4Panel* d = g->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultPos4Pos(d->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultRetire4SceneModels(void) {
    MnGlobal* d;
    d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.retire4, "ScMenResultRetire4_scene_models", 0);
}

void mnCreateResultRetire4(s8 slot) {
    MnPlySceneSet* s = &mnGetGlobal()->result.retire4;
    MnPlySceneSet* t = (MnPlySceneSet*)((u8*)s + slot * 4);
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultRetire4Panel* w;
    Vec3 pos;

    if (t->gobj[0] != NULL) {
        HSD_GObjFree(t->gobj[0]);
        t->gobj[0] = NULL;
    }
    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0x1E);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultRetire4Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 1.0f);
    w = mnAddElementData(gobj, 0x88);
    w->slot = slot;
    mnGetResultPos4Pos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    t->gobj[0] = gobj;
}

void mnDestroyResultRetire4(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->result.retire4.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllResultRetire4(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroyResultRetire4(i);
    }
}
