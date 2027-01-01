#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"

void mnSelectCursor(s8 selected, s8 broadband) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.cursor.gobj[0];
    if (gobj != NULL) {
        MnMainMenuCursorPanel* p = gobj->user_data;
        s8 n;
        p->selected = selected;
        p->broadband = broadband;
        if (selected == 4 && !broadband) {
            n = 3;
        } else {
            n = 1;
        }
        JObj_SetFrameAndRate(p->jobj[p->selected], n, 0.0f);
    }
}

void mnDeselectCursor(s8 a, s8 b) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.cursor.gobj[0];
    if (gobj != NULL) {
        MnMainMenuCursorPanel* p = gobj->user_data;
        s8 n;
        if (a == 4 && !b) {
            n = 2;
        } else {
            n = 0;
        }
        JObj_SetFrameAndRate(p->jobj[a], n, 0.0f);
        p->selected = 0;
    }
}

void mnReopenCursor(void) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.cursor.gobj[0];
    if (gobj != NULL) {
        MnMainMenuCursorPanel* p = gobj->user_data;
        s32 i;
        s32 n;
        p->animating = 1;
        p->timer = 0;
        p->shown = 0;
        for (i = 0; i < 5; i++) {
            if (i == p->selected) {
                if (i == 4 && !p->broadband) {
                    n = 3;
                } else {
                    n = 1;
                }
                JObj_SetFrameAndRate(p->jobj[i], n, 0.0f);
            } else {
                if (i == 4 && !p->broadband) {
                    n = 2;
                } else {
                    n = 0;
                }
                JObj_SetFrameAndRate(p->jobj[i], n, 0.0f);
            }
            HSD_JObjSetFlagsAll(p->jobj[i], 0x10);
        }
    }
}

void mnClearCursor(void) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.cursor.gobj[0];
    if (gobj != NULL) {
        MnMainMenuCursorPanel* p = gobj->user_data;
        s32 i;
        p->animating = 0;
        p->timer = 0;
        p->shown = 0;
        for (i = 0; i < 5; i++) {
            HSD_JObjSetFlagsAll(p->jobj[i], 0x10);
        }
    }
}

void mnOpenCursor(void) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.cursor.gobj[0];
    if (gobj != NULL) {
        MnMainMenuCursorPanel* p = gobj->user_data;
        s32 i;
        s32 n;
        p->animating = 1;
        p->timer = 0;
        p->shown = 0;
        for (i = 0; i < 5; i++) {
            if (i == p->selected) {
                if (i == 4 && !p->broadband) {
                    n = 3;
                } else {
                    n = 1;
                }
                JObj_SetFrameAndRate(p->jobj[i], n, 0.0f);
            } else {
                if (i == 4 && !p->broadband) {
                    n = 2;
                } else {
                    n = 0;
                }
                JObj_SetFrameAndRate(p->jobj[i], n, 0.0f);
            }
            HSD_JObjSetFlagsAll(p->jobj[i], 0x10);
        }
    }
}

s8 var_mnCursorShowTimes[8] = { 5, 10, 15, 20, 25, 0, 0, 0 };

static void mnCursorThink(HSD_GObj* gobj) {
    MnMainMenuCursorPanel* p;
    mnGetGlobal();
    p = gobj->user_data;
    if (p->animating) {
        p->timer++;
        if (p->timer == 6 && p->selected != 3) {
            mnStartDvdIntro();
        }
        if (var_mnCursorShowTimes[p->shown] == p->timer) {
            HSD_JObjClearFlagsAll(p->jobj[p->shown], 0x10);
            p->shown++;
            if (p->shown == 5) {
                p->animating = 0;
                p->timer = 0;
            }
        }
    }
}

void mnLoadCursorSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.cursor, "ScMenCursor_scene_models", 0);
}

void mnCreateCursor(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateElementGObj((*d->mainmenu.cursor.scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnMainMenuCursorPanel* p;
    s32 i;
    HSD_GObj_SetupProc(gobj, mnCursorThink, 1);
    mnAddAnim(jobj, *d->mainmenu.cursor.scene_models, 0.0f, 0.0f);
    p = mnAddElementData(gobj, 6);
    p->animating = 0;
    p->timer = 0;
    p->selected = 0;
    p->jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
    p->jobj[1] = GObj_GetJObjAtIndex(gobj, 5);
    p->jobj[2] = GObj_GetJObjAtIndex(gobj, 2);
    p->jobj[3] = GObj_GetJObjAtIndex(gobj, 4);
    p->jobj[4] = GObj_GetJObjAtIndex(gobj, 3);
    d->mainmenu.cursor.gobj[0] = gobj;
    for (i = 0; i < 5; i++) {
        HSD_JObjSetFlagsAll(p->jobj[i], 0x10);
    }
}

void mnDestroyCursor(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.cursor.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.cursor.gobj[0]);
        d->mainmenu.cursor.gobj[0] = NULL;
    }
}
