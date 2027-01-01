#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void mnGXLinkSelplyCursor6Before(s8 a, s8 b) {
    MnPlySceneSet* s = &mnGetGlobal()->selply.cursor6;
    HSD_GObj* x = s->gobj[a];
    HSD_GObj* y = s->gobj[b];
    if (x == NULL || y == NULL) {
        return;
    }
    HSD_GObjGXLinkBefore(x, y);
}

void mnGXLinkSelplyCursor6After(s8 a, s8 b) {
    MnPlySceneSet* s = &mnGetGlobal()->selply.cursor6;
    HSD_GObj* x = s->gobj[a];
    HSD_GObj* y = s->gobj[b];
    if (x == NULL || y == NULL) {
        return;
    }
    HSD_GObjGXLinkAfter(x, y);
}

void mnSetSelplyCursor6Color(s8 a, s8 color) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selply.cursor6.gobj[a];
    MnSelplyCursor6Panel* d;
    if (e != NULL) {
        d = (MnSelplyCursor6Panel*)e->user_data;
        d->color = color;
        JObj_SetFrameAndRate(d->color_bar, color, 0.0f);
    }
}

void mnSetSelplyCursor6Pos(s8 a, s8 panel, s8 shifted) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selply.cursor6.gobj[a];
    MnSelplyCursor6Panel* d;
    HSD_JObj* jobj;
    Vec3 pos;
    if (e != NULL) {
        d = (MnSelplyCursor6Panel*)e->user_data;
        jobj = e->hsd_obj;
        d->shifted = shifted;
        d->panel = panel;
        if (panel < 2) {
            AirRideSelect_GetCursorPos(panel, (s8)(a + 1), &pos);
        } else {
            AirRideSelect_GetCursorPos(panel, (s8)(4 - a), &pos);
        }
        if (shifted == 1) {
            if (panel < 2) {
                pos.x -= 8.0f;
            } else {
                pos.x += 8.0f;
            }
        }
        HSD_JObjSetTranslate(jobj, &pos);
    }
}

void mnStartSelplyCursor6(s8 a) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selply.cursor6.gobj[a];
    MnSelplyCursor6Panel* d;
    if (e != NULL) {
        d = (MnSelplyCursor6Panel*)e->user_data;
        d->timer = 10;
        HSD_JObjReqAnim(d->var_loop_jobj, 0.0f);
        HSD_AObjSetRate(d->var_loop_jobj->aobj, 1.0f);
        HSD_JObjAnim(d->var_loop_jobj);
        mnShowElement(e);
    }
}

void mnShowSelplyCursor6(s8 a) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selply.cursor6.gobj[a];
    if (e != NULL) {
        mnShowElement(e);
    }
}

void mnHideSelplyCursor6(s8 a) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selply.cursor6.gobj[a];
    if (e != NULL) {
        mnHideElement(e);
    }
}

static void mnSelplyCursor6Think(HSD_GObj* e) {
    MnSelplyCursor6Panel* d = (MnSelplyCursor6Panel*)e->user_data;
    HSD_JObjAnimAll(e->hsd_obj);
    if (d->timer > 0) {
        if (--d->timer <= 0) {
            if (d->var_anim_started == 0) {
                d->var_anim_started = 1;
            }
            d->timer = 15;
            HSD_JObjReqAnim(d->var_loop_jobj, 11.0f);
            HSD_AObjSetRate(d->var_loop_jobj->aobj, 1.0f);
            HSD_JObjAnim(d->var_loop_jobj);
        }
    }
}

void mnLoadSelplyCursor6SceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &g->selply.cursor6, "ScMenSelplyCursor6_scene_models", 0);
}

void mnCreateSelplyCursor6(s8 idx) {
    MnPlySceneSet* g = &mnGetGlobal()->selply.cursor6;
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnSelplyCursor6Panel* d;

    e = mnCreateGObj((*g->scene_models)->joint, 1, 0x64);
    jobj = e->hsd_obj;
    HSD_GObj_SetupProc(e, mnSelplyCursor6Think, 1);
    mnAddAnim(jobj, *g->scene_models, 0.0f, 0.0f);
    d = mnAddElementData(e, 0x4F);
    d->idx = idx;
    d->var_anim_started = 1;
    d->timer = 15;
    d->var_loop_jobj = GObj_GetJObjAtIndex(e, 1);
    d->player_icon = GObj_GetJObjAtIndex(e, 3);
    d->color_bar = GObj_GetJObjAtIndex(e, 2);
    JObj_SetFrameAndRate(d->player_icon, idx, 0.0f);
    HSD_JObjReqAnim(d->var_loop_jobj, 11.0f);
    HSD_AObjSetRate(d->var_loop_jobj->aobj, 1.0f);
    HSD_JObjAnim(d->var_loop_jobj);
    g->gobj[idx] = e;
}

void mnDestroySelplyCursor6(void) {
    MnGlobal* sl;
    s32 i;
    for (i = 0; i < 4; i++) {
        sl = (MnGlobal*)((HSD_GObj**)mnGetGlobal() + (s8)i);
        if (sl->selply.cursor6.gobj[0] != NULL) {
            HSD_GObjFree(sl->selply.cursor6.gobj[0]);
            sl->selply.cursor6.gobj[0] = NULL;
        }
    }
}
