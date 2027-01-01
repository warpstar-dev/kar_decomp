#include "types.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbcamera.h"
#include "game/iflib.h"
#include "game/lbairride.h"
#include "game/gmglobal.h"

void ifShowMapbase(void) {
    IfWork* w = ifGetWork();
    if (w->mapbase.gobj != NULL) {
        ifSetVisible(w->mapbase.gobj);
    }
}

void ifHideMapbase(void) {
    IfWork* w = ifGetWork();
    if (w->mapbase.gobj != NULL) {
        ifSetHidden(w->mapbase.gobj);
    }
}

void ifMapbaseThink(HSD_GObj* gobj) {
}

/* The map base panel */
void ifLoadMapbaseSceneModels(void) {
    IfSceneSet* p = &ifGetWork()->mapbase;
    struct HSD_Archive** arc = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 3:
        lbArchive_LoadSections(*arc, &p->scene_models, "ScInfMapbase_scene_models", 0);
        break;
    }
}

void ifMapbaseGX(HSD_GObj* gobj, u32 pass) {
    HSD_Scissor r;
    IfData* ud = gobj->user_data;
    s32 b;

    if (ud->shown) {
        b = ud->view_player;
        switch (*(s8*)ifGetWork()) {
        case 2:
            PlyView_GetHalfScissor(b, &r);
            GXSetScissor(r.left, r.top, r.right - r.left, r.bottom - r.top);
            break;
        case 3:
        case 4:
            PlyView_GetQuarterScissor(b, &r);
            GXSetScissor(r.left, r.top, r.right - r.left, r.bottom - r.top);
            break;
        }
        HSD_GObj_JObjCallback(gobj, pass);
        PlyView_GetFullscreenScissor(&r);
        GXSetScissor(r.left, r.top, r.right - r.left, r.bottom - r.top);
    }
}

void ifCreateMapbase(void) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    s32 i;
    IfData* ud;

    if (gmGetPlyViewNum() == 3) {
        desc = w->mapbase.scene_models;
        for (i = 0; i < 4; i++) {
            if (!plGetCameraFlag(i) || i != plGetViewIndex(i)) {
                break;
            }
        }
        gobj = GObj_Create(0x1B, 0x1A, 0);
        jobj = HSD_JObjLoadJoint((*desc)->joint);
        GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
        GObj_SetupGXLink(gobj, ifMapbaseGX, 0x12, 1);
        JObj_SetAllMOBJFlags(jobj, 0x28000000);
        ud = w->gpos.gobj->user_data;
        HSD_JObjSetTranslate(jobj, &ud->u.mapbase.pos[i]);
        HSD_GObj_SetupProc(gobj, ifMapbaseThink, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 0.0f);
        ifAddData(gobj, 0x49, 0, i);
        w->mapbase.gobj = gobj;
    }
}

void ifDestroyMapbase(void) {
    IfWork* w = ifGetWork();
    if (w->mapbase.gobj != NULL) {
        ifDestroyGObj(w->mapbase.gobj);
        w->mapbase.gobj = NULL;
    }
}
