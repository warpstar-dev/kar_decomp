#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/iflib.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbaudio.h"

void ifShowRetire(s32 i) {
    IfWork* w = ifGetWork();
    if (w->retire.gobj[i] != NULL) {
        ifSetVisible(w->retire.gobj[i]);
    }
}

void ifHideRetire(s32 i) {
    IfWork* w = ifGetWork();
    if (w->retire.gobj[i] != NULL) {
        ifSetHidden(w->retire.gobj[i]);
    }
}

void ifRetireThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void ifLoadRetireSceneModels(void) {
    IfPlySceneSet* p = &ifGetWork()->retire;
    struct HSD_Archive** arch = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, p, "ScInfRetire1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, p, "ScInfRetire2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, p, "ScInfRetire4_scene_models", 0);
        break;
    }
}

void ifCreateRetire(s32 idx, s32 sub) {
    IfPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfWork* w = ifGetWork();
    s = &w->retire;

    if (idx >= 4 || sub >= 4) {
        return;
    }
    gobj = ifCreatePlayerElementAtPos(sub, (*s->scene_models)->joint, ifRender, 2);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifRetireThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 1.0f);
    ifAddData(gobj, 0x2D, idx, sub);
    s->gobj[sub] = gobj;
    lbaudio_PlaySFXFullVolume(SFX_info_retire);
}

void ifDestroyAllRetire(void) {
    s32 i;
    IfWork* w = ifGetWork();
    IfPlySceneSet* s = &w->retire;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
