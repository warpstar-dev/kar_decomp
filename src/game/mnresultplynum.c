#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnpanel.h"

void mnResultPlynumThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultBoardPlynumPos(&pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultPlynumSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.plynum, "ScMenResultPlynum_scene_models", 0);
}

void mnCreateResultPlynum(s8 port, s8 color) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultPlynumPanel* u;
    Vec3 pos;
    gobj = mnCreateGObj((*d->result.plynum.scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultPlynumThink, 1);
    mnAddAnim(jobj, *d->result.plynum.scene_models, 0.0f, 0.0f);
    u = mnAddElementData(gobj, 0x69);
    u->port = port;
    u->color = color;
    JObj_SetFrameAndRateMOBJ(jobj, color, 0.0f);
    JObj_SetFrameAndRateTOBJ(jobj, port, 0.0f);
    mnGetResultBoardPlynumPos(&pos);
    HSD_JObjSetTranslate(jobj, &pos);
    d->result.plynum.gobj[0] = gobj;
}

void mnDestroyResultPlynum(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.plynum.gobj[0] != NULL) {
        HSD_GObjFree(d->result.plynum.gobj[0]);
        d->result.plynum.gobj[0] = NULL;
    }
}
