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

void mnShowResultKicon2Board(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.kicon2.gobj[i + 4];
    if (g != NULL) {
        mnShowElement(g);
    }
}

void mnHideResultKicon2Board(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.kicon2.gobj[i + 4];
    if (g != NULL) {
        mnHideElement(g);
    }
}

void mnResultKicon2BoardThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnResultKicon2Panel* w;
    Vec3 pos;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetResultBoard2KiconPos(w->slot - 4, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnResultKicon2AllrankThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnResultKicon2Panel* w;
    Vec3 pos;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetResultAllrank2KiconPos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultKicon2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.kicon2, "ScMenResultKicon2_scene_models", 0);
}

void mnCreateResultKicon2Board(s8 i, s8 kind, s8 color) {
    MnSceneSet6* s = &mnGetGlobal()->result.kicon2;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultKicon2Panel* w;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultKicon2BoardThink, 1);
    mnAddAnim(jobj, *s->scene_models, color + kind * 10, 0.0f);
    w = mnAddElementData(gobj, 0x79);
    w->slot = i + 4;
    w->kind = kind;
    w->color = color;
    mnGetResultBoard2KiconPos(i, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[w->slot] = gobj;
}

void mnCreateResultKicon2Allrank(s8 kind, s8 slot, s8 color) {
    MnSceneSet6* s = &mnGetGlobal()->result.kicon2;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultKicon2Panel* w;
    Vec3 pos;
    Vec3 scl;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultKicon2AllrankThink, 1);
    mnAddAnim(jobj, *s->scene_models, kind, 0.0f);
    w = mnAddElementData(gobj, 0x79);
    w->slot = slot;
    w->kind = kind;
    w->color = color;
    JObj_SetFrameAndRate(jobj, color + kind * 10, 0.0f);
    mnGetResultAllrank2KiconPos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    mnGetResultAllrank2KiconScale(slot, &scl);
    HSD_JObjSetScale(jobj, &scl);
    s->gobj[slot] = gobj;
}

static inline void del(s8 i) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj** g = s->result.kicon2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroyResultKicon2(void) {
    s32 i;
    for (i = 0; i < 6; i++) {
        del(i);
    }
}
