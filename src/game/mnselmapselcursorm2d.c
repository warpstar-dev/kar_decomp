#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"

void mnSetSelmapSelcursorm2dSlot(s8 slot) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selmapm2d.selcursor.gobj[0];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        MnSelmapM2dSelcursorPanel* user = gobj->user_data;
        Vec3 pos;
        user->slot = slot;
        mnGetSelmapPosm2dPos(user->slot, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
    }
}

void mnSetSelmapSelcursorm2dPort(s8 ctrl_port) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selmapm2d.selcursor.gobj[0];
    if (gobj != NULL) {
        ((MnSelmapM2dSelcursorPanel*)gobj->user_data)->ctrl_port = ctrl_port;
        JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, ctrl_port, *d->selmapm2d.selcursor.scene_models, 0.0f, 1.0f);
    }
}

static void mnSelmapSelcursorm2dThink(HSD_GObj* gobj) {
    MnSelmapM2dSelcursorPanel* user;
    HSD_JObj* jobj;
    Vec3 pos;
    mnGetGlobal();
    jobj = gobj->hsd_obj;
    user = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetSelmapPosm2dPos(user->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadSelmapSelcursorm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapm2dArchive(), &d->selmapm2d.selcursor, "ScMenSelmapSelcursorm2d_scene_models", 0);
}

void mnCreateSelmapSelcursorm2d(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->selmapm2d.selcursor.scene_models)->joint, 2, 0x28);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnSelmapM2dSelcursorPanel* user;
    Vec3 pos;

    HSD_GObj_SetupProc(gobj, mnSelmapSelcursorm2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->selmapm2d.selcursor.scene_models, 0.0f, 1.0f);
    user = mnAddElementData(gobj, 0x2B);
    user->slot = 0;
    user->ctrl_port = 0;
    mnGetSelmapPosm2dPos(user->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    d->selmapm2d.selcursor.gobj[0] = gobj;
}

void mnDestroySelmapSelcursorm2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmapm2d.selcursor.gobj[0] != NULL) {
        HSD_GObjFree(d->selmapm2d.selcursor.gobj[0]);
        d->selmapm2d.selcursor.gobj[0] = NULL;
    }
}
