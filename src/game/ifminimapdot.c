#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbcamera.h"
#include "game/lbarchive.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "game/grlib.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"

void ifShowMiniMapDot(s32 i) {
    IfWork* w = ifGetWork();
    if (w->mmapply.gobj[i] != NULL) {
        ifSetVisible(w->mmapply.gobj[i]);
    }
}

void ifHideMiniMapDot(s32 i) {
    IfWork* w = ifGetWork();
    if (w->mmapply.gobj[i] != NULL) {
        ifSetHidden(w->mmapply.gobj[i]);
    }
}

static void ifMiniMapDotThink(HSD_GObj* gobj) {
    IfData* d = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    s32 kind;
    s32 color;
    s32 frame;

    if (gmGetIntroState() < 1 || gmGetIntroState() > 3) {
        if (d->u.mmapply.wait > 0) {
            d->u.mmapply.wait--;
        } else {
            d->u.mmapply.player = gmGetMiniMapDotPly(d->u.mmapply.slot);
            if (d->u.mmapply.player != 5) {
                kind = d->u.mmapply.player;
                color = gmGetPlyColor(kind);
                frame = gmGetColorAnimFrame(color);
                if (gmGetPlyPKind(kind) == 1) {
                    frame = 8;
                }
                JObj_SetMObjAnimFrameAndRate(jobj, frame, 0.0f);
                if (gmGetRaceGoal(kind)) {
                    JObj_SetMObjAnimFrameAndRate(jobj, 8, 0.0f);
                }
            }
        }
    }
}

void ifIndexMapPlySymbol(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->mmapply, "ScInfMmapply_scene_models", 0);
}

static void ifMiniMapDotGX(HSD_GObj* gobj, u32 pass) {
    Vec3 pos;
    Vec3 out;
    Vec3 adj;
    f32 scale;
    IfWork* w = ifGetWork();
    IfData* d = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;

    if (!d->shown) {
        return;
    }
    if (pass == 0) {
        d->u.mmapply.on_screen = 0;
    } else {
        if (d->u.mmapply.on_screen != 0) {
            goto draw;
        }
        return;
    }
    {
        if (gmGetIntroState() >= 1 && gmGetIntroState() <= 3) {
            pos = d->u.mmapply.pos;
        } else if (d->u.mmapply.player == 5) {
            pos = d->u.mmapply.pos;
        } else {
            plGetPosition(d->u.mmapply.player, &pos);
        }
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
        d->u.mmapply.on_screen = 1;
    }
draw:
    HSD_GObj_JObjCallback(gobj, pass);
}

void ifCreateMiniMapDot(s32 slot) {
    Vec3 scale;
    IfSceneSet5* res = &ifGetWork()->mmapply;
    HSD_GObj* gobj = GObj_Create(0x1B, 0x1A, 0);
    HSD_JObj* jobj = HSD_JObjLoadJoint((*res->scene_models)->joint);
    IfData* d;
    s32 kind;
    s32 color;
    s32 frame;

    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, ifMiniMapDotGX, 0x14, 1);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    HSD_GObj_SetupProc(gobj, ifMiniMapDotThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *res->scene_models, 0.0f, 0.0f);
    d = ifAddData(gobj, 0x13, 0, 0);
    d->u.mmapply.on_screen = 0;
    d->u.mmapply.wait = 10;
    d->u.mmapply.slot = slot;
    d->u.mmapply.player = gmGetMiniMapDotPly(slot);
    if (d->u.mmapply.player == 5) {
        res->gobj[slot] = gobj;
        ifDestroyMiniMapDot(slot);
        return;
    }
    kind = d->u.mmapply.player;
    color = gmGetPlyColor(kind);
    frame = gmGetColorAnimFrame(color);
    if (gmGetPlyPKind(kind) == 1) {
        frame = 8;
    }
    JObj_SetMObjAnimFrameAndRate(jobj, frame, 0.0f);
    HSD_JObjGetScale(jobj, &scale);
    if (gmIsInCity() == 1) {
        scale.x *= 1.2f;
        scale.y *= 1.2f;
        scale.z *= 1.2f;
    }
    HSD_JObjSetScale(jobj, &scale);
    plGetPosition(d->u.mmapply.player, &d->u.mmapply.pos);
    res->gobj[slot] = gobj;
}

void ifCreateAllMiniMapDot(void) {
    s32 i;
    for (i = 4; i >= 0; i--) {
        ifCreateMiniMapDot(i);
    }
}

void ifDestroyMiniMapDot(s32 i) {
    IfWork* w = ifGetWork();
    if (w->mmapply.gobj[i] != NULL) {
        ifDestroyGObj(w->mmapply.gobj[i]);
        w->mmapply.gobj[i] = NULL;
    }
}

static inline void remove_one(s32 i) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + i * 4);
    if (w->mmapply.gobj[0] != NULL) {
        ifDestroyGObj(w->mmapply.gobj[0]);
        w->mmapply.gobj[0] = NULL;
    }
}

void ifDestroyAllMiniMapDot(void) {
    IfWork* w = ifGetWork();
    s32 i;
    for (i = 0; i < 5; i++) {
        remove_one(i);
    }
}
