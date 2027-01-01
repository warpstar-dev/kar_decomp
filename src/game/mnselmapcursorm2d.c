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

void mnSelectSelmapCursorm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selmapm2d.cursor.gobj[i];
    Vec3 scale = { 1.149999976158142f, 1.149999976158142f, 1.149999976158142f };
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        JObj_SetFrameAndRateMOBJ(jobj, 1, 0.0f);
        HSD_JObjSetScale(jobj, &scale);
    }
}

void mnDeselectSelmapCursorm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selmapm2d.cursor.gobj[i];
    Vec3 scale = { 1.0f, 1.0f, 1.0f };
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        JObj_SetFrameAndRateMOBJ(jobj, 0, 0.0f);
        HSD_JObjSetScale(jobj, &scale);
    }
}

static void mnSelmapCursorm2dThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    Vec3 pos;
    mnGetGlobal();
    jobj = gobj->hsd_obj;
    mnGetSelmapPosm2dPos(((MnSelmapM2dCursorPanel*)gobj->user_data)->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadSelmapCursorm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapm2dArchive(), &d->selmapm2d.cursor, "ScMenSelmapCursorm2d_scene_models", 0);
}

void mnCreateSelmapCursorm2d(s8 slot, s8 course) {
    MnSceneSet10* s = &mnGetGlobal()->selmapm2d.cursor;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelmapM2dCursorPanel* user;

    if (course != 7) {
        gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0x14);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, mnSelmapCursorm2dThink, 1);
        mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
        user = mnAddElementData(gobj, 0x2A);
        user->slot = slot;
        user->course = course;
        JObj_SetFrameAndRateTOBJ(jobj, course, 0.0f);
        s->gobj[slot] = gobj;
    }
}

static inline void del(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selmapm2d.cursor.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelmapCursorm2d(void) {
    s32 i;
    for (i = 0; i < 10; i++) {
        del(i);
    }
}
