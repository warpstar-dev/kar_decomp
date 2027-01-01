#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnShowResultKiconCtBoard(s8 i) {
    MnGlobal* m = mnGetGlobal();
    if (m->resultct.kicon.gobj[i + 4] != NULL) {
        mnShowElement(m->resultct.kicon.gobj[i + 4]);
    }
}

void mnShowResultKiconCt(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->resultct.kicon.gobj[i] != NULL) {
        mnShowElement(t->resultct.kicon.gobj[i]);
    }
}

void mnHideResultKiconCtBoard(s8 i) {
    MnGlobal* m = mnGetGlobal();
    if (m->resultct.kicon.gobj[i + 4] != NULL) {
        mnHideElement(m->resultct.kicon.gobj[i + 4]);
    }
}

void mnResultKiconCtBoardThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultCtKiconPanel* w = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    if (w->mode <= 1) {
        mnGetResultBoardCtKiconPos(&pos);
    } else if (w->mode == 2) {
        mnGetResultBoard2CtKiconPos(w->idx - 4, &pos);
    } else {
        mnGetResultBoard4CtKiconPos(w->idx - 4, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnResultKiconCtAllrankThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultCtKiconPanel* w = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultAllrankCtKiconPos(w->idx, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultKiconCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.kicon, "ScMenResultKiconCt_scene_models", 0);
}

static inline BOOL jobjMtxIsDirty(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x25D, "jobj");
    }
    return !(jobj->flags & 0x800000) && (jobj->flags & 0x40);
}

static inline void jobjSetMtxDirty(HSD_JObj* jobj)
{
    if (jobj != NULL && !jobjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

static inline void jobjSetTranslate(HSD_JObj* jobj, Vec3* t)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    jobj->translate = *t;
    if (!(jobj->flags & 0x02000000)) {
        jobjSetMtxDirty(jobj);
    }
}

void mnCreateResultKiconCtBoard(s8 idx, s8 mode, s8 kind, s8 color) {
    MnSceneSet8* s = &mnGetGlobal()->resultct.kicon;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultCtKiconPanel* info;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultKiconCtBoardThink, 1);
    mnAddAnim(jobj, *s->scene_models, kind * 10 + color, 0.0f);
    info = mnAddElementData(gobj, 0x90);
    info->idx = idx + 4;
    info->mode = mode;
    info->kind = kind;
    info->color = color;
    mnHideElement(gobj);
    if (mode <= 1) {
        mnGetResultBoardCtKiconPos(&pos);
    } else if (mode == 2) {
        mnGetResultBoard2CtKiconPos(idx, &pos);
    } else {
        mnGetResultBoard4CtKiconPos(idx, &pos);
    }
    jobjSetTranslate(jobj, &pos);
    s->gobj[info->idx] = gobj;
}

void mnCreateResultKiconCtAllrank(s8 kind, s8 idx, s8 color) {
    Vec3 trans;
    Vec3 scale;
    MnSceneSet8* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultCtKiconPanel* info;

    s = &mnGetGlobal()->resultct.kicon;
    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultKiconCtAllrankThink, 1);
    mnAddAnim(jobj, *s->scene_models, kind, 0.0f);
    info = mnAddElementData(gobj, 0x90);
    info->idx = idx;
    info->kind = kind;
    info->color = color;
    mnHideElement(gobj);
    JObj_SetFrameAndRate(jobj, color + kind * 10, 0.0f);
    mnGetResultAllrankCtKiconPos(idx, &trans);
    HSD_JObjSetTranslate(jobj, &trans);
    mnGetResultAllrankCtKiconScale(idx, &scale);
    HSD_JObjSetScale(jobj, &scale);
    s->gobj[idx] = gobj;
}

static inline void destroy(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->resultct.kicon.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultKiconCt(void) {
    s32 i;
    for (i = 0; i < 8; i++) {
        destroy(i);
    }
}
