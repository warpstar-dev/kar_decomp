#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

static inline void upd(HSD_GObj* gobj) {
    MnResultRposPanel* u = gobj->user_data;
    s32 i;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(u->jobjs[i], NULL, &u->pos[i]);
    }
}

void mnSkipResultRposIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.rpos.gobj[0];
    MnResultRposPanel* u;
    s32 i;
    if (gobj != NULL) {
        u = gobj->user_data;
        for (i = 0; i < 4; i++) {
            JObj_SetFrameAndRate(u->jobjs[i], HSD_AObjGetEndFrame(u->jobjs[i]->aobj), 0.0f);
        }
        upd(gobj);
    }
}

void mnGetResultRposPos(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.rpos.gobj[0];
    if (gobj != NULL) {
        MnResultRposPanel* u = gobj->user_data;
        Vec3* p = u->pos;
        out[0] = p[i];
    }
}

static void mnResultRposThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
    upd(gobj);
}

void mnLoadResultRposSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.rpos, "ScMenResultRpos_scene_models", 0);
}

void mnCreateResultRpos(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultRposPanel* u;
    gobj = mnCreateGObj((*d->result.rpos.scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultRposThink, 1);
    mnAddAnim(jobj, *d->result.rpos.scene_models, 0.0f, 1.0f);
    u = mnAddElementData(gobj, 0x6F);
    u->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    u->jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
    u->jobjs[2] = GObj_GetJObjAtIndex(gobj, 3);
    u->jobjs[3] = GObj_GetJObjAtIndex(gobj, 4);
    d->result.rpos.gobj[0] = gobj;
    upd(gobj);
}

void mnDestroyResultRpos(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.rpos.gobj[0] != NULL) {
        HSD_GObjFree(d->result.rpos.gobj[0]);
        d->result.rpos.gobj[0] = NULL;
    }
}
