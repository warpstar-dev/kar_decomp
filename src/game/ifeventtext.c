#include "types.h"
#include "sysdolphin/baselib/sislib.h"
#include "game/ifwork.h"

void ifCreateEventTextCanvas(void) {
    IfWork* w = ifGetWork();
    w->event_canvas = HSD_SisLib_CreateTextCanvas(0, 0, 0x1C, 0x13, 0, 0x1B, 1, 7);
}

void ifDestroyEventText(void) {
    IfWork* w = ifGetWork();
    if (w->event_text != NULL) {
        HSD_SisLib_Destroy(w->event_text);
        w->event_text = NULL;
    }
    if (w->var_event_texts[0] != NULL) {
        HSD_SisLib_Destroy(w->var_event_texts[0]);
        w->var_event_texts[0] = NULL;
    }
    if (w->var_event_texts[1] != NULL) {
        HSD_SisLib_Destroy(w->var_event_texts[1]);
        w->var_event_texts[1] = NULL;
    }
    if (w->var_event_texts[2] != NULL) {
        HSD_SisLib_Destroy(w->var_event_texts[2]);
        w->var_event_texts[2] = NULL;
    }
}

void ifLoadSisCitytrialData(void) {
    HSD_SisLib_LoadSisFile(0, "SisCitytrial.dat", "SIS_CitytrialData");
}

void ifSetEventText(s8 sis_idx) {
    f32 a;
    f32 b;
    HSD_Text* c;
    IfWork* w = ifGetWork();
    if (w->event_text != NULL) {
        HSD_SisLib_Destroy(w->event_text);
        w->event_text = NULL;
    }
    if (sis_idx != -1) {
        if (w->screen_split >= 2) {
            a = 64.0f;
            b = 228.5f;
        } else {
            a = 74.0f;
            b = 415.0f;
        }
        c = HSD_SisLib_CreateGObj(0, w->event_canvas, a, b, 10.0f, 540.0f, 446.0f);
        w->event_text = c;
        c->font_size.x = 1.0f;
        c->font_size.y = 1.0f;
        HSD_SisLib_SetSisText(c, sis_idx);
        c->depth_compare = 0;
    }
}
