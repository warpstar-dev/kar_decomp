#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/mnpanel.h"

void mnShowResultSiconbig(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.siconbig.gobj[0] != NULL) {
        mnShowElement(d->result.siconbig.gobj[0]);
    }
}

void mnHideResultSiconbig(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.siconbig.gobj[0] != NULL) {
        mnHideElement(d->result.siconbig.gobj[0]);
    }
}

void mnResultSiconbigThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultBoardSiconbigPos(&pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultSiconbigSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.siconbig, "ScMenResultSiconbig_scene_models", 0);
}

void mnCreateResultSiconbig(s8 icon, s8 color) {
    MnSceneSet4* s = &mnGetGlobal()->result.siconbig;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultSiconbigPanel* o;
    s8 n;
    Vec3 pos;

    if (icon != -1) {
        gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, mnResultSiconbigThink, 1);
        if (icon == 0x12) {
            n = color + 0x14;
        } else if (icon == 0x13) {
            n = color + 0x1E;
        } else {
            n = icon;
        }
        mnAddAnim(jobj, *s->scene_models, n, 0.0f);
        o = mnAddElementData(gobj, 0xBC);
        o->slot = 0;
        o->icon = icon;
        o->color = color;
        mnHideElement(gobj);
        mnGetResultBoardSiconbigPos(&pos);
        HSD_JObjSetTranslate(jobj, &pos);
        s->gobj[o->slot] = gobj;
    }
}

static inline void kill(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->result.siconbig.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultSiconbig(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        kill(i);
    }
}
