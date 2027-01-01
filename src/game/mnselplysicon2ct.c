#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

static inline HSD_MObj* getMObj(HSD_JObj* jobj) {
    HSD_DObj* d = HSD_JObjGetDObj(jobj);
    return d != NULL ? d->mobj : NULL;
}

void mnSetSelplySicon2CtWinClosed(s8 idx, u8 val) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.sicon2.gobj[idx];
    MnSelplyCtSicon2Panel* mn;
    HSD_JObj* jobj;
    Vec3 pos;

    if (g != NULL) {
        ((MnSelplyCtSicon2Panel*) g->user_data)->win_closed = val;
        mn = g->user_data;
        jobj = g->hsd_obj;
        CitySelect_GetCursorPos(mn->port, 0xD, &pos);
        if (mn->win_closed == 1) {
            if (mn->port < 2) {
                pos.x += 3.0f;
            } else {
                pos.x -= 3.0f;
            }
            pos.y += 1.0f;
            HSD_MObjSetAlpha(getMObj(mn->alpha_jobjs[0]), 0.47000003f);
            HSD_MObjSetAlpha(getMObj(mn->alpha_jobjs[1]), 0.99f);
        } else {
            if (mn->port < 2) {
                pos.x += 1.0f;
            } else {
                pos.x -= 1.0f;
            }
            HSD_MObjSetAlpha(getMObj(mn->alpha_jobjs[0]), 0.0f);
            HSD_MObjSetAlpha(getMObj(mn->alpha_jobjs[1]), 0.39999998f);
        }
        HSD_JObjSetTranslate(jobj, &pos);
    }
}

void mnSetSelplySicon2CtColor(s8 idx, s8 color) {
    MnGlobal* d = mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.sicon2;
    HSD_GObj* g = s->gobj[idx];
    MnSelplyCtSicon2Panel* mn;
    s8 f;

    if (g != NULL) {
        mn = g->user_data;
        mn->color = color;
        if (mn->ckind == 0x12) {
            f = color + 0x14;
        } else if (mn->ckind == 0x13) {
            f = color + 0x1E;
        } else {
            f = mn->ckind;
        }
        mnAddAnim(g->hsd_obj, *s->scene_models, f, 0.0f);
    }
}

void mnSetSelplySicon2CtKind(s8 idx, s8 ckind, s8 color) {
    MnGlobal* d = mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.sicon2;
    HSD_GObj* g = s->gobj[idx];
    MnSelplyCtSicon2Panel* mn;
    s8 f;

    if (g != NULL) {
        mn = g->user_data;
        mn->ckind = ckind;
        mn->color = color;
        if (ckind == 0x12) {
            f = color + 0x14;
        } else if (ckind == 0x13) {
            f = color + 0x1E;
        } else {
            f = ckind;
        }
        mnAddAnim(g->hsd_obj, *s->scene_models, f, 0.0f);
        mnShowElement(g);
    }
}

void mnHideSelplySicon2Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.sicon2.gobj[idx];

    if (g != NULL) {
        mnHideElement(g);
    }
}

static void mnSelplySicon2CtThink(HSD_GObj* g) {
}

void mnLoadSelplySicon2CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.sicon2, "ScMenSelplySicon2Ct_scene_models", 0);
}

static inline void update(HSD_GObj* g) {
    MnSelplyCtSicon2Panel* mn;
    HSD_JObj* jobj;
    Vec3 pos;

    mn = g->user_data;
    jobj = g->hsd_obj;
    CitySelect_GetCursorPos(mn->port, 0xD, &pos);
    if (mn->win_closed == 1) {
        if (mn->port < 2) {
            pos.x += 3.0f;
        } else {
            pos.x -= 3.0f;
        }
        pos.y += 1.0f;
        HSD_MObjSetAlpha(getMObj(mn->alpha_jobjs[0]), 0.47000003f);
        HSD_MObjSetAlpha(getMObj(mn->alpha_jobjs[1]), 0.99f);
    } else {
        if (mn->port < 2) {
            pos.x += 1.0f;
        } else {
            pos.x -= 1.0f;
        }
        HSD_MObjSetAlpha(getMObj(mn->alpha_jobjs[0]), 0.0f);
        HSD_MObjSetAlpha(getMObj(mn->alpha_jobjs[1]), 0.39999998f);
    }
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnCreateSelplySicon2Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.sicon2;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnSelplyCtSicon2Panel* mn;

    g = mnCreateGObj((*s->scene_models)->joint, 2, 0x50);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelplySicon2CtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    mn = mnAddElementData(g, 0x65);
    mn->port = idx;
    mn->win_closed = 1;
    mn->alpha_jobjs[0] = GObj_GetJObjAtIndex(g, 1);
    mn->alpha_jobjs[1] = GObj_GetJObjAtIndex(g, 2);
    update(g);
    s->gobj[idx] = g;
}

static inline void removeOne(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.sicon2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplySicon2Ct(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        removeOne(i);
    }
}
