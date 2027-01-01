#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnGetResultPos2Pos(s8 i, Vec3* out) {
    HSD_GObj* gobj = mnGetGlobal()->result.pos2.gobj[0];
    if (gobj != NULL) {
        MnResultPos2Panel* o = gobj->user_data;
        *out = o->world_pos[i];
    }
}

static inline void updA6(HSD_GObj* gobj) {
    MnResultPos2Panel* o = gobj->user_data;
    s32 j;
    for (j = 0; j < 2; j++) {
        JObj_GetWorldPosition(o->jobjs[j], NULL, &o->world_pos[j]);
    }
}

void mnResultPos2Think(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
    updA6(gobj);
}

void mnLoadResultPos2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.pos2, "ScMenResultPos2_scene_models", 0);
}

void mnCreateResultPos2(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->result.pos2.scene_models)->joint, 2, 0);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultPos2Panel* o;
    HSD_GObj_SetupProc(gobj, mnResultPos2Think, 1);
    mnAddAnim(jobj, *d->result.pos2.scene_models, 0.0f, 1.0f);
    o = mnAddElementData(gobj, 0x75);
    o->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    o->jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
    d->result.pos2.gobj[0] = gobj;
    updA6(gobj);
}

void mnDestroyResultPos2(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.pos2.gobj[0] != NULL) {
        HSD_GObjFree(d->result.pos2.gobj[0]);
        d->result.pos2.gobj[0] = NULL;
    }
}
