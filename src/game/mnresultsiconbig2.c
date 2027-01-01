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

void mnShowResultSiconbig2(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.siconbig2.gobj[i];
    if (g != NULL) {
        mnShowElement(g);
    }
}

void mnHideResultSiconbig2(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.siconbig2.gobj[i];
    if (g != NULL) {
        mnHideElement(g);
    }
}

void mnResultSiconbig2Think(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnResultSiconbig2Panel* w;
    Vec3 pos;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetResultBoard2SiconbigPos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultSiconbig2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.siconbig2, "ScMenResultSiconbig2_scene_models", 0);
}

void mnCreateResultSiconbig2(s8 slot, s8 icon, s8 color) {
    MnSceneSet4* s = &mnGetGlobal()->result.siconbig2;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultSiconbig2Panel* w;
    s8 f;
    Vec3 pos;

    if (icon != -1) {
        gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, mnResultSiconbig2Think, 1);
        if (icon == 0x12) {
            f = color + 0x14;
        } else if (icon == 0x13) {
            f = color + 0x1E;
        } else {
            f = icon;
        }
        mnAddAnim(jobj, *s->scene_models, f, 0.0f);
        w = mnAddElementData(gobj, 0xBD);
        w->slot = slot;
        w->icon = icon;
        w->color = color;
        mnGetResultBoard2SiconbigPos(slot, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        s->gobj[w->slot] = gobj;
    }
}

static inline void del(s8 i) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj** g = s->result.siconbig2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroyResultSiconbig2(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        del(i);
    }
}
