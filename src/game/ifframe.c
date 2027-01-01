#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/greventlighthouse.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"

void ifShowFrame(void) {
    IfWork* w = ifGetWork();
    if (w->frame.gobj != NULL) {
        ifSetVisible(w->frame.gobj);
    }
}

void ifHideFrame(void) {
    IfWork* w = ifGetWork();
    if (w->frame.gobj != NULL) {
        ifSetHidden(w->frame.gobj);
    }
}

void ifFrameThink(HSD_GObj* gobj) {
    ifGetWork();
}

void ifLoadFrameSceneModels(void) {
    IfSceneSet2* p;
    struct HSD_Archive** arc;

    (u8*)ifGetWork();
    p = &ifGetWork()->frame;
    arc = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 2:
        lbArchive_LoadSections(*arc, &p->scene_models[0], "ScInfFrame2_scene_models", 0);
        break;
    case 1:
        break;
    default:
        lbArchive_LoadSections(*arc, &p->scene_models[1], "ScInfFrame4_scene_models", 0);
        break;
    }
}

void ifCreateFrame(void) {
    IfWork* w;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** d;

    w = ifGetWork();
    if (gmGetPlyViewNum() != 1) {
        if (gmGetPlyViewNum() == 2) {
            d = w->frame.scene_models[0];
        } else {
            d = w->frame.scene_models[1];
        }
        gobj = ifCreateGObj((*d)->joint);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, ifFrameThink, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *d, 0.0f, 0.0f);
        ifAddData(gobj, 0x22, 0, 0);
        w->frame.gobj = gobj;
    }
}

void ifDestroyFrame(void) {
    IfWork* w = ifGetWork();
    if (w->frame.gobj != NULL) {
        ifDestroyGObj(w->frame.gobj);
        w->frame.gobj = NULL;
    }
}
