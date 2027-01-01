#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"

s32 mnSelplyBoardm2dFrameTable[] = { 0, 10, 20, 21 };

void mnSetSelplyBoardm2dKind(s8 i, s8 a, s8 b) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplym2d.board.gobj[0] != NULL) {
        MnSelplyM2dBoardPanel* it = d->selplym2d.board.gobj[0]->user_data;
        s32 v;
        it->pkind[i] = a;
        it->color[i] = b;
        v = mnSelplyBoardm2dFrameTable[a];
        if (a < 2) {
            v += b;
        }
        JObj_SetFrameAndRate(it->jobjs[i], v, 0.0f);
    }
}

void mnSelplyBoardm2dThink(HSD_GObj* gobj) {
}

void mnLoadSelplyBoardm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.board, "ScMenSelplyBoardm2d_scene_models", 0);
}

void mnCreateSelplyBoardm2d(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyM2dBoardPanel* it;
    d = mnGetGlobal();
    gobj = mnCreateGObj((*d->selplym2d.board.scene_models)->joint, 1, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyBoardm2dThink, 1);
    mnAddAnim(jobj, *d->selplym2d.board.scene_models, 0.0f, 0.0f);
    it = mnAddElementData(gobj, 0x33);
    it->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    it->jobjs[1] = GObj_GetJObjAtIndex(gobj, 7);
    it->jobjs[2] = GObj_GetJObjAtIndex(gobj, 0xD);
    it->jobjs[3] = GObj_GetJObjAtIndex(gobj, 0x13);
    d->selplym2d.board.gobj[0] = gobj;
}

void mnDestroySelplyBoardm2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplym2d.board.gobj[0] != NULL) {
        HSD_GObjFree(d->selplym2d.board.gobj[0]);
        d->selplym2d.board.gobj[0] = NULL;
    }
}
