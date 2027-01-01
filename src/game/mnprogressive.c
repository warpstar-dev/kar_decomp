#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/lbairride.h"

void fn_mnclearchecker_CreateProgressiveTextWindows(void) {
    mnCreateSisProgressiveTextWindows();
}

void fn_mnclearchecker_DestroyProgressiveTextWindows(void) {
    mnDestroySisProgressiveTextWindows();
}

void mnProgressiveSelectYes(void)
{
    HSD_GObj* g = mnGetGlobal()->progressive.gobj;
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 0.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnProgressiveSelectNo(void)
{
    HSD_GObj* g = mnGetGlobal()->progressive.gobj;
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 1.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnProgressiveShowTurnedOn(void)
{
    HSD_GObj* g = mnGetGlobal()->progressive.gobj;
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 2.0f);
        HSD_JObjAnimAll(j);
    }
    mnDestroySisProgressiveTextWindows();
    mnCreateProgressiveOnText();
}

void mnProgressiveShowTurnedOff(void)
{
    HSD_GObj* g = mnGetGlobal()->progressive.gobj;
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 3.0f);
        HSD_JObjAnimAll(j);
    }
    mnDestroySisProgressiveTextWindows();
    mnCreateProgressiveOffText();
}

void fn_mnNoop(void)
{
}

void mnCreateProgressiveCompletePanel(void)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateElementGObj((*d->progressive.scene_data->models)->joint);
    mnAddAnim(g->hsd_obj, *d->progressive.scene_data->models, 0.0f, 1.0f);
    mnAddElementData(g, 0xC8);
    d->progressive.gobj = g;
}

void mnDestroyProgressiveCompletePanel(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->progressive.gobj != NULL) {
        HSD_GObjFree(d->progressive.gobj);
        d->progressive.gobj = NULL;
    }
}
