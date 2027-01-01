#include "types.h"
#include "msl/math_inline.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnmenu.h"
#include "dolphin/mtxtypes.h"
#include "msl/math.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbvector.h"
#include <sysdolphin/baselib/jobj.h>
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnlib.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void mnlannumber_ShowDetailChildJobj(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.number.gobj[0];
    if (g != NULL) {
        HSD_JObjClearFlagsAll(((MnLanNumberPanel*)g->user_data)->detail, 0x10);
    }
}

void mnlannumber_HideDetailChildJobj(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.number.gobj[0];
    if (g != NULL) {
        HSD_JObjSetFlagsAll(((MnLanNumberPanel*)g->user_data)->detail, 0x10);
    }
}

f32 mnlannumber_GetBoxScreenWidth(void)
{
    Vec3 a;
    Vec3 b;
    mnlannumber_ProjectBoxOriginToScreen(&a);
    mnlannumber_ProjectBoxRightEdgeToScreen(&b);
    return fabs(b.x - a.x);
}

f32 mnlannumber_GetBoxScreenHeight(void)
{
    Vec3 a;
    Vec3 b;
    mnlannumber_ProjectBoxOriginToScreen(&a);
    mnlannumber_ProjectBoxBottomEdgeToScreen(&b);
    return fabs(b.y - a.y);
}

static inline void project(Vec3* pos, Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->camera;
    if (g != NULL) {
        lbvector_ProjectWorldToScreen(g->hsd_obj, pos, out, 0);
    } else {
        __assert("mnlannumber.c", 0x75, "0");
    }
}

void mnlannumber_ProjectBoxOriginToScreen(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->lan.number.gobj[0];
    if (g != NULL) {
        Vec3 pos;
        HSD_JObjGetTranslation(((MnLanNumberPanel*)g->user_data)->box_origin, &pos);
        project(&pos, out);
    }
}

void mnlannumber_ProjectBoxRightEdgeToScreen(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->lan.number.gobj[0];
    if (g != NULL) {
        Vec3 pos;
        HSD_JObjGetTranslation(((MnLanNumberPanel*)g->user_data)->box_right, &pos);
        project(&pos, out);
    }
}

void mnlannumber_ProjectBoxBottomEdgeToScreen(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->lan.number.gobj[0];
    if (g != NULL) {
        Vec3 pos;
        HSD_JObjGetTranslation(((MnLanNumberPanel*)g->user_data)->box_bottom, &pos);
        project(&pos, out);
    }
}

void mnLanSelectNumberTwo(void)
{
    HSD_JObj* j = mnGetGlobal()->lan.number.gobj[0]->hsd_obj;
    HSD_JObjReqAnimAll(j, 0.0f);
    HSD_JObjAnimAll(j);
}

void mnLanSelectNumberThree(void)
{
    HSD_JObj* j = mnGetGlobal()->lan.number.gobj[0]->hsd_obj;
    HSD_JObjReqAnimAll(j, 1.0f);
    HSD_JObjAnimAll(j);
}

void mnLanSelectNumberFour(void)
{
    HSD_JObj* j = mnGetGlobal()->lan.number.gobj[0]->hsd_obj;
    HSD_JObjReqAnimAll(j, 2.0f);
    HSD_JObjAnimAll(j);
}

void mnShowLanNumber(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.number.gobj[0] != NULL) {
        mnShowElement(d->lan.number.gobj[0]);
    }
}

void mnHideLanNumber(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.number.gobj[0] != NULL) {
        mnHideElement(d->lan.number.gobj[0]);
    }
}

void mnLanNumberThink(HSD_GObj* gobj)
{
}

void mnLoadLanNumberSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLanArchive(), &d->lan.number, "ScMenLanNumber_scene_models", 0);
}

#include "sysdolphin/baselib/gobj.h"

void mnCreateLanNumber(void)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateElementGObj((*d->lan.number.scene_models)->joint);
    HSD_JObj* j = g->hsd_obj;
    MnLanNumberPanel* w;
    HSD_GObj_SetupProc(g, mnLanNumberThink, 1);
    mnAddAnim(j, *d->lan.number.scene_models, 0.0f, 1.0f);
    w = mnAddElementData(g, 0xBA);
    w->box_origin = GObj_GetJObjAtIndex(g, 8);
    w->box_right = GObj_GetJObjAtIndex(g, 9);
    w->box_bottom = GObj_GetJObjAtIndex(g, 10);
    w->detail = GObj_GetJObjAtIndex(g, 4);
    d->lan.number.gobj[0] = g;
}

void mnDestroyLanNumber(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.number.gobj[0] != NULL) {
        HSD_GObjFree(d->lan.number.gobj[0]);
        d->lan.number.gobj[0] = NULL;
    }
}
