#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/iflib.h"
#include "game/lbcamera.h"
#include "game/lbarchive.h"
#include "game/grlib.h"
#include "game/lbairride.h"

void ifShowCitymapEvent(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->citymapevent.gobj[idx] != NULL) {
        ifSetVisible(w->citymapevent.gobj[idx]);
    }
}

void ifHideCitymapEvent(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->citymapevent.gobj[idx] != NULL) {
        ifSetHidden(w->citymapevent.gobj[idx]);
    }
}

void ifCitymapEventThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

u8 String__ScInfCitymapevent_scene_models[0x20] = "ScInfCitymapevent_scene_models";

void ifLoadCitymapEventSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->citymapevent.scene_models, (char*)String__ScInfCitymapevent_scene_models, 0);
}

static void ifCitymapEventGX(HSD_GObj* gobj, u32 pass) {
    IfData* ud;
    IfWork* w;
    HSD_JObj* jobj;
    Vec3 pos;
    Vec3 out;
    f32 s;

    w = ifGetWork();
    ud = gobj->user_data;
    jobj = gobj->hsd_obj;
    if (!ud->shown) {
        return;
    }
    if (pass == 0) {
        ud->u.citymapevent.placed = 0;
    } else if (ud->u.citymapevent.placed == 0) {
        return;
    } else {
        goto draw;
    }
    pos = ud->u.citymapevent.pos;
    s = 0.05f * grGetStageMinimapScale();
    pos.x *= s;
    pos.y *= s;
    pos.z *= s;
    if (lbcamera_ProjectWorldToScreenChecked(w->map_camera->hsd_obj, &pos, &out, 1) == 0) {
        return;
    }
    out.x *= 0.1f;
    out.y *= 0.1f;
    HSD_JObjSetTranslateX(jobj, out.x);
    HSD_JObjSetTranslateY(jobj, -out.y);
    HSD_JObjSetTranslateZ(jobj, 0.0f);
    ud->u.citymapevent.placed = 1;
draw:
    HSD_GObj_JObjCallback(gobj, pass);
}

void ifCreateCitymapEvent(s32 idx, Vec3* v) {
    IfPlySceneSet* res = &ifGetWork()->citymapevent;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* ud;

    gobj = (void*)GObj_Create(0x1B, 0x1A, 0);
    jobj = HSD_JObjLoadJoint((*res->scene_models)->joint);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, ifCitymapEventGX, 0x14, 1);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    HSD_GObj_SetupProc(gobj, ifCitymapEventThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *res->scene_models, 0.0f, 1.0f);
    ud = ifAddData(gobj, 0x45, 0, 0);
    ud->u.citymapevent.placed = 0;
    ud->u.citymapevent.pos = *v;
    res->gobj[idx] = gobj;
}

void ifSetCitymapEventPos(s32 idx, Vec3* v) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj = w->citymapevent.gobj[idx];
    if (gobj != NULL) {
        IfData* ud = gobj->user_data;
        ud->u.citymapevent.pos = *v;
    }
}

void ifDestroyAllCitymapEvent(void) {
    IfWork* w = ifGetWork();
    IfPlySceneSet* s = &w->citymapevent;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
