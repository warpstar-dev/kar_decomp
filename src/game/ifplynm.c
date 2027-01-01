#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/iflib.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/gmglobal.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/gmlib.h"

void ifShowPlyNm(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->plynm.gobj[idx] != NULL) {
        ifSetVisible(w->plynm.gobj[idx]);
    }
}

void ifHidePlyNm(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->plynm.gobj[idx] != NULL) {
        ifSetHidden(w->plynm.gobj[idx]);
    }
}

void ifPlyNmThink(HSD_GObj* gobj) {
}

void ifLoadPlyNmSceneModels(void) {
    IfPlyCharSceneSetMP* p;
    struct HSD_Archive** arc;

    ifGetWork();
    p = &ifGetWork()->plynm;
    arc = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 2:
        lbArchive_LoadSections(*arc, &p->scene_models[0][0], "ScInfPlynm2_scene_models", 0);
        break;
    case 1:
        break;
    default:
        lbArchive_LoadSections(*arc, &p->scene_models[0][1], "ScInfPlynm4_scene_models", 0);
        break;
    }
    if (gmGetCurrentMajor() != 6 || CityTrial_GetCityMode() != 0 || gmIsInCity() != 1) {
        switch (gmGetPlyViewNum()) {
        case 2:
            lbArchive_LoadSections(*arc, &p->scene_models[1][0], "ScInfPlynmd2_scene_models", 0);
            lbArchive_LoadSections(*arc, &p->scene_models[2][0], "ScInfPlynmm2_scene_models", 0);
            break;
        case 1:
            break;
        default:
            lbArchive_LoadSections(*arc, &p->scene_models[1][1], "ScInfPlynmd4_scene_models", 0);
            lbArchive_LoadSections(*arc, &p->scene_models[2][1], "ScInfPlynmm4_scene_models", 0);
            break;
        }
    }
}

void ifCreatePlyNm(s32 kind, s32 idx) {
    IfWork* w = ifGetWork();
    IfPlyCharSceneSetMP* s = &w->plynm;
    HSD_JObj* jobj2;
    HSD_GObj* gobj;
    HSD_JObj* jobj1;
    HSD_JObj* jobj;
    s32 frame;
    s32 next;
    s32 c;
    DynamicModelDesc** arch;

    if (gmGetPlyRiderKind(kind) == 1) {
        if (gmGetPlyViewNum() == 1) {
            return;
        }
        if (gmGetPlyViewNum() == 2) {
            arch = s->scene_models[1][0];
        } else {
            arch = s->scene_models[1][1];
        }
    } else if (gmGetPlyRiderKind(kind) == 2) {
        if (gmGetPlyViewNum() == 1) {
            return;
        }
        if (gmGetPlyViewNum() == 2) {
            arch = s->scene_models[2][0];
        } else {
            arch = s->scene_models[2][1];
        }
    } else {
        if (gmGetPlyViewNum() == 1) {
            return;
        }
        if (gmGetPlyViewNum() == 2) {
            arch = s->scene_models[0][0];
        } else {
            arch = s->scene_models[0][1];
        }
    }
    gobj = ifCreatePlayerElement(idx, (*arch)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifPlyNmThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *arch, 0.0f, 0.0f);
    ifAddData(gobj, 0x21, kind, idx);
    c = gmGetPlyColor(kind);
    next = kind + 1;
    frame = gmGetColorAnimFrame(c);
    if (gmGetPlyRiderKind(kind) == 1) {
        if (w->screen_split == 2) {
            jobj2 = GObj_GetJObjAtIndex(gobj, 2);
            jobj1 = GObj_GetJObjAtIndex(gobj, 1);
        } else {
            jobj2 = GObj_GetJObjAtIndex(gobj, 2);
            jobj1 = GObj_GetJObjAtIndex(gobj, 1);
        }
    } else if (gmGetPlyRiderKind(kind) == 2) {
        if (w->screen_split == 2) {
            jobj2 = GObj_GetJObjAtIndex(gobj, 2);
            jobj1 = GObj_GetJObjAtIndex(gobj, 1);
        } else {
            jobj2 = GObj_GetJObjAtIndex(gobj, 2);
            jobj1 = GObj_GetJObjAtIndex(gobj, 1);
        }
    } else {
        if (w->screen_split == 2) {
            jobj2 = GObj_GetJObjAtIndex(gobj, 2);
            jobj1 = GObj_GetJObjAtIndex(gobj, 1);
        } else {
            jobj2 = GObj_GetJObjAtIndex(gobj, 2);
            jobj1 = GObj_GetJObjAtIndex(gobj, 1);
        }
    }
    JObj_SetMObjAnimFrameAndRate(jobj1, frame, 0.0f);
    JObj_PauseTOBJAnimOnFrame(jobj1, frame);
    JObj_SetMObjAnimFrameAndRate(jobj2, frame, 0.0f);
    JObj_PauseTOBJAnimOnFrame(jobj2, next);
    s->gobj[idx] = gobj;
}

void ifDestroyAllPlyNm(void) {
    s32 i;
    IfPlyCharSceneSetMP* s;
    IfWork* w = ifGetWork();
    s = &w->plynm;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
