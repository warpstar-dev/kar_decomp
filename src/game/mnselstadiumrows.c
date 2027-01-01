#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"

void mnShowSelstadiumRows(void) {
    mnShowSelstadiumCursor();
    mnShowSisFirstText();
    mnShowSisSlotTexts();
}

void mnInitSelstadiumCursorRow(s8 idx) {
    MnGlobal* p = mnGetGlobal();
    HSD_GObj* gobj = p->selstadium.cursor.gobj[0];
    MnSelstadiumCursorPanel* d;

    if (gobj != NULL) {
        d = (MnSelstadiumCursorPanel*)gobj->user_data;
        d->row = idx;
        mnAddAnim(gobj->hsd_obj, *p->selstadium.cursor.scene_models, idx, 0.0f);
        mnHideElement(gobj);
    }
}

void mnInitSelstadiumNumbers(s8* ids) {
    mnCreateSelstadiumNumberTexts(ids);
    mnHideSisFirstText();
}

void mnInitSelstadiumNames(s8* in) {
    s8 buf[8];
    s32 i;

    for (i = 0; i < 8; i++) {
        if (in[i] == -1) {
            buf[i] = -1;
        } else {
            buf[i] = mnSelstadiumNameTextIds[in[i]];
        }
    }
    mnCreateSelstadiumNameTexts(buf);
    mnHideSisSlotTexts();
}

void mnSetSelstadiumCursorRow(s8 idx) {
    MnGlobal* p = mnGetGlobal();
    HSD_GObj* gobj = p->selstadium.cursor.gobj[0];
    MnSelstadiumCursorPanel* d;
    if (gobj != NULL) { d = (MnSelstadiumCursorPanel*)gobj->user_data;
    d->row = idx;
    mnAddAnim(gobj->hsd_obj, *p->selstadium.cursor.scene_models, (f32)idx, 0.0f);
    }
}

void fn_mnSetSelstadiumNumbers(s8* ids) {
    mnCreateSelstadiumNumberTexts(ids);
}

void mnSetSelstadiumNames(s8* in) {
    s8 buf[8];
    s32 i;

    for (i = 0; i < 8; i++) {
        if (in[i] == -1) {
            buf[i] = -1;
        } else {
            buf[i] = mnSelstadiumNameTextIds[in[i]];
        }
    }
    mnCreateSelstadiumNameTexts(buf);
}
