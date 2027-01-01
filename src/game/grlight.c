#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/grglobal.h"
#include "game/grcoll.h"
#include "game/grairglider.h"
#include "game/grlib.h"
#include "game/lblight.h"

void grInitLights(GrGlobal* gp)
{
    grCreateLight(gp->main);
    grCreateSecondaryLight(gp->main);
    grInitKirbyLight(gp->main);
    grAreaLight_Init(gp);
}

void fn_grFreeLights(struct GrGlobal* gp)
{
    fn_grAreaLight_Free();
}

static inline HSD_LObj* HSD_LObjGetNext(HSD_LObj* lobj)
{
    if (lobj == NULL) {
        return NULL;
    }
    return lobj->next;
}

void grLight_Anim(HSD_GObj* gobj)
{
    HSD_LObj* lobj;

    for (lobj = gobj->hsd_obj; lobj != NULL; lobj = HSD_LObjGetNext(lobj)) {
        if (lobj->aobj != NULL && !(HSD_AObjGetFlags(lobj->aobj) & 0x40000000)) {
            HSD_LObjAnim(lobj);
            LObj_Scale(lobj, grGetStageScale());
        }
    }
}

void grLight_GX(HSD_GObj* gobj, u32 pass)
{
    HSD_GObj_LObjCallback(gobj, pass);
}

HSD_LObj* grInfiniteLObj;
HSD_LObj* var_grKirbyLObj;
HSD_LObj* var_grKirbyInfiniteLObj;
HSD_LObj* var_grKirbyAmbientLObj;

void grCreateLight(HSD_GObj* ground)
{
    GrGlobal* gp = ground->user_data;
    HSD_GObj* gobj;
    HSD_LObj* lobj;

    if (gp->data->lights != NULL) {
        gobj = GObj_Create(1, 1, 0);
        lobj = LObj_CreateAll(gp->data->lights->var_stage_lights);
        grInfiniteLObj = LObj_FindInfinite(lobj);
        GObj_AddObject(gobj, HSD_GObj_LightKind, lobj);
        GObj_SetupGXLink(gobj, grLight_GX, 0, 1);
        HSD_LObjReqAnimAll(lobj, 0.0f);
        LObj_Scale(lobj, grGetStageScale());
        HSD_GObj_SetupProc(gobj, grLight_Anim, 1);
    }
}

static void grSecondaryLight_Anim(HSD_GObj* gobj)
{
    HSD_LObjAnimAll(gobj->hsd_obj);
}

static void grSecondaryLight_GX(HSD_GObj* gobj, u32 pass)
{
    HSD_GObj_LObjCallback(gobj, pass);
}

void grCreateSecondaryLight(HSD_GObj* ground)
{
    GrGlobal* gp = ground->user_data;
    HSD_GObj* gobj;
    HSD_LObj* lobj;

    if (gp->data->lights != NULL) {
        gobj = GObj_Create(0x14, 1, 0);
        lobj = LObj_CreateAll(gp->data->lights->var_secondary_lights);
        GObj_AddObject(gobj, HSD_GObj_LightKind, lobj);
        GObj_SetupGXLink(gobj, grSecondaryLight_GX, 8, 1);
        HSD_LObjReqAnimAll(lobj, 0.0f);
        HSD_GObj_SetupProc(gobj, grSecondaryLight_Anim, 1);
    }
}

void grInitKirbyLight(HSD_GObj* gobj) /* the stage GObj, as its siblings get it (grInitLights); unused */
{
    LightList** list;
    HSD_LObj* l;

    if ((list = grGetKirbyLight()) != NULL) {
        l = LObj_CreateAll(list);
        var_grKirbyLObj = l;
        var_grKirbyInfiniteLObj = LObj_FindInfinite(l);
        var_grKirbyAmbientLObj = LObj_FindAmbient(l);
    } else {
        var_grKirbyAmbientLObj = NULL;
        var_grKirbyLObj = NULL;
    }
}

void grGetKirbyLightParam(GXColor* c0, GXColor* c1, Vec3* pos)
{
    if (var_grKirbyLObj != NULL) {
        HSD_LObjGetColor(var_grKirbyAmbientLObj, c0);
        HSD_LObjGetColor(var_grKirbyInfiniteLObj, c1);
        HSD_LObjGetPosition(var_grKirbyInfiniteLObj, pos);
    } else {
        c0->r = c0->g = c0->b = 0;
        c0->a = 0xFF;
        c1->r = c1->g = c1->b = 0;
        c1->a = 0xFF;
        pos->x = 0.0f;
        pos->y = 0.0f;
        pos->z = (-1.0f);
    }
}
