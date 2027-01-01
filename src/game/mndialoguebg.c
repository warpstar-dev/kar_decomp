#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "msl/math.h"
#include "game/lbvector.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "msl/math_inline.h"
#include "sysdolphin/baselib/jobj.h"

/* Dialogue background panel. File name from its assert string "mndialoguebg.c". */

void fn_mndialoguebg_GetCursorPos(s8 idx, Vec3* out) {
    HSD_GObj* g;
    MnDialogueBgPanel* w;
    HSD_JObj* jobj;

    g = mnGetGlobal()->dialogue.bg.gobj[0];
    if (g != NULL) {
        w = g->user_data;
        jobj = w->jobj[idx];
        HSD_JObjGetTranslation(jobj, out);
    }
}

f32 mndialoguebg_GetMessageBoxWidth(void) {
    Vec3 a;
    Vec3 b;

    mndialoguebg_ProjectMessageBoxOrigin(&a);
    mndialoguebg_ProjectMessageBoxRightEdge(&b);
    return fabs(b.x - a.x);
}

f32 mndialoguebg_GetMessageBoxHeight(void) {
    Vec3 a;
    Vec3 b;

    mndialoguebg_ProjectMessageBoxOrigin(&a);
    mndialoguebg_ProjectMessageBoxBottomEdge(&b);
    return fabs(b.y - a.y);
}

static inline void project(Vec3* pos, Vec3* out) {
    HSD_GObj* g = mnGetGlobal()->camera;
    if (g != NULL) {
        (u32)lbvector_ProjectWorldToScreen(g->hsd_obj, pos, out, 0);
    } else {
        __assert("mndialoguebg.c", 0x3E, "0");
    }
}

void mndialoguebg_ProjectMessageBoxOrigin(Vec3* out) {
    HSD_GObj* g;
    MnDialogueBgPanel* w;
    HSD_JObj* jobj;
    Vec3 pos;

    g = mnGetGlobal()->dialogue.bg.gobj[0];
    if (g != NULL) {
        w = g->user_data;
        jobj = w->jobj[2];
        HSD_JObjGetTranslation(jobj, &pos);
        project(&pos, out);
    }
}

void mndialoguebg_ProjectMessageBoxRightEdge(Vec3* out) {
    HSD_GObj* g;
    MnDialogueBgPanel* w;
    HSD_JObj* jobj;
    Vec3 pos;

    g = mnGetGlobal()->dialogue.bg.gobj[0];
    if (g != NULL) {
        w = g->user_data;
        jobj = w->jobj[3];
        HSD_JObjGetTranslation(jobj, &pos);
        project(&pos, out);
    }
}

void mndialoguebg_ProjectMessageBoxBottomEdge(Vec3* out) {
    HSD_GObj* g;
    MnDialogueBgPanel* w;
    HSD_JObj* jobj;
    Vec3 pos;

    g = mnGetGlobal()->dialogue.bg.gobj[0];
    if (g != NULL) {
        w = g->user_data;
        jobj = w->jobj[4];
        HSD_JObjGetTranslation(jobj, &pos);
        project(&pos, out);
    }
}

f32 mndialoguebg_GetChoiceBoxWidth(void) {
    Vec3 a;
    Vec3 b;

    mndialoguebg_ProjectFirstChoiceBoxOrigin(&a);
    mndialoguebg_ProjectFirstChoiceBoxRightEdge(&b);
    return fabs(b.x - a.x);
}

f32 mndialoguebg_GetChoiceBoxHeight(void) {
    Vec3 a;
    Vec3 b;

    mndialoguebg_ProjectFirstChoiceBoxOrigin(&a);
    mndialoguebg_ProjectFirstChoiceBoxBottomEdge(&b);
    return fabs(b.y - a.y);
}

void mndialoguebg_ProjectFirstChoiceBoxOrigin(Vec3* out) {
    HSD_GObj* g;
    MnDialogueBgPanel* w;
    HSD_JObj* jobj;
    Vec3 pos;

    g = mnGetGlobal()->dialogue.bg.gobj[0];
    if (g != NULL) {
        w = g->user_data;
        jobj = w->jobj[5];
        HSD_JObjGetTranslation(jobj, &pos);
        project(&pos, out);
    }
}

void mndialoguebg_ProjectFirstChoiceBoxRightEdge(Vec3* out) {
    HSD_GObj* g;
    MnDialogueBgPanel* w;
    HSD_JObj* jobj;
    Vec3 pos;

    g = mnGetGlobal()->dialogue.bg.gobj[0];
    if (g != NULL) {
        w = g->user_data;
        jobj = w->jobj[6];
        HSD_JObjGetTranslation(jobj, &pos);
        project(&pos, out);
    }
}

void mndialoguebg_ProjectFirstChoiceBoxBottomEdge(Vec3* out) {
    HSD_GObj* g;
    MnDialogueBgPanel* w;
    HSD_JObj* jobj;
    Vec3 pos;

    g = mnGetGlobal()->dialogue.bg.gobj[0];
    if (g != NULL) {
        w = g->user_data;
        jobj = w->jobj[9];
        HSD_JObjGetTranslation(jobj, &pos);
        project(&pos, out);
    }
}

void mndialoguebg_ProjectSecondChoiceBoxOrigin(Vec3* out) {
    HSD_GObj* g;
    MnDialogueBgPanel* w;
    HSD_JObj* jobj;
    Vec3 pos;

    g = mnGetGlobal()->dialogue.bg.gobj[0];
    if (g != NULL) {
        w = g->user_data;
        jobj = w->jobj[8];
        HSD_JObjGetTranslation(jobj, &pos);
        project(&pos, out);
    }
}

void mnDialogueBgThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadDialogueBgSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetDialogueArchive(), &d->dialogue.bg, "ScMenDialogueBg_scene_models", 0);
}

void mnCreateDialogueBg(void) {
    MnGlobal* p;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnDialogueBgPanel* d;

    p = mnGetGlobal();
    gobj = mnCreateElementGObj((*p->dialogue.bg.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnDialogueBgThink, 1);
    mnAddAnim(jobj, *p->dialogue.bg.scene_models, 0.0f, 1.0f);
    d = mnAddElementData(gobj, 0xBA);
    d->jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
    d->jobj[1] = GObj_GetJObjAtIndex(gobj, 2);
    d->jobj[2] = GObj_GetJObjAtIndex(gobj, 3);
    d->jobj[3] = GObj_GetJObjAtIndex(gobj, 4);
    d->jobj[4] = GObj_GetJObjAtIndex(gobj, 5);
    d->jobj[5] = GObj_GetJObjAtIndex(gobj, 6);
    d->jobj[6] = GObj_GetJObjAtIndex(gobj, 7);
    d->jobj[7] = GObj_GetJObjAtIndex(gobj, 8);
    d->jobj[8] = GObj_GetJObjAtIndex(gobj, 9);
    d->jobj[9] = GObj_GetJObjAtIndex(gobj, 10);
    p->dialogue.bg.gobj[0] = gobj;
}

void mnDestroyDialogueBg(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->dialogue.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->dialogue.bg.gobj[0]);
        d->dialogue.bg.gobj[0] = NULL;
    }
}
