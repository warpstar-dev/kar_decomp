#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSkipResultRetireIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.retire.gobj[0];
    if (gobj != NULL) {
        JObj_SetFrameAndRate(gobj->hsd_obj, 0x32, 0.0f);
    }
}

static void mnResultRetireThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadResultRetireSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.retire, "ScMenResultRetire_scene_models", 0);
}

void mnCreateResultRetire(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    gobj = mnCreateGObj((*d->result.retire.scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultRetireThink, 1);
    mnAddAnim(jobj, *d->result.retire.scene_models, 0.0f, 1.0f);
    mnAddElementData(gobj, 0x6A);
    d->result.retire.gobj[0] = gobj;
}

void mnDestroyResultRetire(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.retire.gobj[0] != NULL) {
        HSD_GObjFree(d->result.retire.gobj[0]);
        d->result.retire.gobj[0] = NULL;
    }
}
