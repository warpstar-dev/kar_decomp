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
#include "game/lbarchive.h"
#include "game/mnmenu.h"

/* USE6708 */

void mnSelectSelmapCursor(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selmap.cursor.gobj[i];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        Vec3 v;
        JObj_SetFrameAndRateMOBJ(j, 1, 0.0f);
        v.z = 1.15f;
        v.y = 1.15f;
        v.x = 1.15f;
        HSD_JObjSetScale(j, &v);
    }
}

/* USE6708 */

void mnDeselectSelmapCursor(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selmap.cursor.gobj[i];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        Vec3 v;
        JObj_SetFrameAndRateMOBJ(j, 0, 0.0f);
        v.z = 1.0f;
        v.y = 1.0f;
        v.x = 1.0f;
        HSD_JObjSetScale(j, &v);
    }
}

/* USE6708 */

static void mnSelmapCursorThink(HSD_GObj* g) {
    MnSelmapCursorPanel* m = g->user_data;
    HSD_JObj* j = g->hsd_obj;
    Vec3 v;
    mnGetSelmapPosPos(m->slot, &v);
    HSD_JObjSetTranslate(j, &v);
}

void mnLoadSelmapCursorSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapArchive(), &d->selmap.cursor, "ScMenSelmapCursor_scene_models", 0);
}

/* USE6708 */

void mnCreateSelmapCursor(s8 slot, s8 course) {
    MnSceneSet10* arr = &mnGetGlobal()->selmap.cursor;
    HSD_GObj* g;
    HSD_JObj* j;
    MnSelmapCursorPanel* m;
    Vec3 v;

    g = mnCreateGObj((*arr->scene_models)->joint, 2, 0x14);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelmapCursorThink, 1);
    mnAddAnim(j, *arr->scene_models, 0.0f, 0.0f);
    m = mnAddElementData(g, 0x23);
    m->course = course;
    m->slot = slot;
    JObj_SetFrameAndRateTOBJ(j, course, 0.0f);
    mnGetSelmapPosPos(slot, &v);
    HSD_JObjSetTranslate(j, &v);
    arr->gobj[slot] = g;
}

static inline void freeSlot(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selmap.cursor.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelmapCursor(void) {
    s32 i;
    for (i = 0; i < 10; i++) {
        freeSlot(i);
    }
}
