#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"

void MnRadar_PlyNumThink(HSD_GObj* gobj) {
}

void mnLoadRadarctPlynmSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetRadarctArchive(), &d->radarct.plynm, "ScMenRadarctPlynm_scene_models", 0);
}

void MnRadar_CreatePlyNum(s32 player, s32 idx) {
    Vec3 pos;
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** arch;
    s32 color;
    s32 frame;

    s = &mnGetGlobal()->radarct.plynm;
    arch = s->scene_models;
    gobj = mnCreateElementGObj((*arch)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, MnRadar_PlyNumThink, 1);
    mnAddAnim(jobj, *arch, 0.0f, 1.0f);
    mnAddElementData(gobj, 0xB2);
    color = gmGetPlyColor(player);
    frame = gmGetColorAnimFrame(color);
    if (gmGetPlyPKind(player) == 1) {
        frame = 8;
        player = 5;
    }
    JObj_SetFrameAndRateMOBJ(jobj, frame, 0.0f);
    JObj_SetFrameAndRateTOBJ(jobj, player, 0.0f);
    mnGetRadarctPosPos(idx, &pos, NULL);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[idx] = gobj;
}

static inline void clear(s32 i) {
    MnGlobal* d = (MnGlobal*)((u8*)mnGetGlobal() + i * 4);
    if (d->radarct.plynm.gobj[0] != NULL) {
        HSD_GObjFree(d->radarct.plynm.gobj[0]);
        d->radarct.plynm.gobj[0] = NULL;
    }
}

void mnDestroyRadarctPlynm(void) {
    s32 i;

    (u8*)mnGetGlobal();
    for (i = 0; i < 4; i++) {
        clear(i);
    }
}
