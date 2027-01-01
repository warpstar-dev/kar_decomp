#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/iflib.h"
#include "game/gmglobal.h"
#include "game/grlib.h"
#include "game/lbairride.h"

void ifShowCitymap(void) {
    IfWork* w = ifGetWork();
    if (w->citymap.gobj != NULL) {
        ifSetVisible(w->citymap.gobj);
    }
}

void ifHideCitymap(void) {
    IfWork* w = ifGetWork();
    if (w->citymap.gobj != NULL) {
        ifSetHidden(w->citymap.gobj);
    }
}

void ifMiniMapThink(HSD_GObj* gobj) {
}

void ifLoadCitymapSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->citymap.scene_models, (char*)"ScInfCitymap_scene_models", 0);
}

void ifCreateMiniMap(void) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    Vec3 scale;
    Vec3 pos;
    f32 s;

    gobj = (void*)GObj_Create(0x1B, 0x1A, 0);
    jobj = HSD_JObjLoadJoint((*w->citymap.scene_models)->joint);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, ifRenderIfVisible, 0x13, 1);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    HSD_GObj_SetupProc(gobj, ifMiniMapThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *w->citymap.scene_models, 0.0f, 0.0f);
    ifAddData(gobj, 0x15, 0, 0);
    s = 0.8f * (grGetStageMinimapScale() / 0.25f);
    scale.z = s;
    scale.y = s;
    scale.x = s;
    HSD_JObjSetScale(jobj, &scale);
    HSD_JObjGetTranslation(jobj, &pos);
    pos.x -= 3.0f;
    pos.z += 1.0f;
    HSD_JObjSetTranslate(jobj, &pos);
    w->citymap.gobj = gobj;
}

void ifDestroyCitymap(void) {
    IfWork* w = ifGetWork();
    if (w->citymap.gobj != NULL) {
        ifDestroyGObj(w->citymap.gobj);
        w->citymap.gobj = NULL;
    }
}
