#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnShowSelstadiumCursor(void) {
    HSD_GObj* gobj = mnGetGlobal()->selstadium.cursor.gobj[0];
    if (gobj != NULL) {
        mnShowElement(gobj);
    }
}

void mnHideSelstadiumCursor(void) {
    HSD_GObj* gobj = mnGetGlobal()->selstadium.cursor.gobj[0];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

void mnSelstadiumCursorThink(HSD_GObj* gobj) {
}

void mnLoadSelstadiumCursorSceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelstadiumArchive(), &p->selstadium.cursor, "ScMenSelstadiumCursor_scene_models", 0);
}

void mnCreateSelstadiumCursor(void) {
    MnGlobal* p;
    HSD_GObj* gobj;

    p = mnGetGlobal();
    gobj = mnCreateElementGObj((*p->selstadium.cursor.scene_models)->joint);
    HSD_GObj_SetupProc(gobj, mnSelstadiumCursorThink, 1);
    mnAddElementData(gobj, 0x1B);
    p->selstadium.cursor.gobj[0] = gobj;
}

void mnDestroySelstadiumCursor(void) {
    MnGlobal* p = mnGetGlobal();
    if (p->selstadium.cursor.gobj[0] != NULL) {
        HSD_GObjFree(p->selstadium.cursor.gobj[0]);
        p->selstadium.cursor.gobj[0] = NULL;
    }
}
