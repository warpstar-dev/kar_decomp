#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnGXLinkSelplyCursor5After(s8 a, s8 b) {
    MnPlySceneSet* s = &mnGetGlobal()->selply.cursor5;
    HSD_GObj* x = s->gobj[a];
    HSD_GObj* y = s->gobj[b];
    if (x == NULL || y == NULL) {
        return;
    }
    HSD_GObjGXLinkAfter(x, y);
}

s8 mnGetSelplyCursor5Icon(s8 a) {
    MnPlySceneSet* s = &mnGetGlobal()->selply.cursor5;
    HSD_GObj* e;
    MnSelplyCursor5Panel* d;
    if (a < 0) {
        return -1;
    }
    e = s->gobj[a];
    if (e == NULL) {
        return -1;
    }
    d = e->user_data;
    if (d->shown != 0) {
        return d->icon;
    }
    return -1;
}

void mnSetSelplyCursor5Color(s8 a, s8 color) {
    MnPlySceneSet* g = &mnGetGlobal()->selply.cursor5;
    HSD_GObj* e = g->gobj[a];
    HSD_JObj* jobj;
    if (e != NULL) {
        jobj = e->hsd_obj;
        ((MnSelplyCursor5Panel*)e->user_data)->color = color;
        JObj_AddAnimSetFrameAndRate(jobj, color, *g->scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnSetSelplyCursor5Icon(s8 a, s8 icon) {
    MnGlobal* g;
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnSelplyCursor5Panel* d;
    Vec3 pos;
    Vec3 scale;
    g = mnGetGlobal();
    e = g->selply.cursor5.gobj[a];
    if (e != NULL) {
        jobj = e->hsd_obj;
        d = e->user_data;
        d->icon = icon;
        AirRideSelect_GetIconPos(icon, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        mnGetSelplyIposScale(&scale);
        HSD_JObjSetScale(jobj, &scale);
    }
}

void mnShowSelplyCursor5(s8 a) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selply.cursor5.gobj[a];
    if (e != NULL) {
        ((MnSelplyCursor5Panel*)e->user_data)->shown = 1;
        mnShowElement(e);
    }
}

void mnHideSelplyCursor5(s8 a) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selply.cursor5.gobj[a];
    if (e != NULL) {
        ((MnSelplyCursor5Panel*)e->user_data)->shown = 0;
        mnHideElement(e);
    }
}

static void mnSelplyCursor5Think(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelplyCursor5SceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &g->selply.cursor5, "ScMenSelplyCursor5_scene_models", 0);
}

void mnCreateSelplyCursor5(s8 port) {
    MnPlySceneSet* s = &mnGetGlobal()->selply.cursor5;
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnSelplyCursor5Panel* d;
    Vec3 pos;
    Vec3 scale;

    e = mnCreateGObj((*s->scene_models)->joint, 1, 0x14);
    jobj = e->hsd_obj;
    HSD_GObj_SetupProc(e, mnSelplyCursor5Think, 1);
    d = mnAddElementData(e, 0x4B);
    d->port = port;
    d->icon = 0;
    d->color = 0;
    d->shown = 0;
    JObj_AddAnimSetFrameAndRate(jobj, d->color, *s->scene_models, 0.0f, 1.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    AirRideSelect_GetIconPos(d->icon, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    mnGetSelplyIposScale(&scale);
    HSD_JObjSetScale(jobj, &scale);
    s->gobj[port] = e;
    mnHideElement(e);
}

void mnDestroySelplyCursor5(void) {
    MnGlobal* sl;
    s32 i;
    for (i = 0; i < 4; i++) {
        sl = (MnGlobal*)((HSD_GObj**)mnGetGlobal() + (s8)i);
        if (sl->selply.cursor5.gobj[0] != NULL) {
            HSD_GObjFree(sl->selply.cursor5.gobj[0]);
            sl->selply.cursor5.gobj[0] = NULL;
        }
    }
}
