#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/ifwork.h"
#include "game/lbcamera.h"
#include "game/lbarchive.h"
#include "game/gmglobal.h"
#include "game/grlib.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"
#include "game/iflib.h"

void ifShowMmapstart(void) {
    IfWork* w = ifGetWork();
    if (w->mmapstart.gobj != NULL) {
        ifSetVisible(w->mmapstart.gobj);
    }
}

void ifHideMmapstart(void) {
    IfWork* w = ifGetWork();
    if (w->mmapstart.gobj != NULL) {
        ifSetHidden(w->mmapstart.gobj);
    }
}

void ifMmapstartThink(HSD_GObj* gobj) {
}

void ifLoadMmapstartSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->mmapstart.scene_models, "ScInfMmapstart_scene_models", 0);
}

static void ifMmapstartGX(HSD_GObj* gobj, u32 pass) {
    Vec3 pos;
    Vec3 out;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 e;
    Vec3 adj;
    f32 scale;
    IfWork* w = ifGetWork();
    IfData* d = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;

    if (!d->shown) {
        return;
    }
    if (pass == 0) {
        d->u.mmapstart.placed = 0;
    } else {
        if (d->u.mmapstart.placed != 0) {
            goto draw;
        }
        return;
    }
    {
        grGetStartpos(0, &a, &c, &e);
        grGetStartpos(3, &b, &c, &e);
        pos.x = 0.5f * (a.x + b.x);
        pos.y = 0.5f * (a.y + b.y);
        pos.z = 0.5f * (a.z + b.z);
        scale = 0.05f * grGetStageMinimapScale();
        pos.x *= scale;
        pos.y *= scale;
        pos.z *= scale;
        grGetStageMinimapOffset(&adj);
        pos.x += adj.x;
        pos.y += adj.y;
        pos.z += adj.z;
        if (!lbcamera_ProjectWorldToScreenChecked(w->map_camera->hsd_obj, &pos, &out, 1)) {
            return;
        }
        out.x *= 0.1f;
        out.y *= 0.1f;
        HSD_JObjSetTranslateX(jobj, out.x);
        HSD_JObjSetTranslateY(jobj, -out.y);
        HSD_JObjSetTranslateZ(jobj, 0.0f);
        d->u.mmapstart.placed = 1;
    }
draw:
    HSD_GObj_JObjCallback(gobj, pass);
}

void ifCreateMmapstart(void) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* d;

    if (gmIsInStadium() == 1) {
        switch (gmGetCurrentStadiumGroup()) {
        case 4:
        case 5:
        case 7:
            return;
        }
    }
    gobj = (void*)GObj_Create(0x1B, 0x1A, 0);
    jobj = HSD_JObjLoadJoint((*w->mmapstart.scene_models)->joint);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, ifMmapstartGX, 0x14, 1);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    HSD_GObj_SetupProc(gobj, ifMmapstartThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *w->mmapstart.scene_models, 0.0f, 0.0f);
    d = ifAddData(gobj, 0x14, 0, 0);
    d->u.mmapstart.placed = 0;
    w->mmapstart.gobj = gobj;
}

void ifDestroyMmapstartMarker(void) {
    IfWork* w = ifGetWork();
    if (w->mmapstart.gobj != NULL) {
        ifDestroyGObj(w->mmapstart.gobj);
        w->mmapstart.gobj = NULL;
    }
}
