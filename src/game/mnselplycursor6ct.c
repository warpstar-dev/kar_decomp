#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void mnGXLinkSelplyCursor6CtBefore(s8 a, s8 b) {
    MnPlySceneSet* s = &mnGetGlobal()->selplyct.cursor6;
    HSD_GObj* pa = s->gobj[a];
    HSD_GObj* pb = s->gobj[b];
    if (pa == NULL || pb == NULL) {
        return;
    }
    HSD_GObjGXLinkBefore(pa, pb);
}

void mnGXLinkSelplyCursor6CtAfter(s8 a, s8 b) {
    MnPlySceneSet* s = &mnGetGlobal()->selplyct.cursor6;
    HSD_GObj* pa = s->gobj[a];
    HSD_GObj* pb = s->gobj[b];
    if (pa == NULL || pb == NULL) {
        return;
    }
    HSD_GObjGXLinkAfter(pa, pb);
}

void mnSetSelplyCursor6CtColor(s8 i, s8 color) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor6.gobj[i];
    MnSelplyCtCursor6Panel* mn;
    if (g != NULL) {
        mn = g->user_data;
        mn->color = color;
        JObj_SetFrameAndRate(mn->color_bar, color, 0.0f);
    }
}

static inline HSD_GObj* getSlot(s8 i) {
    MnGlobal* d = mnGetGlobal();
    return d->selplyct.cursor6.gobj[i];
}

void mnSetSelplyCursor6CtPos(s8 i, s8 side, s8 mode) {
    Vec3 pos;
    HSD_GObj* g = getSlot(i);
    MnSelplyCtCursor6Panel* mn;
    HSD_JObj* jobj;

    if (g != NULL) {
        mn = g->user_data;
        jobj = g->hsd_obj;
        mn->shifted = mode;
        mn->panel = side;
        if (side < 2) {
            CitySelect_GetCursorPos(side, i + 1, &pos);
        } else {
            CitySelect_GetCursorPos(side, 4 - i, &pos);
        }
        if (mode == 1) {
            if (side < 2) {
                pos.x -= 8.0f;
            } else {
                pos.x += 8.0f;
            }
        }
        HSD_JObjSetTranslate(jobj, &pos);
    }
}

void mnStartSelplyCursor6Ct(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor6.gobj[i];
    MnSelplyCtCursor6Panel* mn;
    if (g != NULL) {
        mn = g->user_data;
        mn->timer = 10;
        HSD_JObjReqAnim(mn->var_loop_jobj, 0.0f);
        HSD_AObjSetRate(mn->var_loop_jobj->aobj, 1.0f);
        HSD_JObjAnim(mn->var_loop_jobj);
        mnShowElement(g);
    }
}

void mnShowSelplyCursor6Ct(s8 i) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplyct.cursor6.gobj[i] != NULL) {
        mnShowElement(d->selplyct.cursor6.gobj[i]);
    }
}

void mnHideSelplyCursor6Ct(s8 i) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplyct.cursor6.gobj[i] != NULL) {
        mnHideElement(d->selplyct.cursor6.gobj[i]);
    }
}

static void mnSelplyCursor6CtThink(HSD_GObj* gobj) {
    MnSelplyCtCursor6Panel* mn = gobj->user_data;
    HSD_JObjAnimAll(gobj->hsd_obj);
    if (mn->timer > 0) {
        if (--mn->timer <= 0) {
            if (mn->var_anim_started == 0) {
                mn->var_anim_started = 1;
            }
            mn->timer = 15;
            HSD_JObjReqAnim(mn->var_loop_jobj, 11.0f);
            HSD_AObjSetRate(mn->var_loop_jobj->aobj, 1.0f);
            HSD_JObjAnim(mn->var_loop_jobj);
        }
    }
}

void mnLoadSelplyCursor6CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.cursor6, "ScMenSelplyCursor6Ct_scene_models", 0);
}

void mnCreateSelplyCursor6Ct(s8 idx) {
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyCtCursor6Panel* mn;
    s = &mnGetGlobal()->selplyct.cursor6;
    gobj = mnCreateGObj((*s->scene_models)->joint, 1, 0x64);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyCursor6CtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    mn = mnAddElementData(gobj, 0x63);
    mn->port = idx;
    mn->var_anim_started = 1;
    mn->timer = 15;
    mn->var_loop_jobj = GObj_GetJObjAtIndex(gobj, 1);
    mn->player_icon = GObj_GetJObjAtIndex(gobj, 3);
    mn->color_bar = GObj_GetJObjAtIndex(gobj, 2);
    JObj_SetFrameAndRate(mn->player_icon, idx, 0.0f);
    HSD_JObjReqAnim(mn->var_loop_jobj, 11.0f);
    HSD_AObjSetRate(mn->var_loop_jobj->aobj, 1.0f);
    HSD_JObjAnim(mn->var_loop_jobj);
    s->gobj[idx] = gobj;
}

static inline void clear(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.cursor6.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplyCursor6Ct(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        clear(i);
    }
}
