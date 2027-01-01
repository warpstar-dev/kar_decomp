#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnlib.h"

void mnResultPlynum2Think(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultPlynum2Panel* d = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultBoard2PlynumPos(d->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultPlynum2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.plynum2, "ScMenResultPlynum2_scene_models", 0);
}

void mnCreateResultPlynum2(s8 slot, s8 port, s8 color) {
    MnSceneSet2* s = &mnGetGlobal()->result.plynum2;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultPlynum2Panel* o;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultPlynum2Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    o = mnAddElementData(gobj, 0x74);
    o->slot = slot;
    o->port = port;
    o->color = color;
    JObj_SetFrameAndRateMOBJ(jobj, color, 0.0f);
    JObj_SetFrameAndRateTOBJ(jobj, port, 0.0f);
    mnGetResultBoard2PlynumPos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[slot] = gobj;
}

static inline void kill(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->result.plynum2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultPlynum2(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        kill(i);
    }
}
