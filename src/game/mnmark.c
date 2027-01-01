#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnChangeMarkIcon(s8 icon) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.mark.gobj[0];
    if (gobj != NULL) {
        MnMainMenuMarkPanel* mn = gobj->user_data;
        mn->icon = icon;
        mn->icon_timer = 0x13;
        HSD_AObjReqAnim(mn->change_jobj->aobj, 0.0f);
        HSD_AObjSetRate(mn->change_jobj->aobj, 1.0f);
        HSD_JObjAnim(mn->change_jobj);
        mn->rate = 5.0f;
        JObj_SetAllAOBJRateByFlags(mn->var_spin_jobj, 0xFFFF, mn->rate);
    }
}

void mnOpenMark(s8 icon, s8 fade_color) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.mark.gobj[0];
    if (gobj != NULL) {
        MnMainMenuMarkPanel* mn = gobj->user_data;
        mnShowElement(gobj);
        mn->state = 1;
        mn->timer = 9;
        mn->icon_timer = 0;
        HSD_JObjSetFlagsAll(mn->change_jobj, 0x10);
        JObj_SetFrameAndRate(mn->open_jobj, 0, 1.0f);
        mn->fade_color = fade_color;
        mn->fade_steps = 8;
        mn->icon = icon;
        JObj_SetFrameAndRate(mn->icon_jobj, mn->icon, 0.0f);
        HSD_JObjReqAnim(mn->change_jobj, 10.0f);
        HSD_AObjSetRate(mn->change_jobj->aobj, 1.0f);
        HSD_JObjAnim(mn->change_jobj);
        mn->rate = 5.0f;
        JObj_SetAllAOBJRateByFlags(mn->var_spin_jobj, 0xFFFF, mn->rate);
    }
}

void mnCloseMark(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.mark.gobj[0];
    if (gobj != NULL) {
        MnMainMenuMarkPanel* mn = gobj->user_data;
        mnShowElement(gobj);
        mn->state = 2;
        mn->timer = 9;
        mn->icon_timer = 0;
        JObj_SetFrameAndRate(mn->open_jobj, 10, 1.0f);
        HSD_JObjReqAnim(mn->change_jobj, 0.0f);
        HSD_AObjSetRate(mn->change_jobj->aobj, 1.0f);
        HSD_JObjAnim(mn->change_jobj);
    }
}

void mnSetMarkIcon(s8 icon) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.mark.gobj[0];
    if (gobj != NULL) {
        MnMainMenuMarkPanel* mn = gobj->user_data;
        mn->icon = icon;
        JObj_SetFrameAndRate(mn->icon_jobj, mn->icon, 0.0f);
        mn->rate = 5.0f;
        JObj_SetAllAOBJRateByFlags(mn->var_spin_jobj, 0xFFFF, mn->rate);
    }
}

void mnHideMark(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.mark.gobj[0] != NULL) {
        mnHideElement(d->mainmenu.mark.gobj[0]);
    }
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

void mnMarkThink(HSD_GObj* gobj) {
    MnMainMenuMarkPanel* mn = gobj->user_data;
    HSD_MObj* mobj;

    HSD_JObjAnimAll(gobj->hsd_obj);
    if (mn->state == 1) {
        mn->timer--;
        if (mn->timer == 5) {
            HSD_JObjClearFlagsAll(mn->change_jobj, 0x10);
        } else if (mn->timer <= 0) {
            mn->timer = 0;
            mn->state = 0;
            JObj_SetAllAOBJRateByFlags(mn->open_jobj, 0xFFFF, 0.0f);
            HSD_AObjSetRate(mn->change_jobj->aobj, 0.0f);
            switch (mn->icon) {
            case 10:
                mnCreateMarkAr();
                break;
            case 20:
                mnCreateMarkUr();
                break;
            case 30:
                mnCreateMarkCt();
                break;
            default:
                mnDestroyModeMark();
                break;
            }
        }
    } else if (mn->state == 2) {
        mn->timer--;
        if (mn->timer == 5) {
            HSD_JObjSetFlagsAll(mn->change_jobj, 0x10);
        } else if (mn->timer <= 0) {
            mn->timer = 0;
            mn->state = 0;
            JObj_SetAllAOBJRateByFlags(mn->open_jobj, 0xFFFF, 0.0f);
            HSD_AObjSetRate(mn->change_jobj->aobj, 0.0f);
            mnHideElement(gobj);
        }
    } else if (mn->icon_timer > 0) {
        mn->icon_timer--;
        if (mn->icon_timer == 10) {
            JObj_SetFrameAndRate(mn->icon_jobj, mn->icon, 0.0f);
        } else if (mn->icon_timer <= 0) {
            HSD_AObjSetRate(mn->change_jobj->aobj, 0.0f);
            mn->icon_timer = 0;
        }
    } else if (mn->rate > 1.0f) {
        mn->rate -= 0.0125f;
        JObj_SetAllAOBJRateByFlags(mn->var_spin_jobj, 0xFFFF, mn->rate);
    }

    if (mn->fade_steps > 0) {
        mn->fade_steps--;
        mn->var_spin_color.r += (var_mnMarkSpinColors[mn->fade_color].r - mn->var_spin_color.r) / mn->fade_steps;
        mn->var_spin_color.g += (var_mnMarkSpinColors[mn->fade_color].g - mn->var_spin_color.g) / mn->fade_steps;
        mn->var_spin_color.b += (var_mnMarkSpinColors[mn->fade_color].b - mn->var_spin_color.b) / mn->fade_steps;
        mn->var_mark_color.r += (var_mnMarkColors[mn->fade_color].r - mn->var_mark_color.r) / mn->fade_steps;
        mn->var_mark_color.g += (var_mnMarkColors[mn->fade_color].g - mn->var_mark_color.g) / mn->fade_steps;
        mn->var_mark_color.b += (var_mnMarkColors[mn->fade_color].b - mn->var_mark_color.b) / mn->fade_steps;
        if (mn->fade_steps <= 0) {
            mn->var_spin_color = var_mnMarkSpinColors[mn->fade_color];
            mn->var_mark_color = var_mnMarkColors[mn->fade_color];
        }
        if (ABS(mn->var_spin_color.r - var_mnMarkSpinColors[mn->fade_color].r) <= 1 &&
            ABS(mn->var_spin_color.g - var_mnMarkSpinColors[mn->fade_color].g) <= 1 &&
            ABS(mn->var_spin_color.b - var_mnMarkSpinColors[mn->fade_color].b) <= 1) {
            mn->var_spin_color = var_mnMarkSpinColors[mn->fade_color];
        }
        if (ABS(mn->var_mark_color.r - var_mnMarkColors[mn->fade_color].r) <= 1 &&
            ABS(mn->var_mark_color.g - var_mnMarkColors[mn->fade_color].g) <= 1 &&
            ABS(mn->var_mark_color.b - var_mnMarkColors[mn->fade_color].b) <= 1) {
            mn->var_mark_color = var_mnMarkColors[mn->fade_color];
        }
        mobj = mn->var_spin_jobj->u.dobj->mobj;
        mobj->mat->diffuse.r = mn->var_spin_color.r;
        mobj->mat->diffuse.g = mn->var_spin_color.g;
        mobj->mat->diffuse.b = mn->var_spin_color.b;
        mobj = mn->var_mark_jobj->u.dobj->mobj;
        mobj->mat->diffuse.r = mn->var_mark_color.r;
        mobj->mat->diffuse.g = mn->var_mark_color.g;
        mobj->mat->diffuse.b = mn->var_mark_color.b;
    }
    mn->frame += mn->rate;
    if (mn->frame > 360.0f) {
        mn->frame = 0.0f;
        HSD_JObjReqAnimAll(mn->var_spin_jobj, 0.0f);
    }
}

void mnLoadMarkSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.mark, "ScMenMark_scene_models", 0);
}

void mnCreateMark(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateElementGObj((*d->mainmenu.mark.scene_models)->joint);
    HSD_JObj* j;
    MnMainMenuMarkPanel* mn;
    HSD_JObj* jobj = gobj->hsd_obj;

    HSD_GObj_SetupProc(gobj, mnMarkThink, 1);
    mnAddAnim(jobj, *d->mainmenu.mark.scene_models, 0.0f, 0.0f);
    mn = mnAddElementData(gobj, 1);
    mn->state = 0;
    mn->timer = 0;
    mn->icon_timer = 0;
    mn->icon = 1;
    mn->fade_color = 1;
    mn->x11 = 0;
    mn->fade_steps = 0;
    mn->frame = 0.0f;
    mn->rate = 1.0f;
    mn->var_spin_color = var_mnMarkSpinColors[mn->fade_color];
    mn->var_mark_color = var_mnMarkColors[mn->fade_color];
    mn->change_jobj = GObj_GetJObjAtIndex(gobj, 3);
    mn->open_jobj = GObj_GetJObjAtIndex(gobj, 2);
    mn->icon_jobj = GObj_GetJObjAtIndex(gobj, 10);
    mn->var_spin_jobj = GObj_GetJObjAtIndex(gobj, 7);
    mn->var_mark_jobj = GObj_GetJObjAtIndex(gobj, 4);
    HSD_AObjReqAnim(mn->change_jobj->aobj, mn->icon_timer);
    HSD_AObjSetRate(mn->change_jobj->aobj, 1.0f);
    JObj_SetAllAOBJRateByFlags(mn->var_spin_jobj, 0xFFFF, mn->rate);
    j = GObj_GetJObjAtIndex(gobj, 1);
    JObj_SetAllAOBJRateByFlags(j, 0xFFFF, 1.0f);
    JObj_SetAllAOBJLoopByFlags(j, 0xFFFF);
    j = mn->var_mark_jobj;
    JObj_SetAllAOBJRateByFlags(j, 0xFFFF, 1.0f);
    JObj_SetAllAOBJLoopByFlags(j, 0xFFFF);
    j = GObj_GetJObjAtIndex(gobj, 5);
    JObj_SetAllAOBJRateByFlags(j, 0xFFFF, 1.0f);
    JObj_SetAllAOBJLoopByFlags(j, 0xFFFF);
    d->mainmenu.mark.gobj[0] = gobj;
}

void mnDestroyMark(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.mark.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.mark.gobj[0]);
        d->mainmenu.mark.gobj[0] = NULL;
    }
}
