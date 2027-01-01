#include "types.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnpanel.h"
#include "game/mnbestrapbg.h"

void mnBestrapBgThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnBestrapBgLoadSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetBestrapArchive(), &d->sboard.bg, "ScMenSboardBg_scene_models", 0);
}

void mnBestrapBgCreate(void) {
    MnGlobal* p;
    HSD_GObj* gobj;
    MnSboardBgPanel* d;

    p = mnGetGlobal();
    gobj = mnCreateElementGObj((*p->sboard.bg.scene_models)->joint);
    d = mnAddElementData(gobj, 0xC3);
    d->jobj[0] = GObj_GetJObjAtIndex(gobj, 0x14);
    d->jobj[1] = GObj_GetJObjAtIndex(gobj, 0x13);
    d->jobj[2] = GObj_GetJObjAtIndex(gobj, 0xD);
    d->jobj[3] = GObj_GetJObjAtIndex(gobj, 0x12);
    HSD_GObj_SetupProc(gobj, mnBestrapBgThink, 1);
    p->sboard.bg.gobj[0] = gobj;
}

void mnBestrapBgDestroy(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->sboard.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->sboard.bg.gobj[0]);
        d->sboard.bg.gobj[0] = NULL;
    }
}

void mnBestrapBgSetKind(s8 n)
{
    char* s = "ScMenSboardBg_scene_models";
    MnGlobal* d = mnGetGlobal();
    HSD_JObj* jobj = d->sboard.bg.gobj[0]->hsd_obj;
    if (jobj == NULL) {
        OSReport(s + 0x1C);
        __assert(s + 0x38, 0xA5, "0");
    }
    if (n >= 3) {
        OSReport(s + 0x48, n);
        __assert(s + 0x38, 0xA9, "0");
    }
    JObj_AddAnimSetFrameAndRate(jobj, n, *d->sboard.bg.scene_models, 0.0f, 1.0f);
}

void mnbestrapbg_SetSboardBgArrowsVisible(s32 a, s32 b)
{
    MnSboardBgPanel* u = mnGetGlobal()->sboard.bg.gobj[0]->user_data;
    if (a) {
        HSD_JObjClearFlags(u->jobj[0], 0x10);
    } else {
        HSD_JObjSetFlags(u->jobj[0], 0x10);
    }
    if (b) {
        HSD_JObjClearFlags(u->jobj[1], 0x10);
    } else {
        HSD_JObjSetFlags(u->jobj[1], 0x10);
    }
}

void fn_mnbestrapbg_SetSboardBgSubtitlePairVisible(s32 a)
{
    MnSboardBgPanel* u = mnGetGlobal()->sboard.bg.gobj[0]->user_data;
    if (a) {
        HSD_JObjClearFlags(u->jobj[2], 0x10);
        HSD_JObjClearFlags(u->jobj[3], 0x10);
    } else {
        HSD_JObjSetFlags(u->jobj[2], 0x10);
        HSD_JObjSetFlags(u->jobj[3], 0x10);
    }
}
