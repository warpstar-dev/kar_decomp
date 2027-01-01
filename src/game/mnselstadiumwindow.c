#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnInitSelstadiumWindowKind(s8 idx) {
    MnGlobal* p = mnGetGlobal();
    HSD_GObj* gobj = p->selstadium.window.gobj[0];
    u8* d;
    HSD_JObj* jobj;

    if (gobj != NULL) {
        jobj = gobj->hsd_obj;
        d = gobj->user_data;
        d[0xD] = idx;
        mnAddAnim(jobj, *p->selstadium.window.scene_models, idx, 0.0f);
        mnHideElement(gobj);
        mnSetSelstadiumDescription(mnSelstadiumDescriptionTextIds[idx]);
        mnHideSisFifthText();
        d[0xC] = 7;
    }
}

void mnSetSelstadiumWindowKind(s8 idx) {
    MnGlobal* p = mnGetGlobal();
    HSD_GObj* gobj = p->selstadium.window.gobj[0];
    u8* d;
    HSD_JObj* jobj;

    if (gobj != NULL) {
        jobj = gobj->hsd_obj;
        d = gobj->user_data;
        d[0xD] = idx;
        mnAddAnim(jobj, *p->selstadium.window.scene_models, idx, 0.0f);
        mnSetSelstadiumDescription(mnSelstadiumDescriptionTextIds[idx]);
    }
}

void mnHideSelstadiumWindow(void) {
    HSD_GObj* gobj = mnGetGlobal()->selstadium.window.gobj[0];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

void mnSelstadiumWindowThink(HSD_GObj* gobj) {
    s8* d = (s8*)gobj->user_data;

    if (d[0xC] > 0) {
        if (--d[0xC] <= 0) {
            mnShowElement(gobj);
            mnShowSisFifthText();
            mnShowSisSecondText();
            mnShowSisThirdText();
            mnShowSelstadiumRows();
            mnShowSelstadiumMarkedNew();
            fn_mnShowSelstadiumScrollAfterDelay();
            mnShowSelstadiumSicon();
            mnShowSelstadiumKicon();
        }
    }
}

void mnLoadSelstadiumWindowSceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelstadiumArchive(), &p->selstadium.window, "ScMenSelstadiumWindow_scene_models", 0);
}

void mnCreateSelstadiumWindow(void) {
    MnGlobal* p;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    u8* d;

    p = mnGetGlobal();
    gobj = mnCreateElementGObj((*p->selstadium.window.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelstadiumWindowThink, 1);
    mnAddAnim(jobj, *p->selstadium.window.scene_models, 0.0f, 0.0f);
    d = mnAddElementData(gobj, 0x1A);
    d[0xC] = 0;
    p->selstadium.window.gobj[0] = gobj;
}

void mnDestroySelstadiumWindow(void) {
    MnGlobal* p = mnGetGlobal();
    if (p->selstadium.window.gobj[0] != NULL) {
        HSD_GObjFree(p->selstadium.window.gobj[0]);
        p->selstadium.window.gobj[0] = NULL;
    }
}
