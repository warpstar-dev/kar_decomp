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
#include "game/lbarchive.h"

void mnShowResultKicon4(s8 i) {
    MnGlobal* m = mnGetGlobal();
    if (m->result.kicon4.gobj[i] != NULL) {
        mnShowElement(m->result.kicon4.gobj[i]);
    }
}

void mnHideResultKicon4(s8 i) {
    MnGlobal* m = mnGetGlobal();
    if (m->result.kicon4.gobj[i] != NULL) {
        mnHideElement(m->result.kicon4.gobj[i]);
    }
}

void mnResultKicon4Think(HSD_GObj* g) {
    HSD_JObj* jobj = g->hsd_obj;
    MnResultKicon4Panel* d = g->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResult4BoardKiconPos(d->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultKicon4SceneModels(void) {
    MnGlobal* d;
    d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.kicon4, "ScMenResultKicon4_scene_models", 0);
}

void mnCreateResultKicon4(s8 slot, s8 kind, s8 color) {
    MnPlySceneSet* s;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnResultKicon4Panel* d;
    Vec3 pos;

    s = &mnGetGlobal()->result.kicon4;
    if (slot < 2) {
        g = mnCreateGObj((*s->scene_models)->joint, 2, 0x1E);
    } else {
        g = mnCreateGObj((*s->scene_models)->joint, 1, 0x1E);
    }
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultKicon4Think, 1);
    mnAddAnim(jobj, *s->scene_models, color + kind * 10, 0.0f);
    d = mnAddElementData(g, 0x86);
    d->slot = slot;
    d->kind = kind;
    d->color = color;
    mnGetResult4BoardKiconPos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[slot] = g;
}

static inline void destroy(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->result.kicon4.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultKicon4(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
