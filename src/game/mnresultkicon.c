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
#include "game/mnpanel.h"
#include "game/lbarchive.h"

void mnShowResultKiconBoard(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.kicon.gobj[4] != NULL) {
        mnShowElement(d->result.kicon.gobj[4]);
    }
}

void mnHideResultKiconBoard(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.kicon.gobj[4] != NULL) {
        mnHideElement(d->result.kicon.gobj[4]);
    }
}

void mnResultKiconBoardThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultBoardKiconPos(&pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnResultKiconAllrankThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultKiconPanel* d = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultAllrankKiconPos(d->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultKiconSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.kicon.scene_models, "ScMenResultKicon_scene_models", 0);
}

void mnCreateResultKiconBoard(s8 kind, s8 color) {
    MnSceneSet5* s = &mnGetGlobal()->result.kicon;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultKiconPanel* o;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultKiconBoardThink, 1);
    mnAddAnim(jobj, *s->scene_models, color + kind * 10, 0.0f);
    o = mnAddElementData(gobj, 0x6E);
    o->slot = 4;
    o->kind = kind;
    o->color = color;
    mnGetResultBoardKiconPos(&pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[o->slot] = gobj;
}

void mnCreateResultKiconAllrank(s8 kind, s8 slot, s8 color) {
    MnSceneSet5* s = &mnGetGlobal()->result.kicon;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultKiconPanel* o;
    Vec3 pos;
    Vec3 scale;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultKiconAllrankThink, 1);
    mnAddAnim(jobj, *s->scene_models, kind, 0.0f);
    o = mnAddElementData(gobj, 0x6E);
    o->slot = slot;
    o->kind = kind;
    o->color = color;
    JObj_SetFrameAndRate(jobj, color + kind * 10, 0.0f);
    mnGetResultAllrankKiconPos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    mnGetResultAllrankKiconScale(slot, &scale);
    HSD_JObjSetScale(jobj, &scale);
    s->gobj[slot] = gobj;
}

static inline void kill(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->result.kicon.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultKicon(void) {
    s32 i;
    for (i = 0; i < 5; i++) {
        kill(i);
    }
}
