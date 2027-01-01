#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/gmglobal.h"
#include "game/plclearchecker.h"
#include "game/mnmenu.h"
#include "game/iflib.h"
#include "game/plwork.h"
#include "game/gmlib.h"

void ifShowWalkKby(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->walkkby.gobj[idx] != NULL) {
        ifSetVisible(w->walkkby.gobj[idx]);
    }
}

void ifHideWalkKby(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->walkkby.gobj[idx] != NULL) {
        ifSetHidden(w->walkkby.gobj[idx]);
    }
}

void ifWalkKbyThink(HSD_GObj* gobj) {
    s32 a;
    IfData* ud;
    HSD_JObj* jobj;
    s32 b;

    ud = gobj->user_data;
    jobj = gobj->hsd_obj;
    a = ud->player;
    b = ud->view_player;
    if (plCheckIsWalking(a) == 0) {
        ifDestroyWalkKby(b);
        return;
    }
    if (plIsKO(a) != 0) {
        ifDestroyWalkKby(b);
        return;
    }
    HSD_JObjAnimAll(jobj);
}

void ifIndexWalkKirbySymbol(void) {
    IfPlySceneSet3* p;
    struct HSD_Archive** arc;

    ifGetWork();
    p = &ifGetWork()->walkkby;
    arc = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arc, &p->scene_models[0], "ScInfWalkkby_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arc, &p->scene_models[1], "ScInfWalkkby2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arc, &p->scene_models[2], "ScInfWalkkby4_scene_models", 0);
        break;
    }
}

void ifCreateWalkKby(s32 player, s32 idx) {
    s32 color;
    IfWork* w;
    IfPlySceneSet3* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** d;

    w = ifGetWork();
    s = &w->walkkby;
    if (s->gobj[idx] == NULL) {
        if (gmGetPlyViewNum() == 1) {
            d = s->scene_models[0];
        } else if (gmGetPlyViewNum() == 2) {
            d = s->scene_models[1];
        } else {
            d = s->scene_models[2];
        }
        gobj = ifCreatePlayerElement(idx, (*d)->joint);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, ifWalkKbyThink, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *d, 0.0f, 1.0f);
        ifAddData(gobj, 0x40, player, idx);
        color = gmGetPlyColor(player);
        JObj_SetMObjAnimFrameAndRate(jobj, gmGetColorAnimFrame(color), 0.0f);
        s->gobj[idx] = gobj;
    }
}

void ifDestroyWalkKby(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->walkkby.gobj[idx] != NULL) {
        ifDestroyGObj(w->walkkby.gobj[idx]);
        w->walkkby.gobj[idx] = NULL;
    }
}

static inline void inl(s32 idx) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + idx * 4);
    if (w->walkkby.gobj[0] != NULL) {
        ifDestroyGObj(w->walkkby.gobj[0]);
        w->walkkby.gobj[0] = NULL;
    }
}

void ifDestroyAllWalkKby(void) {
    s32 i;
    ifGetWork();
    for (i = 0; i < 4; i++) {
        inl(i);
    }
}

void fn_80124750(void) {
    IfWork* w;
    ifGetWork();
    w = ifGetWork();
    if (w->xE38 != NULL) {
        ifDestroyGObj(w->xE38);
        w->xE38 = NULL;
    }
}

void fn_80124798(void) {
    IfWork* w;
    ifGetWork();
    w = ifGetWork();
    if (w->xE40 != NULL) {
        ifDestroyGObj(w->xE40);
        w->xE40 = NULL;
    }
}
