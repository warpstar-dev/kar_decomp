#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/ifwork.h"
#include "game/plclearchecker.h"

void ifCreatePlyViewPos(void) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    IfData* ud;

    if (w->screen_split != 1) {
        if (w->screen_split == 2) {
            desc = w->gpos.scene_models[0];
        } else {
            desc = w->gpos.scene_models[1];
        }
        gobj = ifCreateGObj((*desc)->joint);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, ifGposThink, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 0.0f);
        ud = ifAddData(gobj, 0x23, 0, 0);
        if (gmGetPlyViewNum() == 2) {
            ud->u.gpos.jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
            ud->u.gpos.jobj[1] = GObj_GetJObjAtIndex(gobj, 2);
            ud->u.gpos.jobj[2] = GObj_GetJObjAtIndex(gobj, 2);
            ud->u.gpos.jobj[3] = GObj_GetJObjAtIndex(gobj, 2);
            HSD_JObjGetTranslation(ud->u.gpos.jobj[0], &ud->u.gpos.pos[0]);
            HSD_JObjGetTranslation(ud->u.gpos.jobj[1], &ud->u.gpos.pos[1]);
            HSD_JObjGetTranslation(ud->u.gpos.jobj[2], &ud->u.gpos.pos[2]);
            HSD_JObjGetTranslation(ud->u.gpos.jobj[3], &ud->u.gpos.pos[3]);
        } else {
            ud->u.gpos.jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
            ud->u.gpos.jobj[1] = GObj_GetJObjAtIndex(gobj, 2);
            ud->u.gpos.jobj[2] = GObj_GetJObjAtIndex(gobj, 3);
            ud->u.gpos.jobj[3] = GObj_GetJObjAtIndex(gobj, 4);
            HSD_JObjGetTranslation(ud->u.gpos.jobj[0], &ud->u.gpos.pos[0]);
            HSD_JObjGetTranslation(ud->u.gpos.jobj[1], &ud->u.gpos.pos[1]);
            HSD_JObjGetTranslation(ud->u.gpos.jobj[2], &ud->u.gpos.pos[2]);
            HSD_JObjGetTranslation(ud->u.gpos.jobj[3], &ud->u.gpos.pos[3]);
        }
        w->gpos.gobj = gobj;
    }
}

void ifDestroyPlyViewPos(void) {
    IfWork* w = ifGetWork();
    if (w->gpos.gobj != NULL) {
        ifDestroyGObj(w->gpos.gobj);
        w->gpos.gobj = NULL;
    }
}
