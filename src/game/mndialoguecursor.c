#include "types.h"
#include "dolphin/mtxtypes.h"
#include <sysdolphin/baselib/jobj.h>
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"

/* The dialogue menu's cursors (MnGlobal.dialogue.cursor). */

void mnDeselectDialogueCursor(s32 i) {
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnGlobal* d;
    HSD_GObj** c;

    d = mnGetGlobal();
    c = d->dialogue.cursor.gobj;
    g = c[i];
    if (g != NULL) {
        jobj = g->hsd_obj;
        HSD_JObjReqAnimAll(jobj, 0.0f);
        HSD_JObjAnim(jobj);
    }
}

void mnSelectDialogueCursor(s32 i) {
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnGlobal* d;
    HSD_GObj** c;

    d = mnGetGlobal();
    c = d->dialogue.cursor.gobj;
    g = c[i];
    if (g != NULL) {
        jobj = g->hsd_obj;
        HSD_JObjReqAnimAll(jobj, 1.0f);
        HSD_JObjAnim(jobj);
    }
}

void mnAlignDialogueCursorsToBg(void) {
    MnSceneSet2* s;
    HSD_JObj* jobj;
    s32 i;
    HSD_GObj* g;
    Vec3 pos;

    MnGlobal* d = mnGetGlobal();
    i = 0;
    s = &d->dialogue.cursor;
    for (; i < 2; i++) {
        g = s->gobj[i];
        if (g != NULL) {
            jobj = g->hsd_obj;
            fn_mndialoguebg_GetCursorPos(i, &pos);
            HSD_JObjSetTranslate(jobj, &pos);
        }
    }
}

void mnShowDialogueCursor(s32 i) {
    MnGlobal* w = mnGetGlobal();
    if (w->dialogue.cursor.gobj[i] != NULL) {
        mnShowElement(w->dialogue.cursor.gobj[i]);
    }
}

void mnHideDialogueCursor(s32 i) {
    MnGlobal* w = mnGetGlobal();
    if (w->dialogue.cursor.gobj[i] != NULL) {
        mnHideElement(w->dialogue.cursor.gobj[i]);
    }
}

void mnDialogueCursorThink(HSD_GObj* gobj)
{
}

void mnLoadDialogueCursorSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetDialogueArchive(), &d->dialogue.cursor, "ScMenDialogueCursor_scene_models", 0);
}

void mnCreateDialogueCursor(void) {
    MnSceneSet2* s;
    MnSceneSet2* s2;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    s32 i;

    s = &mnGetGlobal()->dialogue.cursor;
    s2 = s;
    for (i = 0; i < 2; i++) {
        gobj = mnCreateElementGObj((*s->scene_models)->joint);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, mnDialogueCursorThink, 1);
        mnAddAnim(jobj, *s->scene_models, 0.0f, 1.0f);
        mnAddElementData(gobj, 0xBB);
        s2->gobj[i] = gobj;
    }
}

void mnDestroyDialogueCursor(void) {
    s32 i;
    MnGlobal* d = mnGetGlobal();
    MnSceneSet2* s = &d->dialogue.cursor;
    for (i = 0; i < 2; i++) {
        if (s->gobj[i] != NULL) {
            HSD_GObjFree(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
