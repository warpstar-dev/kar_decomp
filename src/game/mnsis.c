#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/sislib.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnlandialogue.h"
#include "game/gmlanmenu.h"

void mnDestroyAllSisTextWindows(void) {
    MnSisTexts* t = &mnGetGlobal()->sis;
    s32 i;

    if (t->text[0] != NULL) {
        HSD_SisLib_Destroy(t->text[0]);
        t->text[0] = NULL;
    }
    if (t->text[1] != NULL) {
        HSD_SisLib_Destroy(t->text[1]);
        t->text[1] = NULL;
    }
    if (t->text[2] != NULL) {
        HSD_SisLib_Destroy(t->text[2]);
        t->text[2] = NULL;
    }
    if (t->text[3] != NULL) {
        HSD_SisLib_Destroy(t->text[3]);
        t->text[3] = NULL;
    }
    if (t->text[4] != NULL) {
        HSD_SisLib_Destroy(t->text[4]);
        t->text[4] = NULL;
    }
    for (i = 0; i < 8; i++) {
        if (t->var_slot_text[i] != NULL) {
            HSD_SisLib_Destroy(t->var_slot_text[i]);
            t->var_slot_text[i] = NULL;
        }
    }
    for (i = 0; i < 4; i++) {
        if (t->win_count_text[i] != NULL) {
            HSD_SisLib_Destroy(t->win_count_text[i]);
            t->win_count_text[i] = NULL;
        }
    }
    for (i = 0; i < 8; i++) {
        if (t->var_result_texts[i] != NULL) {
            HSD_SisLib_Destroy(t->var_result_texts[i]);
            t->var_result_texts[i] = NULL;
        }
    }
}

void mnLoadSisDialogue(void) {

    HSD_SisLib_LoadSisFile(0, "SisDialogue.dat", "SIS_Dialogue");
}

void mnCreateSisDialogueCanvas(void) {
    MnGlobal* d = mnGetGlobal();
    d->sis.canvas = HSD_SisLib_CreateTextCanvas(0, 0, 0x29, 0x11, 0, 3, 0, 5);
}

static inline void createMessageText(void) {
    MnGlobal* w;
    HSD_Text* t;
    Vec3 pos;
    f32 h;

    w = mnGetGlobal();
    mndialoguebg_ProjectMessageBoxOrigin(&pos);
    if (w->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[0]);
        w->sis.text[0] = NULL;
    }
    h = mndialoguebg_GetMessageBoxHeight();
    t = w->sis.text[0] = HSD_SisLib_CreateGObj(0, w->sis.canvas, pos.x, pos.y, 10.0f, mndialoguebg_GetMessageBoxWidth(), h);
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->depth_compare = 0;
}

static inline void createFirstChoiceText(void) {
    MnGlobal* w;
    HSD_Text* t;
    Vec3 pos;
    f32 h;

    w = mnGetGlobal();
    mndialoguebg_ProjectFirstChoiceBoxOrigin(&pos);
    if (w->sis.text[1] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[1]);
        w->sis.text[1] = NULL;
    }
    h = mndialoguebg_GetChoiceBoxHeight();
    t = w->sis.text[1] = HSD_SisLib_CreateGObj(0, w->sis.canvas, pos.x, 2.0f + pos.y, 10.0f, mndialoguebg_GetChoiceBoxWidth(), h);
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->depth_compare = 0;
}

static inline void createSecondChoiceText(void) {
    MnGlobal* w;
    HSD_Text* t;
    Vec3 pos;
    f32 h;

    w = mnGetGlobal();
    mndialoguebg_ProjectSecondChoiceBoxOrigin(&pos);
    if (w->sis.text[2] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[2]);
        w->sis.text[2] = NULL;
    }
    h = mndialoguebg_GetChoiceBoxHeight();
    t = w->sis.text[2] = HSD_SisLib_CreateGObj(0, w->sis.canvas, pos.x, 2.0f + pos.y, 10.0f, mndialoguebg_GetChoiceBoxWidth(), h);
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->depth_compare = 0;
}

void mnCreateSisDialogueTextWindows(void) {
    createMessageText();
    createFirstChoiceText();
    createSecondChoiceText();
}

void mnSetDialogueText(s8 idx) {
    HSD_SisLib_SetSisText(mnGetGlobal()->sis.text[0], idx);
}

void mnSetDialogueFirstChoiceText(s8 idx) {
    HSD_SisLib_SetSisText(mnGetGlobal()->sis.text[1], idx);
}

void mnSetDialogueSecondChoiceText(s8 idx) {
    HSD_SisLib_SetSisText(mnGetGlobal()->sis.text[2], idx);
}

void mnLoadSisLan(void) {
    HSD_SisLib_LoadSisFile(0, "SisLan.dat", "SIS_Lan");
}

void mnCreateSisLanCanvas(void) {
    MnGlobal* d = mnGetGlobal();
    d->sis.canvas = HSD_SisLib_CreateTextCanvas(0, 0, 0x29, 0x11, 0, 3, 0, 5);
}

static inline void lanMake0(void) {
    MnGlobal* w;
    HSD_Text* t;
    Vec3 pos;
    f32 h;

    w = mnGetGlobal();
    mnlandialogue_ProjectMessageBoxOrigin(&pos);
    if (w->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[0]);
        w->sis.text[0] = NULL;
    }
    h = mnlandialogue_GetMessageBoxHeight();
    t = w->sis.text[0] = HSD_SisLib_CreateGObj(0, w->sis.canvas, pos.x, pos.y, 10.0f, mnlandialogue_GetMessageBoxWidth(), h);
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->depth_compare = 0;
}

static inline void lanMake1(void) {
    MnGlobal* w;
    HSD_Text* t;

    w = mnGetGlobal();
    if (w->sis.text[1] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[1]);
        w->sis.text[1] = NULL;
    }
    t = w->sis.text[1] = HSD_SisLib_CreateGObj(0, w->sis.canvas, 70.0f, 382.0f, 10.0f, 502.0f, 20.0f);
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->depth_compare = 0;
}

static inline void lanMake2(void) {
    MnGlobal* w;
    HSD_Text* t;
    Vec3 pos;
    f32 h;
    f32 wd;
    f32 c;

    w = mnGetGlobal();
    mnlannumber_ProjectBoxOriginToScreen(&pos);
    if (w->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[4]);
        w->sis.text[4] = NULL;
    }
    h = mnlannumber_GetBoxScreenHeight();
    wd = mnlannumber_GetBoxScreenWidth();
    c = 10.0f;
    t = w->sis.text[4] = HSD_SisLib_CreateGObj(0, w->sis.canvas, pos.x, c + pos.y, c, wd, h);
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->depth_compare = 0;
}

static inline void lanMake3(void) {
    MnGlobal* w;
    HSD_Text* t;
    Vec3 pos;
    f32 h;

    w = mnGetGlobal();
    mnlandialogue_ProjectFirstChoiceBoxOrigin(&pos);
    if (w->sis.text[2] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[2]);
        w->sis.text[2] = NULL;
    }
    h = mnlandialogue_GetChoiceBoxHeight();
    t = w->sis.text[2] = HSD_SisLib_CreateGObj(0, w->sis.canvas, pos.x, pos.y, 10.0f, mnlandialogue_GetChoiceBoxWidth(), h);
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->depth_compare = 0;
}

static inline void lanMake4(void) {
    MnGlobal* w;
    HSD_Text* t;
    Vec3 pos;
    f32 h;

    w = mnGetGlobal();
    mnlandialogue_ProjectSecondChoiceBoxOrigin(&pos);
    if (w->sis.text[3] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[3]);
        w->sis.text[3] = NULL;
    }
    h = mnlandialogue_GetChoiceBoxHeight();
    t = w->sis.text[3] = HSD_SisLib_CreateGObj(0, w->sis.canvas, pos.x, pos.y, 10.0f, mnlandialogue_GetChoiceBoxWidth(), h);
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->depth_compare = 0;
}

void mnCreateSisLanTextWindows(void) {
    lanMake0();
    lanMake1();
    lanMake2();
    lanMake3();
    lanMake4();
}

void mnLanSetDialogueText(s8 idx) {
    MnGlobal* w;
    Vec3 pos;

    w = mnGetGlobal();
    mnlandialogue_ProjectMessageBoxOrigin(&pos);
    if (HSD_SisLib_CountNewlines(w->sis.text[0], idx) == 3) {
        w->sis.text[0]->pos_y = pos.y - 12.0f;
    } else {
        w->sis.text[0]->pos_y = pos.y;
    }
    HSD_SisLib_SetSisText(w->sis.text[0], idx);
}

void mnLanSetDescriptionText(s8 idx) {
    HSD_SisLib_SetSisText(mnGetGlobal()->sis.text[1], idx);
}

void mnLanSetDialogueFirstChoiceText(s8 idx) {
    HSD_SisLib_SetSisText(mnGetGlobal()->sis.text[2], idx);
}

void mnLanSetDialogueSecondChoiceText(s8 idx) {
    HSD_SisLib_SetSisText(mnGetGlobal()->sis.text[3], idx);
}

void mnLanSetNumberText(s8 idx) {
    HSD_SisLib_SetSisText(mnGetGlobal()->sis.text[4], idx);
}

void fn_mnDestroySisLanTextWindows(void) {
    mnDestroyAllSisTextWindows();
}

void mnLoadSisProgressiveData(void) {
    HSD_SisLib_LoadSisFile(0, "SisProgressive.dat", "SIS_ProgressiveData");
}

void mnCreateSisProgressiveTextWindows(void) {
    MnGlobal* w;
    HSD_Text* t;
    s32 n;
    f32 h;
    f32 half = 0.5f;

    w = mnGetGlobal();
    if (w->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[0]);
        w->sis.text[0] = NULL;
    }
    if (w->sis.text[1] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[1]);
        w->sis.text[1] = NULL;
    }
    if (w->sis.text[2] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[2]);
        w->sis.text[2] = NULL;
    }

    t = HSD_SisLib_CreateGObj(0, w->sis.canvas, 320.0f, 202.5f, 10.0f, 490.0f, 57.6f);
    w->sis.text[0] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    n = HSD_SisLib_CountNewlines(t, 2);
    h = 28.8f * n + 9.0f * (n - 1);
    t->pos_x = 75.0f;
    t->pos_y = 202.5f - h * half;
    t->pos_z = 10.0f;
    t->box_size_x = 490.0f;
    t->box_size_y = h;
    HSD_SisLib_SetSisText(t, 2);
    t->depth_compare = 0;

    t = HSD_SisLib_CreateGObj(0, w->sis.canvas, 113.5f, 303.5f, 10.0f, 132.0f, 28.8f);
    w->sis.text[1] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    HSD_SisLib_SetSisText(t, 3);
    t->depth_compare = 0;

    t = HSD_SisLib_CreateGObj(0, w->sis.canvas, 394.5f, 303.5f, 10.0f, 132.0f, 28.8f);
    w->sis.text[2] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    HSD_SisLib_SetSisText(t, 4);
    t->depth_compare = 0;
}

void mnDestroySisProgressiveTextWindows(void) {
    MnGlobal* w = mnGetGlobal();
    if (w->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[0]);
        w->sis.text[0] = NULL;
    }
    if (w->sis.text[1] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[1]);
        w->sis.text[1] = NULL;
    }
    if (w->sis.text[2] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[2]);
        w->sis.text[2] = NULL;
    }
}

void mnCreateProgressiveOnText(void) {
    MnGlobal* w;
    HSD_Text* t;
    s32 n;
    f32 h;
    f32 half = 0.5f;

    w = mnGetGlobal();
    if (w->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[0]);
        w->sis.text[0] = NULL;
    }

    t = HSD_SisLib_CreateGObj(0, w->sis.canvas, 315.5f, 208.5f, 10.0f, 445.0f, 86.399994f);
    w->sis.text[0] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    n = HSD_SisLib_CountNewlines(t, 5);
    h = 28.8f * n + 9.0f * (n - 1);
    t->pos_x = 93.0f;
    t->pos_y = 208.5f - h * half;
    t->pos_z = 10.0f;
    t->box_size_x = 445.0f;
    t->box_size_y = h;
    HSD_SisLib_SetSisText(t, 5);
    t->depth_compare = 0;
}

void mnCreateProgressiveOffText(void) {
    MnGlobal* w;
    HSD_Text* t;
    s32 n;
    f32 h;
    f32 half = 0.5f;

    w = mnGetGlobal();
    if (w->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(w->sis.text[0]);
        w->sis.text[0] = NULL;
    }

    t = HSD_SisLib_CreateGObj(0, w->sis.canvas, 315.5f, 208.5f, 10.0f, 445.0f, 86.399994f);
    w->sis.text[0] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    n = HSD_SisLib_CountNewlines(t, 6);
    h = 28.8f * n + 9.0f * (n - 1);
    t->pos_x = 93.0f;
    t->pos_y = 208.5f - h * half;
    t->pos_z = 10.0f;
    t->box_size_x = 445.0f;
    t->box_size_y = h;
    HSD_SisLib_SetSisText(t, 6);
    t->depth_compare = 0;
}
