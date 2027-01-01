#include "types.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbairride.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/os/OSError.h"
#include "game/mnmenu.h"
#include "game/mnbestrapbg.h"

void mnBestrapPosLoadSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetBestrapArchive(), &d->sboard.pos, "ScMenSboardPos_scene_models", 0);
}

void mnBestrapPosCreate(void) {
    MnGlobal* p;
    HSD_GObj* gobj;
    MnSboardPosPanel* d;

    p = mnGetGlobal();
    gobj = mnCreateElementGObj((*p->sboard.pos.scene_models)->joint);
    d = mnAddElementData(gobj, 0xC4);
    d->jobj[0] = GObj_GetJObjAtIndex(gobj, 0x1);
    d->jobj[1] = GObj_GetJObjAtIndex(gobj, 0x3);
    d->jobj[2] = GObj_GetJObjAtIndex(gobj, 0x4);
    d->jobj[3] = GObj_GetJObjAtIndex(gobj, 0x5);
    d->jobj[4] = GObj_GetJObjAtIndex(gobj, 0x6);
    d->jobj[5] = GObj_GetJObjAtIndex(gobj, 0x7);
    d->jobj[6] = GObj_GetJObjAtIndex(gobj, 0x8);
    d->jobj[7] = GObj_GetJObjAtIndex(gobj, 0x9);
    d->jobj[8] = GObj_GetJObjAtIndex(gobj, 0xA);
    d->jobj[9] = GObj_GetJObjAtIndex(gobj, 0x2);
    p->sboard.pos.gobj[0] = gobj;
}

void mnBestrapPosDestroy(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->sboard.pos.gobj[0] != NULL) {
        HSD_GObjFree(d->sboard.pos.gobj[0]);
        d->sboard.pos.gobj[0] = NULL;
    }
}

void mnBestrapPosGetPos(u8 i, u8 mode, Vec3* out)
{
    MnGlobal* d = mnGetGlobal();
    if (i > 9) {
        OSReport("mnBestrapPosGetPos(): bad line %d\n", i);
    } else if (mode != 2 && mode != 1) {
        OSReport("mnBestrapPosGetPos(): Left? or Right?\n");
    } else {
        MnSboardPosPanel* u;
        u = d->sboard.pos.gobj[0]->user_data;
        HSD_JObjGetTranslation(u->jobj[i], out);
        if (mode & 1) {
            out->x = HSD_JObjGetTranslationX(u->jobj[9]);
        }
    }
}
