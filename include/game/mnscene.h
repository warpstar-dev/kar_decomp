#ifndef _GAME_MNSCENE_H_
#define _GAME_MNSCENE_H_

/*
 * what the menu screens create from their scene data; the same bodies stood in 44 units, one per screen.
 */

#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/mnglobal.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/lobj.h"
#include "game/lblight.h"
#include "game/lbcamera.h"
#include "game/mnlib.h"
#include "sysdolphin/baselib/gobjgxlink.h"

static inline HSD_GObj* mnMakeLight(SceneDesc* desc) {
    HSD_LightDesc* v = desc->lights[0]->desc;
    HSD_GObj* g = GObj_Create(0x26, 0x20, 0);
    GObj_AddObject(g, HSD_GObj_LightKind, HSD_LObjLoadDesc(v));
    GObj_SetupGXLink(g, HSD_GObj_LObjCallback, 0, 0);
    return g;
}

static inline HSD_GObj* mnMakeCamera(SceneDesc* desc, s32 cls, s32 prio, u64 mask) {
    union HSD_CObjDesc* v = desc->cameras->desc;
    HSD_GObj* g = GObj_Create(cls, 0x11, 0);
    GObj_AddObject(g, HSD_GObj_CameraKind, lbcamera_LoadDescUpdateAspect(v));
    GObj_SetupGXLinkMax(g, mnCObjThink, prio);
    g->gxlink_prios = mask;
    return g;
}

#endif
