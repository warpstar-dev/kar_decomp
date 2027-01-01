#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"

void mnShowResultSiconbig4(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->result.siconbig4.gobj[i] != NULL) {
        mnShowElement(t->result.siconbig4.gobj[i]);
    }
}

void mnHideResultSiconbig4(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->result.siconbig4.gobj[i] != NULL) {
        mnHideElement(t->result.siconbig4.gobj[i]);
    }
}

void mnResultSiconbig4Think(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultSiconbig4Panel* w = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResult4BoardSiconbigPos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultSiconbig4SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.siconbig4, "ScMenResultSiconbig4_scene_models", 0);
}

void mnCreateResultSiconbig4(s8 slot, s8 kind, s8 color) {
    MnSceneSet4* s = &mnGetGlobal()->result.siconbig4;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultSiconbig4Panel* w;
    s8 frame;
    MnResultSiconbig4Panel* t;
    Vec3 pos;

    if (kind == -1) {
        return;
    }
    if (slot < 2) {
        gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0x1E);
    } else {
        gobj = mnCreateGObj((*s->scene_models)->joint, 1, 0x1E);
    }
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultSiconbig4Think, 1);
    if (kind == 0x12) {
        frame = color + 0x14;
    } else if (kind == 0x13) {
        frame = color + 0x1E;
    } else {
        frame = kind;
    }
    mnAddAnim(jobj, *s->scene_models, frame, 0.0f);
    w = mnAddElementData(gobj, 0xBE);
    w->slot = slot;
    w->icon = kind;
    w->color = color;
    mnGetResult4BoardSiconbigPos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);

    s->gobj[slot] = gobj;
}

static inline void clear(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->result.siconbig4.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroyResultSiconbig4(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        clear(i);
    }
}
