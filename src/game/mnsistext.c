#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/sislib.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbvector.h"

void mnCreateSisCanvas(void) {
    MnGlobal* d = mnGetGlobal();
    d->sis.canvas = HSD_SisLib_CreateTextCanvas(0, 0, 0x29, 0x11, 0, 3, 0, 5);
}

void fn_mnCreateSisCanvas(void) {
    MnGlobal* d = mnGetGlobal();
    d->sis.canvas = HSD_SisLib_CreateTextCanvas(0, 0, 0x29, 0x11, 0, 3, 0, 0x15);
}

void mnDestroySisTexts(void) {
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

/* The Sis (menu text) archive loaders and the text builders of the rule, player, map, stadium and result screens. The
 * archive / symbol names, labels, StringBundle_Stadiums and the four time / distance / point layouts are written out in
 * place. */
void mnLoadSisMenuData(void) {
    HSD_SisLib_LoadSisFile(0, "SisMenu.dat", "SIS_MenuData");
}

void mnSetDescription(s16 id) {
    MnGlobal* d = mnGetGlobal();
    HSD_Text* t;
    f32 h;
    s32 n;

    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    if (id != -1) {
        t = HSD_SisLib_CreateGObj(0, d->sis.canvas, 99.0f, 416.5f,
                        10.0f, 489.6f, 38.4f);
        d->sis.text[0] = t;
        t->font_size.x = 1.0f;
        t->font_size.y = 1.0f;
        n = HSD_SisLib_CountNewlines(t, id);
        h = 19.2f * n;
        t->pos_x = 99.0f;
        t->pos_y = 416.5f - h / 2.0f;
        t->pos_z = 10.0f;
        t->box_size_x = 489.6f;
        t->box_size_y = h;
        HSD_SisLib_SetSisText(t, id);
        t->depth_compare = 0;
    }
}

void mnLoadSisSelruleData(void) {
    HSD_SisLib_LoadSisFile(0, "SisSelrule.dat", "SIS_SelruleData");
}

void mnSetSelruleDescription(s8 id) {
    MnGlobal* d = mnGetGlobal();
    HSD_Text* t;
    f32 h;
    s32 n;

    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    if (id != -1) {
        t = HSD_SisLib_CreateGObj(0, d->sis.canvas, 103.0f, 417.0f,
                        10.0f, 489.6f, 38.4f);
        d->sis.text[0] = t;
        t->font_size.x = 1.0f;
        t->font_size.y = 1.0f;
        n = HSD_SisLib_CountNewlines(t, id);
        h = 19.2f * n + 3.6000001f * (n - 1);
        t->pos_x = 103.0f;
        t->pos_y = 417.0f - h / 2.0f;
        t->pos_z = 10.0f;
        t->box_size_x = 489.6f;
        t->box_size_y = h;
        HSD_SisLib_SetSisText(t, id);
        t->depth_compare = 0;
    }
}

void mnLoadSisSelplyData(void) {
    HSD_SisLib_LoadSisFile(0, "SisSelply.dat", "SIS_SelplyData");
}

static inline void initText(HSD_Text* t, f32 s, f32 pos_z, f32 p) {
    t->font_size.x = s;
    t->font_size.y = s;
    t->pos_x = p;
    t->pos_y = p;
    t->pos_z = pos_z;
}

static inline HSD_Text* makeText(u8 id, HSD_Text** dst) {
    HSD_Text* t = HSD_SisLib_Create(0, id);
    *dst = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    return t;
}

void mnCreateSelplyRuleText(s8 mode, s8 num, s8 flag) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    HSD_Text* t1;
    HSD_Text* t2;

    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }
    t1 = makeText(d->sis.canvas, &d->sis.text[4]);
    t2 = makeText(d->sis.canvas, &d->sis.text[0]);
    t1->default_kerning = 1;
    t1->text_color = color;
    t2->default_kerning = 0;
    t2->text_color = color;
    if (mode == 0) {
        HSD_SisLib_AddSubtext(t1, 180.0f, 404.0f, "Laps\201F");
        if (num == -1) {
            HSD_SisLib_AddSubtext(t2, 221.0f, 404.0f, "\201H");
        } else if (num >= 10) {
            HSD_SisLib_AddSubtext(t2, 221.0f, 404.0f, "%d", num / 10);
            HSD_SisLib_AddSubtext(t2, 233.0f, 404.0f, "%d", num % 10);
        } else {
            HSD_SisLib_AddSubtext(t2, 221.0f, 404.0f, "%d", num);
        }
        if (flag) {
            HSD_SisLib_AddSubtext(t1, 300.0f, 404.0f, "Damage\201F On");
        } else {
            HSD_SisLib_AddSubtext(t1, 300.0f, 404.0f, "Damage\201F None");
        }
    } else {
        HSD_SisLib_AddSubtext(t1, 180.0f, 404.0f, "Time\201F");
        if (num >= 10) {
            HSD_SisLib_AddSubtext(t2, 225.0f, 404.0f, "%d", num / 10);
            HSD_SisLib_AddSubtext(t2, 237.0f, 404.0f, "%d", num % 10);
            HSD_SisLib_AddSubtext(t1, 256.0f, 404.0f, "min");
        } else {
            HSD_SisLib_AddSubtext(t2, 225.0f, 404.0f, "%d", num);
            HSD_SisLib_AddSubtext(t1, 244.0f, 404.0f, "min");
        }
        if (flag) {
            HSD_SisLib_AddSubtext(t1, 300.0f, 404.0f, "Damage\201F On");
        } else {
            HSD_SisLib_AddSubtext(t1, 300.0f, 404.0f, "Damage\201F None");
        }
    }
    HSD_SisLib_SetScale(t1, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t1, 1, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t1, 2, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 1, 0.4f, 0.5f);
}

static inline void getPos(Vec3* src, Vec3* out) {
    HSD_GObj* g = mnGetGlobal()->camera;
    if (g != NULL) {
        lbvector_ProjectWorldToScreen(g->hsd_obj, src, out, 0);
    }
}

static inline void place(HSD_Text* t, f32 pos_x, f32 pos_y, s32 h) {
    t->pos_x = pos_x;
    t->pos_y = pos_y;
    t->pos_z = 10.0f;
    t->box_size_x = 216.0f;
    t->box_size_y = 1.0 + h;
}

void mnCreateSelplyWinMachineText(s8 idx, s8 id1, s8 id2, Vec3* src) {
    MnSisTexts* m = &mnGetGlobal()->sis;
    HSD_Text* t;
    s32 h;
    Vec3 pos;

    if (m->var_slot_text[idx * 2] != NULL) {
        HSD_SisLib_Destroy(m->var_slot_text[idx * 2]);
        m->var_slot_text[idx * 2] = NULL;
    }
    if (m->var_slot_text[idx * 2 + 1] != NULL) {
        HSD_SisLib_Destroy(m->var_slot_text[idx * 2 + 1]);
        m->var_slot_text[idx * 2 + 1] = NULL;
    }
    if (id1 == -1 || id2 == -1) {
        return;
    }
    getPos(src, &pos);
    if (idx >= 2) {
        pos.x += 69.0f;
    } else {
        pos.x = pos.x - 69.0f;
    }
    pos.y = pos.y - 36.0f;
    t = HSD_SisLib_CreateGObj(0, m->canvas, pos.x - 72.0f, pos.y - 8.0f,
                    10.0f, 144.0f, 16.0f);
    m->var_slot_text[idx * 2] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    HSD_SisLib_SetSisText(t, id1);
    t->depth_compare = 0;

    getPos(src, &pos);
    if (idx >= 2) {
        pos.x += 10.0f;
    } else {
        pos.x = pos.x - 10.0f;
    }
    pos.y += 9.0f;
    t = HSD_SisLib_CreateGObj(0, m->canvas, pos.x - 108.0f, pos.y - 26.400002f,
                    10.0f, 216.0f, 52.800003f);
    {
        s32 n = HSD_SisLib_CountNewlines(t, id2);
        h = 17.6f * n + 11.0f * (n - 1);
    }
    place(t, pos.x - 108.0f, pos.y - h / 2.0f, h);
    m->var_slot_text[idx * 2 + 1] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    HSD_SisLib_SetSisText(t, id2);
    t->depth_compare = 0;
}

void mnDestroySelplyWinMachineText(s8 idx) {
    MnSisTexts* t = &mnGetGlobal()->sis;

    if (t->var_slot_text[idx * 2] != NULL) {
        HSD_SisLib_Destroy(t->var_slot_text[idx * 2]);
        t->var_slot_text[idx * 2] = NULL;
    }
    if (t->var_slot_text[idx * 2 + 1] != NULL) {
        HSD_SisLib_Destroy(t->var_slot_text[idx * 2 + 1]);
        t->var_slot_text[idx * 2 + 1] = NULL;
    }
}

void mnLoadSisSelply2dData(void) {
    HSD_SisLib_LoadSisFile(0, "SisSelply2d.dat", "SIS_Selply2dData");
}

void mnCreateSelply2dRuleText(s8 num, s8 flag) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    HSD_Text* t1;
    HSD_Text* t2;

    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }

    t1 = makeText(d->sis.canvas, &d->sis.text[4]);
    t2 = makeText(d->sis.canvas, &d->sis.text[0]);
    t1->default_kerning = 1;
    t1->text_color = color;
    t2->default_kerning = 0;
    t2->text_color = color;
    HSD_SisLib_AddSubtext(t1, 190.0f, 379.0f, "Laps\201F");
    if (num == -1) {
        HSD_SisLib_AddSubtext(t2, 231.0f, 379.0f, "\201H");
    } else if (num >= 10) {
        HSD_SisLib_AddSubtext(t2, 231.0f, 379.0f, "%d", num / 10);
        HSD_SisLib_AddSubtext(t2, 243.0f, 379.0f, "%d", num % 10);
    } else {
        HSD_SisLib_AddSubtext(t2, 231.0f, 379.0f, "%d", num);
    }
    if (flag == 0) {
        HSD_SisLib_AddSubtext(t1, 290.0f, 379.0f, "Camera\201F Normal");
    } else {
        HSD_SisLib_AddSubtext(t1, 290.0f, 379.0f, "Camera\201F Fixed");
    }
    HSD_SisLib_SetScale(t1, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t1, 1, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t1, 2, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 1, 0.4f, 0.5f);
}

void mnDestroySelply2dRuleText(void) {
    mnDestroySisFirstText();
    mnDestroySisFifthText();
}

void mnLoadSisSelplyCtData(void) {
    HSD_SisLib_LoadSisFile(0, "SisSelplyCt.dat", "SIS_SelplyCtData");
}

char* StringBundle_Stadiums[] = {
    "Shuffle",
    "Drag Race",
    "Air Glider",
    "Target Flight",
    "High Jump",
    "Kirby Melee",
    "Destruction Derby",
    "Single Race",
    "Vs. King Dedede",
};

void mnCreateSelplyCtRuleText(s8 num, s8 stadium) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    HSD_Text* t1;
    HSD_Text* t2;

    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }
    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }

    t1 = makeText(d->sis.canvas, &d->sis.text[4]);
    t2 = makeText(d->sis.canvas, &d->sis.text[0]);
    t1->default_kerning = 1;
    t1->text_color = color;
    t2->default_kerning = 0;
    t2->text_color = color;
    HSD_SisLib_AddSubtext(t1, 180.0f, 404.0f, "Time\201F");
    if (num >= 10) {
        HSD_SisLib_AddSubtext(t2, 225.0f, 404.0f, "%d", num / 10);
        HSD_SisLib_AddSubtext(t2, 237.0f, 404.0f, "%d", num % 10);
        HSD_SisLib_AddSubtext(t1, 256.0f, 404.0f, "min");
    } else {
        HSD_SisLib_AddSubtext(t2, 225.0f, 404.0f, "%d", num);
        HSD_SisLib_AddSubtext(t1, 244.0f, 404.0f, "min");
    }
    HSD_SisLib_AddSubtext(t1, 300.0f, 404.0f, "\201m%s\201n", StringBundle_Stadiums[stadium]);
    HSD_SisLib_SetScale(t1, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t1, 1, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t1, 2, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 1, 0.4f, 0.5f);
}

void mnCreateSelplyWinCtMachineText(s8 idx, s8 id1, s8 id2, Vec3* src) {
    MnSisTexts* m = &mnGetGlobal()->sis;
    HSD_Text* t;
    s32 h;
    Vec3 pos;

    if (m->var_slot_text[idx * 2] != NULL) {
        HSD_SisLib_Destroy(m->var_slot_text[idx * 2]);
        m->var_slot_text[idx * 2] = NULL;
    }
    if (m->var_slot_text[idx * 2 + 1] != NULL) {
        HSD_SisLib_Destroy(m->var_slot_text[idx * 2 + 1]);
        m->var_slot_text[idx * 2 + 1] = NULL;
    }
    if (id1 == -1 || id2 == -1) {
        return;
    }
    getPos(src, &pos);
    if (idx >= 2) {
        pos.x += 69.0f;
    } else {
        pos.x = pos.x - 69.0f;
    }
    pos.y = pos.y - 36.0f;
    t = HSD_SisLib_CreateGObj(0, m->canvas, pos.x - 72.0f, pos.y - 8.0f,
                    10.0f, 144.0f, 16.0f);
    m->var_slot_text[idx * 2] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    HSD_SisLib_SetSisText(t, id1);
    t->depth_compare = 0;

    getPos(src, &pos);
    if (idx >= 2) {
        pos.x += 10.0f;
    } else {
        pos.x = pos.x - 10.0f;
    }
    pos.y += 9.0f;
    t = HSD_SisLib_CreateGObj(0, m->canvas, pos.x - 108.0f, pos.y - 26.400002f,
                    10.0f, 216.0f, 52.800003f);
    {
        s32 n = HSD_SisLib_CountNewlines(t, id2);
        h = 17.6f * n + 11.0f * (n - 1);
    }
    place(t, pos.x - 108.0f, pos.y - h / 2.0f, h);
    m->var_slot_text[idx * 2 + 1] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    HSD_SisLib_SetSisText(t, id2);
    t->depth_compare = 0;
}

void mnDestroySelplyWinCtMachineText(s8 idx) {
    MnSisTexts* t = &mnGetGlobal()->sis;

    if (t->var_slot_text[idx * 2] != NULL) {
        HSD_SisLib_Destroy(t->var_slot_text[idx * 2]);
        t->var_slot_text[idx * 2] = NULL;
    }
    if (t->var_slot_text[idx * 2 + 1] != NULL) {
        HSD_SisLib_Destroy(t->var_slot_text[idx * 2 + 1]);
        t->var_slot_text[idx * 2 + 1] = NULL;
    }
}

void mnLoadSisSelmapData(void) {
    HSD_SisLib_LoadSisFile(0, "SisSelmap.dat", "SIS_SelmapData");
}

static inline void initText2(HSD_Text* t, HSD_Text* u, f32 s, f32 pos_z, f32 p) {
    t->font_size.x = s;
    t->font_size.y = s;
    u->pos_x = p;
    u->pos_y = p;
    u->pos_z = pos_z;
}

void mnCreateSelmapRuleText(s8 mode, s8 num, s8 flag) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    HSD_Text* t1;
    HSD_Text* t2;

    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }
    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    t1 = makeText(d->sis.canvas, &d->sis.text[4]);
    t2 = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[0] = t2;
    initText2(t2, t1, 1.0f, 10.0f, 0.0f);
    t1->default_kerning = 1;
    t1->text_color = color;
    t2->default_kerning = 0;
    t2->text_color = color;
    if (mode == 0) {
        HSD_SisLib_AddSubtext(t1, 185.0f, 287.0f, "Laps\201F");
        if (num == -1) {
            HSD_SisLib_AddSubtext(t2, 226.0f, 287.0f, "\201H");
        } else if (num >= 10) {
            HSD_SisLib_AddSubtext(t2, 226.0f, 287.0f, "%d", num / 10);
            HSD_SisLib_AddSubtext(t2, 238.0f, 287.0f, "%d", num % 10);
        } else {
            HSD_SisLib_AddSubtext(t2, 226.0f, 287.0f, "%d", num);
        }
        if (flag) {
            HSD_SisLib_AddSubtext(t1, 305.0f, 287.0f, "Damage\201F On");
        } else {
            HSD_SisLib_AddSubtext(t1, 305.0f, 287.0f, "Damage\201F None");
        }
        HSD_SisLib_SetScale(t1, 0, 0.4f, 0.5f);
        HSD_SisLib_SetScale(t1, 1, 0.4f, 0.5f);
        HSD_SisLib_SetScale(t1, 2, 0.4f, 0.5f);
        HSD_SisLib_SetScale(t2, 0, 0.4f, 0.5f);
        HSD_SisLib_SetScale(t2, 1, 0.4f, 0.5f);
        return;
    } else {
        HSD_SisLib_AddSubtext(t1, 185.0f, 287.0f, "Time\201F");
        if (num >= 10) {
            HSD_SisLib_AddSubtext(t2, 230.0f, 287.0f, "%d", num / 10);
            HSD_SisLib_AddSubtext(t2, 242.0f, 287.0f, "%d", num % 10);
            HSD_SisLib_AddSubtext(t1, 261.0f, 287.0f, "min");
        } else {
            HSD_SisLib_AddSubtext(t2, 230.0f, 287.0f, "%d", num);
            HSD_SisLib_AddSubtext(t1, 249.0f, 287.0f, "min");
        }
        if (flag) {
            HSD_SisLib_AddSubtext(t1, 305.0f, 287.0f, "Damage\201F On");
        } else {
            HSD_SisLib_AddSubtext(t1, 305.0f, 287.0f, "Damage\201F None");
        }
    }
    HSD_SisLib_SetScale(t1, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t1, 1, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t1, 2, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 1, 0.4f, 0.5f);
}

void mnCreateSelmapRaceTimeText(s8 a, s8 b, s8 c, s8 e) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    HSD_Text* t1;
    HSD_Text* t2;

    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }
    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    t1 = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[4] = t1;
    t1->font_size.x = 1.0f;
    t1->font_size.y = 1.0f;
    t1->pos_x = 0.0f;
    t1->pos_y = 0.0f;
    t1->pos_z = 10.0f;
    t2 = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[0] = t2;
    t2->font_size.x = 1.0f;
    t2->font_size.y = 1.0f;
    t2->pos_x = 0.0f;
    t2->pos_y = 0.0f;
    t2->pos_z = 10.0f;
    t1->default_kerning = 1;
    t1->text_color = color;
    t2->default_kerning = 0;
    t2->text_color = color;
    HSD_SisLib_AddSubtext(t2, 180.0f, 287.0f, "\201m%d", a);
    HSD_SisLib_AddSubtext(t1, 212.0f, 287.0f, "Laps");
    HSD_SisLib_AddSubtext(t2, 245.0f, 287.0f, "\201n");
    HSD_SisLib_AddSubtext(t2, 275.0f, 287.0f, "%d", b / 10);
    HSD_SisLib_AddSubtext(t2, 287.0f, 287.0f, "%d", b % 10);
    HSD_SisLib_AddSubtext(t2, 299.0f, 287.0f, "\201F");
    HSD_SisLib_AddSubtext(t2, 311.0f, 287.0f, "%d", c / 10);
    HSD_SisLib_AddSubtext(t2, 323.0f, 287.0f, "%d", c % 10);
    HSD_SisLib_AddSubtext(t2, 335.0f, 287.0f, "\201F");
    HSD_SisLib_AddSubtext(t2, 347.0f, 287.0f, "%d", e / 10);
    HSD_SisLib_AddSubtext(t2, 359.0f, 287.0f, "%d", e % 10);
    HSD_SisLib_SetScale(t1, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 1, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 2, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 3, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 4, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 5, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 6, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 7, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 8, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 9, 0.4f, 0.5f);
}

void mnCreateSelmapLapTimeText(s8 a, s8 b, s8 c) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    HSD_Text* t;

    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }
    t = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[4] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->pos_x = 0.0f;
    t->pos_y = 0.0f;
    t->pos_z = 10.0f;
    t->default_kerning = 0;
    t->text_color = color;
    HSD_SisLib_AddSubtext(t, 185.0f, 287.0f, "%d", a / 10);
    HSD_SisLib_AddSubtext(t, 197.0f, 287.0f, "%d", a % 10);
    HSD_SisLib_AddSubtext(t, 209.0f, 287.0f, "\201F");
    HSD_SisLib_AddSubtext(t, 221.0f, 287.0f, "%d", b / 10);
    HSD_SisLib_AddSubtext(t, 233.0f, 287.0f, "%d", b % 10);
    HSD_SisLib_AddSubtext(t, 245.0f, 287.0f, "\201F");
    HSD_SisLib_AddSubtext(t, 257.0f, 287.0f, "%d", c / 10);
    HSD_SisLib_AddSubtext(t, 269.0f, 287.0f, "%d", c % 10);
    HSD_SisLib_SetScale(t, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 1, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 2, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 3, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 4, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 5, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 6, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 7, 0.4f, 0.5f);
}

void mnShowSelmapTexts(void) {
    mnShowSisFirstText();
    mnShowSisFifthText();
}

void mnHideSelmapTexts(void) {
    mnHideSisFirstText();
    mnHideSisFifthText();
}

void mnDestroySelmapTexts(void) {
    mnDestroySisFirstText();
    mnDestroySisFifthText();
}

void mnLoadSisSelmap2dData(void) {
    HSD_SisLib_LoadSisFile(0, "SisSelmap2d.dat", "SIS_Selmap2dData");
}

void mnCreateSelmap2dRuleText(s8 num, s8 flag) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    HSD_Text* t1;
    HSD_Text* t2;

    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }
    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }

    t1 = makeText(d->sis.canvas, &d->sis.text[4]);
    t2 = makeText(d->sis.canvas, &d->sis.text[0]);
    t1->default_kerning = 1;
    t1->text_color = color;
    t2->default_kerning = 0;
    t2->text_color = color;
    HSD_SisLib_AddSubtext(t1, 185.0f, 287.0f, "Laps\201F");
    if (num == -1) {
        HSD_SisLib_AddSubtext(t2, 226.0f, 287.0f, "\201H");
    } else if (num >= 10) {
        HSD_SisLib_AddSubtext(t2, 226.0f, 287.0f, "%d", num / 10);
        HSD_SisLib_AddSubtext(t2, 238.0f, 287.0f, "%d", num % 10);
    } else {
        HSD_SisLib_AddSubtext(t2, 226.0f, 287.0f, "");
        HSD_SisLib_AddSubtext(t2, 226.0f, 287.0f, "%d", num);
    }
    if (flag == 0) {
        HSD_SisLib_AddSubtext(t1, 285.0f, 287.0f, "Camera\201F Normal");
    } else {
        HSD_SisLib_AddSubtext(t1, 285.0f, 287.0f, "Camera\201F Fixed");
    }
    HSD_SisLib_SetScale(t1, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t1, 1, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t1, 2, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 1, 0.4f, 0.5f);
}

void mnCreateSelmap2dRaceTimeText(s8 a, s8 b, s8 c, s8 e) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    HSD_Text* t1;
    HSD_Text* t2;

    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }
    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    t1 = makeText(d->sis.canvas, &d->sis.text[4]);
    t2 = makeText(d->sis.canvas, &d->sis.text[0]);
    t1->default_kerning = 1;
    t1->text_color = color;
    t2->default_kerning = 0;
    t2->text_color = color;
    HSD_SisLib_AddSubtext(t2, 180.0f, 287.0f, "\201m%d", a);
    HSD_SisLib_AddSubtext(t1, 212.0f, 287.0f, "Laps");
    HSD_SisLib_AddSubtext(t2, 245.0f, 287.0f, "\201n");
    HSD_SisLib_AddSubtext(t2, 275.0f, 287.0f, "%d", b / 10);
    HSD_SisLib_AddSubtext(t2, 287.0f, 287.0f, "%d", b % 10);
    HSD_SisLib_AddSubtext(t2, 299.0f, 287.0f, "\201F");
    HSD_SisLib_AddSubtext(t2, 311.0f, 287.0f, "%d", c / 10);
    HSD_SisLib_AddSubtext(t2, 323.0f, 287.0f, "%d", c % 10);
    HSD_SisLib_AddSubtext(t2, 335.0f, 287.0f, "\201F");
    HSD_SisLib_AddSubtext(t2, 347.0f, 287.0f, "%d", e / 10);
    HSD_SisLib_AddSubtext(t2, 359.0f, 287.0f, "%d", e % 10);
    HSD_SisLib_SetScale(t1, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 1, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 2, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 3, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 4, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 5, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 6, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 7, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 8, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t2, 9, 0.4f, 0.5f);
}

void mnCreateSelmap2dLapTimeText(s8 a, s8 b, s8 c) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    HSD_Text* t;

    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }
    t = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[4] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->pos_x = 0.0f;
    t->pos_y = 0.0f;
    t->pos_z = 10.0f;
    t->default_kerning = 0;
    t->text_color = color;
    HSD_SisLib_AddSubtext(t, 185.0f, 287.0f, "%d", a / 10);
    HSD_SisLib_AddSubtext(t, 197.0f, 287.0f, "%d", a % 10);
    HSD_SisLib_AddSubtext(t, 209.0f, 287.0f, "\201F");
    HSD_SisLib_AddSubtext(t, 221.0f, 287.0f, "%d", b / 10);
    HSD_SisLib_AddSubtext(t, 233.0f, 287.0f, "%d", b % 10);
    HSD_SisLib_AddSubtext(t, 245.0f, 287.0f, "\201F");
    HSD_SisLib_AddSubtext(t, 257.0f, 287.0f, "%d", c / 10);
    HSD_SisLib_AddSubtext(t, 269.0f, 287.0f, "%d", c % 10);
    HSD_SisLib_SetScale(t, 0, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 1, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 2, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 3, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 4, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 5, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 6, 0.4f, 0.5f);
    HSD_SisLib_SetScale(t, 7, 0.4f, 0.5f);
}

void mnShowSelmap2dTexts(void) {
    mnShowSisFirstText();
    mnShowSisFifthText();
}

void mnHideSelmap2dTexts(void) {
    mnHideSisFirstText();
    mnHideSisFifthText();
}

void mnDestroySelmap2dTexts(void) {
    mnDestroySisFirstText();
    mnDestroySisFifthText();
}

void mnLoadSisSelstadiumData(void) {
    HSD_SisLib_LoadSisFile(0, "SisSelstadium.dat", "SIS_SelstadiumData");
}

static inline void initPos(HSD_Text* t, f32 pos_x, f32 pos_y) {
    t->pos_x = pos_x;
    t->pos_y = pos_y;
}

void mnCreateSelstadiumNumberTexts(s8* ids) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0xE6, 0xE6, 0xE6, 0x00};
    HSD_Text* t;
    s32 i;
    s32 n;
    Vec3 pos;

    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    pos.x = 0.0f;
    pos.y = 0.0f;
    t = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[0] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    initPos(t, pos.x, pos.y);
    t->pos_z = 10.0f;
    t->default_kerning = 0;
    t->text_color = color;
    n = 0;
    for (i = 0; i < 8; i++) {
        if (ids[i] != -1) {
            StadiumSelect_GetSelstadiumPosPos((s8)i, &pos);
            pos.x = 10.0f * pos.x + 118.0f;
            pos.y = 1.0f + ((-9.93185f) * pos.y + 240.0f - 22.4f);
            HSD_SisLib_AddSubtext(t, pos.x, pos.y, "%d", ids[i] / 10);
            HSD_SisLib_AddSubtext(t, 14.0f + pos.x, pos.y, "%d", ids[i] % 10);
            HSD_SisLib_AddSubtext(t, 24.0f + pos.x, pos.y, ".");
            HSD_SisLib_SetScale(t, n * 3 + 0, 0.5f, 0.6f);
            HSD_SisLib_SetScale(t, n * 3 + 1, 0.5f, 0.6f);
            HSD_SisLib_SetScale(t, n * 3 + 2, 0.5f, 0.6f);
            n++;
        }
    }
}

void mnSetSelstadiumDescription(s8 id) {
    MnGlobal* d = mnGetGlobal();
    HSD_Text* t;
    s8 n;
    s8 m;
    f32 x, y, w, hh;

    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }
    if (id != -1) {
        t = HSD_SisLib_CreateGObj(0, d->sis.canvas, 190.0f, 386.8f,
                        10.0f, 400.0f, 38.4f);
        n = HSD_SisLib_CountNewlines(t, id);
        m = 19.2f * n + 9.0f * (n - 1);
        t->pos_x = 190.0f;
        t->pos_y = 406.0f - (f32)m / 2.0f;
        t->pos_z = 10.0f;
        t->box_size_x = 400.0f;
        t->box_size_y = m;
        d->sis.text[4] = t;
        t->font_size.x = 1.0f;
        t->font_size.y = 1.0f;
        HSD_SisLib_SetSisText(t, id);
        t->depth_compare = 0;
    }
}

static inline void setScale(HSD_Text* t, f32 s) {
    t->font_size.x = s;
    t->font_size.y = s;
}

void mnCreateSelstadiumNameTexts(s8* ids) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    HSD_Text* t;
    s32 i;
    Vec3 pos;
    f32 sc;

    for (i = 0; i < 8; i++) {
        if (d->var_slot_text[i] != NULL) {
            HSD_SisLib_Destroy(d->var_slot_text[i]);
            d->var_slot_text[i] = NULL;
        }
        if (ids[i] != -1) {
            StadiumSelect_GetSelstadiumPosPos((s8)i, &pos);
            pos.x = 10.0f * pos.x + 320.0f;
            pos.y = 0.5f + ((-9.93185f) * pos.y + 240.0f);
            d->var_slot_text[i] = t = HSD_SisLib_CreateGObj(0, d->canvas, pos.x - 150.0f, pos.y - 9.6f,
                            10.0f, 300.0f, 19.2f);
            setScale(t, 1.0f);
            HSD_SisLib_SetSisText(t, ids[i]);
            t->depth_compare = 0;
        }
    }
}

void mnCreateSelstadiumTimeText(s8 a, s8 b, s8 c) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0xFF, 0xFF, 0xFF, 0xFF};
    HSD_Text* t;
    s32 i;

    if (d->sis.text[1] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[1]);
        d->sis.text[1] = NULL;
    }
    t = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[1] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->pos_x = 0.0f;
    t->pos_y = 0.0f;
    t->pos_z = 10.0f;
    t->default_kerning = 0;
    t->text_color = color;
    HSD_SisLib_AddSubtext(t, 323.0f, 333.0f, "%d", a / 10);
    HSD_SisLib_AddSubtext(t, 340.0f, 333.0f, "%d", a % 10);
    HSD_SisLib_AddSubtext(t, 353.0f, 333.0f, "\201F");
    HSD_SisLib_AddSubtext(t, 366.0f, 333.0f, "%d", b / 10);
    HSD_SisLib_AddSubtext(t, 383.0f, 333.0f, "%d", b % 10);
    HSD_SisLib_AddSubtext(t, 396.0f, 333.0f, "\201F");
    HSD_SisLib_AddSubtext(t, 409.0f, 333.0f, "%d", c / 10);
    HSD_SisLib_AddSubtext(t, 426.0f, 333.0f, "%d", c % 10);
    for (i = 0; i < 8; i++) {
        HSD_SisLib_SetScale(t, i, 0.5f, 0.75f);
    }
}

void mnCreateSelstadiumDistText(s8 digits, s8 frac, f32 val) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0xFF, 0xFF, 0xFF, 0xFF};
    HSD_Text* t;
    f32 x;
    s32 d1000, d100, d10, d1, f1, f2;

    val = val / 0.304788f;
    if (digits == 4 && val >= 10000.0f) {
        val = 9999.99f;
    }
    if (digits == 3 && val >= 1000.0f) {
        val = 999.99f;
    }
    d1000 = (s32)val / 1000;
    d100 = ((s32)val / 100) % 10;
    d10 = ((s32)val / 10) % 10;
    d1 = (s32)val % 10;
    f1 = (s32)(10.0f * val) % 10;
    f2 = (s32)(100.0f * val) % 10;
    if (d->sis.text[1] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[1]);
        d->sis.text[1] = NULL;
    }
    t = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[1] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    x = 320.0f;
    x += 8.5f * (4 - digits);
    if (frac == 0) {
        x += 19.5f;
    }
    if (digits >= 4) {
        if (val >= 1000.0f) {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", d1000);
        } else {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        }
        x += 17.0f;
    } else {
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
    }
    if (digits >= 3) {
        if (val >= 100.0f) {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", d100);
        } else {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        }
        x += 17.0f;
    } else {
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
    }
    if (digits >= 2) {
        if (val >= 10.0f) {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", d10);
        } else {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        }
        x += 17.0f;
    } else {
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
    }
    HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", d1);
    if (frac) {
        x += 11.0f;
        HSD_SisLib_AddSubtext(t, x, 333.0f, ".");
        x += 11.0f;
        HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", f1);
        x += 17.0f;
        HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", f2);
    } else {
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
    }
    HSD_SisLib_AddSubtext(t, 14.0f + x, 333.0f, "f");
    HSD_SisLib_AddSubtext(t, 25.0f + x, 333.0f, "t");
    HSD_SisLib_SetScale(t, 0, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 1, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 2, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 3, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 4, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 5, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 6, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 7, 0.55f, 0.7f);
    HSD_SisLib_SetScale(t, 8, 0.55f, 0.7f);
}

void mnCreateSelstadiumPointsText(s32 val, s8 digits) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0xFF, 0xFF, 0xFF, 0xFF};
    HSD_Text* t;
    f32 x;

    if (d->sis.text[1] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[1]);
        d->sis.text[1] = NULL;
    }
    t = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[1] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    x = 331.0f;
    x += 9.0f * (4 - digits);
    if (digits >= 4) {
        if (val >= 1000) {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", (val % 10000) / 1000);
        } else {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        }
        x += 17.0f;
    } else {
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
    }
    if (digits >= 3) {
        if (val >= 100) {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", (val % 1000) / 100);
        } else {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        }
        x += 17.0f;
    } else {
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
    }
    if (digits >= 2) {
        if (val >= 10) {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", (val % 100) / 10);
        } else {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        }
        x += 17.0f;
    } else {
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
    }
    HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", val % 10);
    x += 17.0f;
    HSD_SisLib_AddSubtext(t, x, 333.0f, "P");
    x += 12.0f;
    HSD_SisLib_AddSubtext(t, x, 333.0f, "t");
    x += 9.0f;
    HSD_SisLib_AddSubtext(t, x, 333.0f, "s");
    x += 8.0f;
    HSD_SisLib_AddSubtext(t, x, 333.0f, ".");
    HSD_SisLib_SetScale(t, 0, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 1, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 2, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 3, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 4, 0.55f, 0.7f);
    HSD_SisLib_SetScale(t, 5, 0.55f, 0.7f);
    HSD_SisLib_SetScale(t, 6, 0.55f, 0.7f);
    HSD_SisLib_SetScale(t, 7, 0.55f, 0.7f);
}

void mnCreateSelstadiumNumberText(s16 val, s8 digits, s8 flag) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0xFF, 0xFF, 0xFF, 0xFF};
    HSD_Text* t;
    f32 x;

    if (d->sis.text[1] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[1]);
        d->sis.text[1] = NULL;
    }
    t = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[1] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    x = 338.0f;
    x += 9.0f * (4 - digits);
    if (flag == 0) {
        x += 12.0f;
    }
    if (digits >= 4) {
        if (val >= 1000) {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", (val % 10000) / 1000);
        } else {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        }
        x += 17.0f;
    } else {
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
    }
    if (digits >= 3) {
        if (val >= 100) {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", (val % 1000) / 100);
        } else {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        }
        x += 17.0f;
    } else {
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
    }
    if (digits >= 2) {
        if (val >= 10) {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", (val % 100) / 10);
        } else {
            HSD_SisLib_AddSubtext(t, x, 333.0f, "");
        }
        x += 17.0f;
    } else {
        HSD_SisLib_AddSubtext(t, x, 333.0f, "");
    }
    HSD_SisLib_AddSubtext(t, x, 333.0f, "%d", val % 10);
    HSD_SisLib_SetScale(t, 0, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 1, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 2, 0.5f, 0.75f);
    HSD_SisLib_SetScale(t, 3, 0.5f, 0.75f);
}

void mnCreateSelstadiumEnemyCountText(s16 val, s8 digits) {
    mnCreateSelstadiumNumberText(val, digits, 0);
}

void mnLoadSisStadiumTitleData(void) {
    HSD_SisLib_LoadSisFile(0, "SisStadiumTitle.dat", "SIS_StadiumTitleData");
}

void mnSetStadiumTitleDescription(s8 id) {
    MnGlobal* d = mnGetGlobal();
    HSD_Text* t;
    s8 n;
    s8 m;
    f32 x, y, w, hh;

    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    if (id != -1) {
        t = HSD_SisLib_CreateGObj(0, d->sis.canvas, 96.0f, 327.6f,
                        10.0f, 448.0f, 44.8f);
        n = HSD_SisLib_CountNewlines(t, id);
        m = 22.4f * n + 10.5f * (n - 1);
        t->pos_x = 96.0f;
        t->pos_y = 350.0f - (f32)m / 2.0f;
        t->pos_z = 10.0f;
        t->box_size_x = 448.0f;
        t->box_size_y = m;
        d->sis.text[0] = t;
        t->font_size.x = 1.0f;
        t->font_size.y = 1.0f;
        HSD_SisLib_SetSisText(t, id);
        t->depth_compare = 0;
    }
}

void mnCreateResultBoardTimeText(Vec3* world, s8 a, s8 b, s8 c, s8 show) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    t = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[0] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-142.0f);
    pos.y += (-50.0f);
    if (show) {
        if (a > 99) {
            a = 99;
            b = 59;
            c = 99;
        }
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", a / 10);
        HSD_SisLib_AddSubtext(t, 27.0f + x, pos.y, "%d", a % 10);
        HSD_SisLib_AddSubtext(t, 48.0f + x, pos.y, "\201F");
        x = 69.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", b / 10);
        HSD_SisLib_AddSubtext(t, 27.0f + x, pos.y, "%d", b % 10);
        HSD_SisLib_AddSubtext(t, 48.0f + x, pos.y, "\201F");
        x = 138.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", c / 10);
        HSD_SisLib_AddSubtext(t, 27.0f + x, pos.y, "%d", c % 10);
    } else {
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 27.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 48.0f + x, pos.y, "\201F");
        x = 69.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 27.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 48.0f + x, pos.y, "\201F");
        x = 138.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 27.0f + x, pos.y, "-");
    }
    HSD_SisLib_SetScale(t, 0, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 1, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 2, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 3, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 4, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 5, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 6, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 7, 0.81f, 1.4f);
}

void mnCreateResultBoardDistText(Vec3* world, f32 val, s8 show) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    val = val / 0.304788f;
    if (val >= 1000000.0f) {
        val = 1000000.0f;
    }
    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
    t = HSD_SisLib_Create(0, d->sis.canvas);
    d->sis.text[0] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-142.0f);
    pos.y += (-50.0f);
    x = pos.x;
    if (show) {
        if (val >= 100000.0f) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", ((s32)val % 1000000) / 100000);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (val >= 10000.0f) {
            HSD_SisLib_AddSubtext(t, 26.0f + x, pos.y, "%d", ((s32)val % 100000) / 10000);
        } else {
            HSD_SisLib_AddSubtext(t, 26.0f + x, pos.y, "");
        }
        if (val >= 1000.0f) {
            HSD_SisLib_AddSubtext(t, 52.0f + x, pos.y, "%d", ((s32)val % 10000) / 1000);
        } else {
            HSD_SisLib_AddSubtext(t, 52.0f + x, pos.y, "");
        }
        if (val >= 100.0f) {
            HSD_SisLib_AddSubtext(t, 78.0f + x, pos.y, "%d", ((s32)val % 1000) / 100);
        } else {
            HSD_SisLib_AddSubtext(t, 78.0f + x, pos.y, "");
        }
        if (val >= 10.0f) {
            HSD_SisLib_AddSubtext(t, 104.0f + x, pos.y, "%d", ((s32)val % 100) / 10);
        } else {
            HSD_SisLib_AddSubtext(t, 104.0f + x, pos.y, "");
        }
        HSD_SisLib_AddSubtext(t, 130.0f + x, pos.y, "%d", (s32)val % 10);
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 26.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 52.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 78.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 104.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 130.0f + x, pos.y, "-");
    }
    HSD_SisLib_AddSubtext(t, 151.0f + x, pos.y, "f");
    HSD_SisLib_AddSubtext(t, 167.0f + x, pos.y, "t");
    HSD_SisLib_SetScale(t, 0, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 1, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 2, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 3, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 4, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 5, 0.81f, 1.4f);
    HSD_SisLib_SetScale(t, 6, 0.93f, 1.4f);
    HSD_SisLib_SetScale(t, 7, 0.93f, 1.4f);
}

void mnCreateResultBoardCountText(Vec3* world, s8 n) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0xFF, 0xFF, 0xFF, 0x00};
    Vec3 pos;
    HSD_GObj* o;
    HSD_Text* t;
    f32 x;

    if (n > 0) {
        if (n > 99) {
            n = 99;
        }
        if (d->sis.text[1] != NULL) {
            HSD_SisLib_Destroy(d->sis.text[1]);
            d->sis.text[1] = NULL;
        }
        t = HSD_SisLib_Create(0, d->sis.canvas);
        d->sis.text[1] = t;
        initText(t, 1.0f, 10.0f, 0.0f);
        t->default_kerning = 0;
        t->text_color = color;
        o = mnGetGlobal()->camera;
        if (o != NULL) {
            lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
        }
        pos.x += (-94.0f);
        pos.y += 12.0f;
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "\201~");
        if (n >= 10) {
            HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "%d", n / 10);
            HSD_SisLib_AddSubtext(t, 40.0f + x, pos.y, "%d", n % 10);
        } else {
            x = 20.0f + x;
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", n);
        }
        HSD_SisLib_SetScale(t, 0, 0.8f, 0.8f);
        HSD_SisLib_SetScale(t, 1, 0.8f, 0.8f);
        HSD_SisLib_SetScale(t, 2, 0.8f, 0.8f);
    }
}

void mnCreateResultAllrankTimeText(s8 slot, Vec3* world, s8 a, s8 b, s8 c, s8 show) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    slot += 4;
    if (d->var_slot_text[slot] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot]);
        d->var_slot_text[slot] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-244.0f);
    pos.y += (-22.0f);
    if (show) {
        if (a > 99) {
            a = 99;
            b = 59;
            c = 99;
        }
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", a / 10);
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "%d", a % 10);
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 29.5f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", b / 10);
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "%d", b % 10);
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 59.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", c / 10);
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "%d", c % 10);
    } else {
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 29.5f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 59.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "-");
    }
    HSD_SisLib_SetScale(t, 0, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 1, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 2, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 3, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 4, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 5, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 6, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 7, 0.35f, 0.6f);
}

/* where a time field's ones digit goes, 23 right of its tens digit at x: a plain static helper, inlined into
 * mnCreateResultBoard2TimeText; defined here its 23.0f comes ahead of mnCreateResultAllrankDistText's literals */
static f32 onesDigitX(f32 x)
{
    return 23.0f + x;
}

void mnCreateResultAllrankDistText(s8 slot, Vec3* world, f32 val, s8 show) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    val = val / 0.304788f;
    if (val >= 1000000.0f) {
        val = 1000000.0f;
    }
    slot += 4;
    if (d->var_slot_text[slot] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot]);
        d->var_slot_text[slot] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-242.0f);
    pos.y += (-22.0f);
    x = pos.x;
    if (show) {
        if (val >= 100000.0f) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", ((s32)val % 1000000) / 100000);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (val >= 10000.0f) {
            HSD_SisLib_AddSubtext(t, 11.0f + x, pos.y, "%d", ((s32)val % 100000) / 10000);
        } else {
            HSD_SisLib_AddSubtext(t, 11.0f + x, pos.y, "");
        }
        if (val >= 1000.0f) {
            HSD_SisLib_AddSubtext(t, 22.0f + x, pos.y, "%d", ((s32)val % 10000) / 1000);
        } else {
            HSD_SisLib_AddSubtext(t, 22.0f + x, pos.y, "");
        }
        if (val >= 100.0f) {
            HSD_SisLib_AddSubtext(t, 33.0f + x, pos.y, "%d", ((s32)val % 1000) / 100);
        } else {
            HSD_SisLib_AddSubtext(t, 33.0f + x, pos.y, "");
        }
        if (val >= 10.0f) {
            HSD_SisLib_AddSubtext(t, 44.0f + x, pos.y, "%d", ((s32)val % 100) / 10);
        } else {
            HSD_SisLib_AddSubtext(t, 44.0f + x, pos.y, "");
        }
        HSD_SisLib_AddSubtext(t, 55.0f + x, pos.y, "%d", (s32)val % 10);
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 22.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 33.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 44.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 55.0f + x, pos.y, "-");
    }
    HSD_SisLib_AddSubtext(t, 64.0f + x, pos.y, "f");
    HSD_SisLib_AddSubtext(t, 71.0f + x, pos.y, "t");
    HSD_SisLib_SetScale(t, 0, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 1, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 2, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 3, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 4, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 5, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 6, 0.4f, 0.6f);
    HSD_SisLib_SetScale(t, 7, 0.4f, 0.6f);
}

void mnCreateResultBoard2TimeText(s8 sel, Vec3* world, s8 a, s8 b, s8 c, s8 show) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    if (sel == 0) {
        if (d->sis.text[1] != NULL) {
            HSD_SisLib_Destroy(d->sis.text[1]);
            d->sis.text[1] = NULL;
        }
        t = HSD_SisLib_Create(0, d->sis.canvas);
        d->sis.text[1] = t;
    } else {
        if (d->sis.text[2] != NULL) {
            HSD_SisLib_Destroy(d->sis.text[2]);
            d->sis.text[2] = NULL;
        }
        t = HSD_SisLib_Create(0, d->sis.canvas);
        d->sis.text[2] = t;
    }
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-121.0f);
    pos.y += (-41.0f);
    if (show) {
        if (a > 99) {
            a = 99;
            b = 59;
            c = 99;
        }
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", a / 10);
        HSD_SisLib_AddSubtext(t, onesDigitX(x), pos.y, "%d", a % 10);
        HSD_SisLib_AddSubtext(t, 41.0f + x, pos.y, "\201F");
        x = 59.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", b / 10);
        HSD_SisLib_AddSubtext(t, onesDigitX(x), pos.y, "%d", b % 10);
        HSD_SisLib_AddSubtext(t, 41.0f + x, pos.y, "\201F");
        x = 118.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", c / 10);
        HSD_SisLib_AddSubtext(t, onesDigitX(x), pos.y, "%d", c % 10);
    } else {
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, onesDigitX(x), pos.y, "-");
        HSD_SisLib_AddSubtext(t, 41.0f + x, pos.y, "\201F");
        x = 59.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, onesDigitX(x), pos.y, "-");
        HSD_SisLib_AddSubtext(t, 41.0f + x, pos.y, "\201F");
        x = 118.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, onesDigitX(x), pos.y, "-");
    }
    HSD_SisLib_SetScale(t, 0, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 1, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 2, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 3, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 4, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 5, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 6, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 7, 0.7f, 1.2f);
}

void mnCreateResultBoard2DistText(s8 sel, Vec3* world, f32 val, s8 show) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    val = val / 0.304788f;
    if (val >= 1000000.0f) {
        val = 1000000.0f;
    }
    if (sel == 0) {
        if (d->sis.text[1] != NULL) {
            HSD_SisLib_Destroy(d->sis.text[1]);
            d->sis.text[1] = NULL;
        }
        t = HSD_SisLib_Create(0, d->sis.canvas);
        d->sis.text[1] = t;
    } else {
        if (d->sis.text[2] != NULL) {
            HSD_SisLib_Destroy(d->sis.text[2]);
            d->sis.text[2] = NULL;
        }
        t = HSD_SisLib_Create(0, d->sis.canvas);
        d->sis.text[2] = t;
    }
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-119.0f);
    pos.y += (-41.0f);
    x = pos.x;
    if (show) {
        if (val >= 100000.0f) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", ((s32)val % 1000000) / 100000);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (val >= 10000.0f) {
            HSD_SisLib_AddSubtext(t, 22.0f + x, pos.y, "%d", ((s32)val % 100000) / 10000);
        } else {
            HSD_SisLib_AddSubtext(t, 22.0f + x, pos.y, "");
        }
        if (val >= 1000.0f) {
            HSD_SisLib_AddSubtext(t, 44.0f + x, pos.y, "%d", ((s32)val % 10000) / 1000);
        } else {
            HSD_SisLib_AddSubtext(t, 44.0f + x, pos.y, "");
        }
        if (val >= 100.0f) {
            HSD_SisLib_AddSubtext(t, 66.0f + x, pos.y, "%d", ((s32)val % 1000) / 100);
        } else {
            HSD_SisLib_AddSubtext(t, 66.0f + x, pos.y, "");
        }
        if (val >= 10.0f) {
            HSD_SisLib_AddSubtext(t, 88.0f + x, pos.y, "%d", ((s32)val % 100) / 10);
        } else {
            HSD_SisLib_AddSubtext(t, 88.0f + x, pos.y, "");
        }
        HSD_SisLib_AddSubtext(t, 110.0f + x, pos.y, "%d", (s32)val % 10);
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 22.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 44.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 66.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 88.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 110.0f + x, pos.y, "-");
    }
    HSD_SisLib_AddSubtext(t, 128.0f + x, pos.y, "f");
    HSD_SisLib_AddSubtext(t, 142.0f + x, pos.y, "t");
    HSD_SisLib_SetScale(t, 0, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 1, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 2, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 3, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 4, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 5, 0.7f, 1.2f);
    HSD_SisLib_SetScale(t, 6, 0.8f, 1.2f);
    HSD_SisLib_SetScale(t, 7, 0.8f, 1.2f);
}

void mnDestroyResultBoard2Text(s8 sel) {
    MnGlobal* d = mnGetGlobal();

    if (sel == 0) {
        if (d->sis.text[1] != NULL) {
            HSD_SisLib_Destroy(d->sis.text[1]);
            d->sis.text[1] = NULL;
        }
    } else {
        if (d->sis.text[2] != NULL) {
            HSD_SisLib_Destroy(d->sis.text[2]);
            d->sis.text[2] = NULL;
        }
    }
}

void mnCreateResultBoard2CountText(s8 slot, Vec3* world, s8 n) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0xFF, 0xFF, 0xFF, 0x00};
    Vec3 pos;
    HSD_GObj* o;
    HSD_Text* t;
    f32 x;

    if (n > 0) {
        if (n > 99) {
            n = 99;
        }
        if (d->var_slot_text[slot] != NULL) {
            HSD_SisLib_Destroy(d->var_slot_text[slot]);
            d->var_slot_text[slot] = NULL;
        }
        t = HSD_SisLib_Create(0, d->canvas);
        d->var_slot_text[slot] = t;
        initText(t, 1.0f, 10.0f, 0.0f);
        t->default_kerning = 0;
        t->text_color = color;
        o = mnGetGlobal()->camera;
        if (o != NULL) {
            lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
        }
        pos.x += (-89.0f);
        pos.y += 8.0f;
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "\201~");
        if (n >= 10) {
            HSD_SisLib_AddSubtext(t, 18.0f + x, pos.y, "%d", n / 10);
            HSD_SisLib_AddSubtext(t, 36.0f + x, pos.y, "%d", n % 10);
        } else {
            x = 18.0f + x;
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", n);
        }
        HSD_SisLib_SetScale(t, 0, 0.7f, 0.7f);
        HSD_SisLib_SetScale(t, 1, 0.7f, 0.7f);
        HSD_SisLib_SetScale(t, 2, 0.7f, 0.7f);
    }
}

void mnCreateResultAllrank2TimeText(s8 slot, Vec3* world, s8 a, s8 b, s8 c, s8 show) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    slot += 4;
    if (d->var_slot_text[slot] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot]);
        d->var_slot_text[slot] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-231.0f);
    pos.y += (-22.0f);
    if (show) {
        if (a > 99) {
            a = 99;
            b = 59;
            c = 99;
        }
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", a / 10);
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "%d", a % 10);
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 29.5f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", b / 10);
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "%d", b % 10);
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 59.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", c / 10);
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "%d", c % 10);
    } else {
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "'");
        x = 29.5f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 59.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "-");
    }
    HSD_SisLib_SetScale(t, 0, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 1, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 2, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 3, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 4, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 5, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 6, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 7, 0.35f, 0.6f);
}

void mnCreateResultAllrank2DistText(s8 slot, Vec3* world, f32 val, s8 show) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    val = val / 0.304788f;
    if (val >= 1000000.0f) {
        val = 1000000.0f;
    }
    slot += 4;
    if (d->var_slot_text[slot] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot]);
        d->var_slot_text[slot] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-230.0f);
    pos.y += (-22.0f);
    x = pos.x;
    if (show) {
        if (val >= 100000.0f) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", ((s32)val % 1000000) / 100000);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (val >= 10000.0f) {
            HSD_SisLib_AddSubtext(t, 11.0f + x, pos.y, "%d", ((s32)val % 100000) / 10000);
        } else {
            HSD_SisLib_AddSubtext(t, 11.0f + x, pos.y, "");
        }
        if (val >= 1000.0f) {
            HSD_SisLib_AddSubtext(t, 22.0f + x, pos.y, "%d", ((s32)val % 10000) / 1000);
        } else {
            HSD_SisLib_AddSubtext(t, 22.0f + x, pos.y, "");
        }
        if (val >= 100.0f) {
            HSD_SisLib_AddSubtext(t, 33.0f + x, pos.y, "%d", ((s32)val % 1000) / 100);
        } else {
            HSD_SisLib_AddSubtext(t, 33.0f + x, pos.y, "");
        }
        if (val >= 10.0f) {
            HSD_SisLib_AddSubtext(t, 44.0f + x, pos.y, "%d", ((s32)val % 100) / 10);
        } else {
            HSD_SisLib_AddSubtext(t, 44.0f + x, pos.y, "");
        }
        HSD_SisLib_AddSubtext(t, 55.0f + x, pos.y, "%d", (s32)val % 10);
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 22.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 33.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 44.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 55.0f + x, pos.y, "-");
    }
    HSD_SisLib_AddSubtext(t, 64.0f + x, pos.y, "f");
    HSD_SisLib_AddSubtext(t, 71.0f + x, pos.y, "t");
    HSD_SisLib_SetScale(t, 0, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 1, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 2, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 3, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 4, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 5, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 6, 0.4f, 0.6f);
    HSD_SisLib_SetScale(t, 7, 0.4f, 0.6f);
}

void mnCreateResult4BoardTimeText(s8 slot, Vec3* world, s8 a, s8 b, s8 c, s8 show) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    if (d->var_slot_text[slot] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot]);
        d->var_slot_text[slot] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-155.4f);
    pos.y += (-38.9f);
    if (show) {
        if (a > 99) {
            a = 99;
            b = 59;
            c = 99;
        }
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", a / 10);
        HSD_SisLib_AddSubtext(t, 19.0f + x, pos.y, "%d", a % 10);
        HSD_SisLib_AddSubtext(t, 34.0f + x, pos.y, "\201F");
        x = 49.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", b / 10);
        HSD_SisLib_AddSubtext(t, 19.0f + x, pos.y, "%d", b % 10);
        HSD_SisLib_AddSubtext(t, 34.0f + x, pos.y, "\201F");
        x = 98.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", c / 10);
        HSD_SisLib_AddSubtext(t, 19.0f + x, pos.y, "%d", c % 10);
    } else {
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 19.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 34.0f + x, pos.y, "\201F");
        x = 49.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 19.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 34.0f + x, pos.y, "\201F");
        x = 98.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 19.0f + x, pos.y, "-");
    }
    HSD_SisLib_SetScale(t, 0, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 1, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 2, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 3, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 4, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 5, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 6, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 7, 0.58f, 1.0f);
}

void mnCreateResult4BoardDistText(s8 slot, Vec3* world, f32 val, s8 show) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    val = val / 0.304788f;
    if (d->var_slot_text[slot] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot]);
        d->var_slot_text[slot] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-155.0f);
    pos.y += (-38.9f);
    x = pos.x;
    if (show) {
        if (val >= 100000.0f) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", ((s32)val % 1000000) / 100000);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (val >= 10000.0f) {
            HSD_SisLib_AddSubtext(t, 18.0f + x, pos.y, "%d", ((s32)val % 100000) / 10000);
        } else {
            HSD_SisLib_AddSubtext(t, 18.0f + x, pos.y, "");
        }
        if (val >= 1000.0f) {
            HSD_SisLib_AddSubtext(t, 36.0f + x, pos.y, "%d", ((s32)val % 10000) / 1000);
        } else {
            HSD_SisLib_AddSubtext(t, 36.0f + x, pos.y, "");
        }
        if (val >= 100.0f) {
            HSD_SisLib_AddSubtext(t, 54.0f + x, pos.y, "%d", ((s32)val % 1000) / 100);
        } else {
            HSD_SisLib_AddSubtext(t, 54.0f + x, pos.y, "");
        }
        if (val >= 10.0f) {
            HSD_SisLib_AddSubtext(t, 72.0f + x, pos.y, "%d", ((s32)val % 100) / 10);
        } else {
            HSD_SisLib_AddSubtext(t, 72.0f + x, pos.y, "");
        }
        HSD_SisLib_AddSubtext(t, 90.0f + x, pos.y, "%d", (s32)val % 10);
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 18.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 36.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 54.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 72.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 90.0f + x, pos.y, "-");
    }
    HSD_SisLib_AddSubtext(t, 104.0f + x, pos.y, "f");
    HSD_SisLib_AddSubtext(t, 115.0f + x, pos.y, "t");
    HSD_SisLib_SetScale(t, 0, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 1, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 2, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 3, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 4, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 5, 0.58f, 1.0f);
    HSD_SisLib_SetScale(t, 6, 0.8f, 1.0f);
    HSD_SisLib_SetScale(t, 7, 0.8f, 1.0f);
}

void mnCreateResult4BoardCountText(s8 slot, Vec3* world, s8 n) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0xFF, 0xFF, 0xFF, 0x00};
    Vec3 pos;
    HSD_GObj* o;
    HSD_Text* t;
    f32 x;

    if (n > 0) {
        if (n > 99) {
            n = 99;
        }
        if (d->var_slot_text[4 + slot] != NULL) {
            HSD_SisLib_Destroy(d->var_slot_text[4 + slot]);
            d->var_slot_text[4 + slot] = NULL;
        }
        t = HSD_SisLib_Create(0, d->canvas);
        d->var_slot_text[4 + slot] = t;
        initText(t, 1.0f, 10.0f, 0.0f);
        t->default_kerning = 0;
        t->text_color = color;
        o = mnGetGlobal()->camera;
        if (o != NULL) {
            lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
        }
        pos.x += (-120.9f);
        pos.y += 6.1f;
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "\201~");
        if (n >= 10) {
            HSD_SisLib_AddSubtext(t, 16.0f + x, pos.y, "%d", n / 10);
            HSD_SisLib_AddSubtext(t, 32.0f + x, pos.y, "%d", n % 10);
        } else {
            x = 16.0f + x;
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", n);
        }
        HSD_SisLib_SetScale(t, 0, 0.6f, 0.6f);
        HSD_SisLib_SetScale(t, 1, 0.6f, 0.6f);
        HSD_SisLib_SetScale(t, 2, 0.6f, 0.6f);
    }
}

void mnDestroyResult4BoardTexts(s8 slot) {
    MnSisTexts* d = &mnGetGlobal()->sis;

    if (d->var_slot_text[slot] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot]);
        d->var_slot_text[slot] = NULL;
    }
    if (d->var_slot_text[slot + 4] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot + 4]);
        d->var_slot_text[slot + 4] = NULL;
    }
}

void mnCreateResultBoardm2dTimeText(s8 slot, Vec3* world, s8 a, s8 b, s8 c) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    if (d->var_slot_text[slot] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot]);
        d->var_slot_text[slot] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += (-56.0f);
    pos.y += 59.0f;
    if (a != -1) {
        if (a > 99) {
            a = 99;
            b = 59;
            c = 99;
        }
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", a / 10);
        HSD_SisLib_AddSubtext(t, 15.0f + x, pos.y, "%d", a % 10);
        HSD_SisLib_AddSubtext(t, 27.0f + x, pos.y, "\201F");
        x = 39.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", b / 10);
        HSD_SisLib_AddSubtext(t, 15.0f + x, pos.y, "%d", b % 10);
        HSD_SisLib_AddSubtext(t, 27.0f + x, pos.y, "\201F");
        x = 78.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", c / 10);
        HSD_SisLib_AddSubtext(t, 15.0f + x, pos.y, "%d", c % 10);
    } else {
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 15.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 27.0f + x, pos.y, "\201F");
        x = 39.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 15.0f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 27.0f + x, pos.y, "\201F");
        x = 78.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 15.0f + x, pos.y, "-");
    }
    HSD_SisLib_SetScale(t, 0, 0.45f, 0.8f);
    HSD_SisLib_SetScale(t, 1, 0.45f, 0.8f);
    HSD_SisLib_SetScale(t, 2, 0.45f, 0.8f);
    HSD_SisLib_SetScale(t, 3, 0.45f, 0.8f);
    HSD_SisLib_SetScale(t, 4, 0.45f, 0.8f);
    HSD_SisLib_SetScale(t, 5, 0.45f, 0.8f);
    HSD_SisLib_SetScale(t, 6, 0.45f, 0.8f);
    HSD_SisLib_SetScale(t, 7, 0.45f, 0.8f);
}

void mnCreateResultBoardm2dWinCountText(s8 slot, Vec3* world, s8 n) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0xFF, 0xFF, 0xFF, 0x00};
    Vec3 pos;
    HSD_GObj* o;
    HSD_Text* t;
    f32 x;

    if (n > 0) {
        if (n > 99) {
            n = 99;
        }
        if (d->var_result_texts[slot] != NULL) {
            HSD_SisLib_Destroy(d->var_result_texts[slot]);
            d->var_result_texts[slot] = NULL;
        }
        t = HSD_SisLib_Create(0, d->canvas);
        d->var_result_texts[slot] = t;
        initText(t, 1.0f, 10.0f, 0.0f);
        t->default_kerning = 0;
        t->text_color = color;
        o = mnGetGlobal()->camera;
        if (o != NULL) {
            lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
        }
        pos.x += (-45.0f);
        pos.y += 86.0f;
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "\201~");
        if (n >= 10) {
            HSD_SisLib_AddSubtext(t, 13.0f + x, pos.y, "%d", n / 10);
            HSD_SisLib_AddSubtext(t, 26.0f + x, pos.y, "%d", n % 10);
        } else {
            x = 13.0f + x;
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", n);
        }
        HSD_SisLib_SetScale(t, 0, 0.5f, 0.5f);
        HSD_SisLib_SetScale(t, 1, 0.5f, 0.5f);
        HSD_SisLib_SetScale(t, 2, 0.5f, 0.5f);
    }
}

void mnLoadSisResultCtData(void) {
    HSD_SisLib_LoadSisFile(0, "SisResultCt.dat", "SIS_ResultCtData");
}

/* per-kind layout of the m:s:cs time readout (mnResultCtTimeLayout[kind]): subtext scale, offset from the projected
   world position, x of the seconds / hundredths columns, step to a column's second digit and to its colon */
typedef struct {
    f32 scale_x;
    f32 scale_y;
    f32 x08;
    f32 x0C;
    f32 offset_x;
    f32 offset_y;
    f32 sec_x;
    f32 csec_x;
    f32 digit_w;
    f32 colon_x;
} MnResultCtTimeLayout;

MnResultCtTimeLayout mnResultCtTimeLayout[] = {
    { 0.7f, 1.2f, 1.0f, 1.2f, 4.0f, -18.0f, 59.0f, 118.0f, 23.0f, 41.0f },
    { 0.7f, 1.2f, 1.0f, 1.2f, 7.0f, -18.0f, 59.0f, 118.0f, 23.0f, 41.0f },
    { 0.7f, 1.2f, 1.0f, 1.2f, 14.0f, -18.0f, 59.0f, 118.0f, 23.0f, 41.0f },
};

void mnCreateResultCtTimeText(s8 kind, s8 slot, Vec3* world, s8 a, s8 b, s8 c) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    MnResultCtTimeLayout* l;
    f32 x;
    s32 i;

    l = &mnResultCtTimeLayout[kind];
    if (d->var_slot_text[slot * 2] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot * 2]);
        d->var_slot_text[slot * 2] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot * 2] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += l->offset_x;
    pos.y += l->offset_y;
    if (a > 99) {
        a = 99;
        b = 59;
        c = 99;
    }
    x = pos.x;
    HSD_SisLib_AddSubtext(t, x, pos.y, "%d", a / 10);
    HSD_SisLib_AddSubtext(t, x + l->digit_w, pos.y, "%d", a % 10);
    HSD_SisLib_AddSubtext(t, x + l->colon_x, pos.y, "\201F");
    x = pos.x + l->sec_x;
    HSD_SisLib_AddSubtext(t, x, pos.y, "%d", b / 10);
    HSD_SisLib_AddSubtext(t, x + l->digit_w, pos.y, "%d", b % 10);
    HSD_SisLib_AddSubtext(t, x + l->colon_x, pos.y, "\201F");
    x = pos.x + l->csec_x;
    HSD_SisLib_AddSubtext(t, x, pos.y, "%d", c / 10);
    HSD_SisLib_AddSubtext(t, x + l->digit_w, pos.y, "%d", c % 10);
    for (i = 0; i < 8; i++) {
        HSD_SisLib_SetScale(t, i, l->scale_x, l->scale_y);
    }
}

void mnCreateResultBoardCtTimeText(Vec3* world, s8 a, s8 b, s8 c) {
    mnCreateResultCtTimeText(0, 0, world, a, b, c);
}

void mnCreateResultBoard2CtTimeText(s8 slot, Vec3* world, s8 a, s8 b, s8 c) {
    mnCreateResultCtTimeText(1, slot, world, a, b, c);
}

void mnCreateResultBoard4CtTimeText(s8 slot, Vec3* world, s8 a, s8 b, s8 c) {
    mnCreateResultCtTimeText(2, slot, world, a, b, c);
}

/* per-kind layout of a number + unit readout (mnCreateResultCtDistText "ft", mnCreateResultCtPointsText "Pts."): digit and unit subtext scales,
   offset from the projected world position, digit width; suffix_x[] places the four subtexts after the last integer
   digit: "." / fraction / "f" / "t" in mnCreateResultCtDistText (steps for the first two, offsets for the unit), "P" / "t" / "s" /
   "." in mnCreateResultCtPointsText (each a step from the previous one) */
typedef struct {
    f32 scale_x;
    f32 scale_y;
    f32 unit_scale_x;
    f32 unit_scale_y;
    f32 offset_x;
    f32 offset_y;
    f32 digit_w;
    f32 suffix_x[4];
} MnResultCtUnitLayout;

MnResultCtUnitLayout mnResultCtDistLayout[] = {
    { 0.7f, 1.2f, 0.9f, 1.2f, 0.0f, -18.0f, 22.0f, { 15.0f, 14.0f, 18.0f, 32.0f } },
    { 0.7f, 1.2f, 0.9f, 1.2f, 3.0f, -18.0f, 22.0f, { 15.0f, 14.0f, 18.0f, 32.0f } },
    { 0.7f, 1.2f, 0.9f, 1.2f, 1e+01f, -18.0f, 22.0f, { 15.0f, 14.0f, 18.0f, 32.0f } },
};

void mnCreateResultCtDistText(s8 kind, s8 slot, Vec3* world, s8 digits, s8 frac, f32 val) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    MnResultCtUnitLayout* l;
    f32 x;
    f32 w;
    f32 pw;
    s32 d1000, d100, d10, d1, f1, f2;

    val = val / 0.304788f;
    l = &mnResultCtDistLayout[kind];
    if (digits == 4 && val >= 10000.0f) {
        val = 9999.99f;
    }
    if (digits == 3 && val >= 1000.0f) {
        val = 999.99f;
    }
    d1000 = (s32)val / 1000;
    d100 = ((s32)val / 100) % 10;
    d10 = ((s32)val / 10) % 10;
    d1 = (s32)val % 10;
    f1 = (s32)(10.0f * val) % 10;
    f2 = (s32)(100.0f * val) % 10;
    if (d->var_slot_text[slot * 2] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot * 2]);
        d->var_slot_text[slot * 2] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot * 2] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += l->offset_x;
    pos.y += l->offset_y;
    w = l->digit_w;
    pw = w / 2.0f;
    x = pos.x;
    x += pw * (4 - digits);
    if (frac == 0) {
        x += (l->suffix_x[0] + (l->suffix_x[1] + w)) / 2.0f;
    }
    if (digits >= 4) {
        if (val >= 1000.0f) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", d1000);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        x += l->digit_w;
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
    }
    if (digits >= 3) {
        if (val >= 100.0f) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", d100);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        x += l->digit_w;
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
    }
    if (digits >= 2) {
        if (val >= 10.0f) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", d10);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        x += l->digit_w;
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
    }
    HSD_SisLib_AddSubtext(t, x, pos.y, "%d", d1);
    if (frac) {
        x += l->suffix_x[0];
        HSD_SisLib_AddSubtext(t, x, pos.y, ".");
        x += l->suffix_x[1];
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", f1);
        x += l->digit_w;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", f2);
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
    }
    HSD_SisLib_AddSubtext(t, x + l->suffix_x[2], pos.y, "f");
    HSD_SisLib_AddSubtext(t, x + l->suffix_x[3], pos.y, "t");
    HSD_SisLib_SetScale(t, 0, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 1, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 2, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 3, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 4, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 5, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 6, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 7, l->unit_scale_x, l->unit_scale_y);
    HSD_SisLib_SetScale(t, 8, l->unit_scale_x, l->unit_scale_y);
}

void mnCreateResultBoardCtDistText(Vec3* world, s8 digits, s8 frac, f32 val) {
    mnCreateResultCtDistText(0, 0, world, digits, frac, val);
}

void mnCreateResultBoard2CtDistText(s8 slot, Vec3* world, s8 digits, s8 frac, f32 val) {
    mnCreateResultCtDistText(1, slot, world, digits, frac, val);
}

void mnCreateResultBoard4CtDistText(s8 slot, Vec3* world, s8 digits, s8 frac, f32 val) {
    mnCreateResultCtDistText(2, slot, world, digits, frac, val);
}

MnResultCtUnitLayout mnResultCtPointsLayout[] = {
    { 0.7f, 1.2f, 0.9f, 1.2f, 9.0f, -18.0f, 23.0f, { 23.0f, 17.0f, 13.0f, 12.0f } },
    { 0.7f, 1.2f, 0.9f, 1.2f, 13.0f, -18.0f, 23.0f, { 23.0f, 17.0f, 13.0f, 12.0f } },
    { 0.7f, 1.2f, 0.9f, 1.2f, 19.0f, -18.0f, 23.0f, { 23.0f, 17.0f, 13.0f, 12.0f } },
};

void mnCreateResultCtPointsText(s8 kind, s8 slot, Vec3* world, s16 val, s8 digits) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    MnResultCtUnitLayout* l;
    f32 x;
    f32 w;

    l = &mnResultCtPointsLayout[kind];
    if (d->var_slot_text[slot * 2] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot * 2]);
        d->var_slot_text[slot * 2] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot * 2] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += l->offset_x;
    pos.y += l->offset_y;
    w = l->digit_w / 2.0f; x = pos.x; x += w * (4 - digits);
    if (digits >= 4) {
        if (val >= 1000) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (val % 10000) / 1000);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        x += l->digit_w;
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
    }
    if (digits >= 3) {
        if (val >= 100) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (val % 1000) / 100);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        x += l->digit_w;
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
    }
    if (digits >= 2) {
        if (val >= 10) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (val % 100) / 10);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        x += l->digit_w;
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
    }
    HSD_SisLib_AddSubtext(t, x, pos.y, "%d", val % 10);
    x += l->suffix_x[0];
    HSD_SisLib_AddSubtext(t, x, pos.y, "P");
    x += l->suffix_x[1];
    HSD_SisLib_AddSubtext(t, x, pos.y, "t");
    x += l->suffix_x[2];
    HSD_SisLib_AddSubtext(t, x, pos.y, "s");
    x += l->suffix_x[3];
    HSD_SisLib_AddSubtext(t, x, pos.y, ".");
    HSD_SisLib_SetScale(t, 0, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 1, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 2, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 3, l->scale_x, l->scale_y);
    HSD_SisLib_SetScale(t, 4, l->unit_scale_x, l->unit_scale_y);
    HSD_SisLib_SetScale(t, 5, l->unit_scale_x, l->unit_scale_y);
    HSD_SisLib_SetScale(t, 6, l->unit_scale_x, l->unit_scale_y);
    HSD_SisLib_SetScale(t, 7, l->unit_scale_x, l->unit_scale_y);
}

void mnCreateResultBoardCtPointsText(Vec3* world, s16 val, s8 digits) {
    mnCreateResultCtPointsText(0, 0, world, val, digits);
}

void mnCreateResultBoard2CtPointsText(s8 slot, Vec3* world, s16 val, s8 digits) {
    mnCreateResultCtPointsText(1, slot, world, val, digits);
}

void mnCreateResultBoard4CtPointsText(s8 slot, Vec3* world, s16 val, s8 digits) {
    mnCreateResultCtPointsText(2, slot, world, val, digits);
}

/* per-kind layout of a plain number readout: digit scale, offset from the projected world position, digit width;
   frac_w is the width a fraction would take: with flag 0 the digits move right by half of it to stay centred (as
   mnCreateResultCtDistText does with suffix_x[0] + suffix_x[1] + digit_w when frac is 0) */
typedef struct {
    f32 scale_x;
    f32 scale_y;
    f32 offset_x;
    f32 offset_y;
    f32 digit_w;
    f32 frac_w;
} MnResultCtNumberLayout;

MnResultCtNumberLayout mnResultCtEnemyCountLayout[] = {
    { 0.7f, 1.2f, 21.0f, -18.0f, 23.0f, 32.0f },
    { 0.7f, 1.2f, 24.0f, -18.0f, 23.0f, 32.0f },
    { 0.7f, 1.2f, 31.0f, -18.0f, 23.0f, 32.0f },
};

static void mnCreateResultCtEnemyCountText(s8 kind, s8 slot, Vec3* world, s32 val, s8 digits, s8 flag) {
    Vec3 pos;
    HSD_Text* t;
    f32 pw;
    MnResultCtNumberLayout* l;
    f32 x;
    f32 w;
    HSD_GObj* o;
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    s32 i;

    l = &mnResultCtEnemyCountLayout[kind];
    if (d->var_slot_text[slot * 2] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot * 2]);
        d->var_slot_text[slot * 2] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_slot_text[slot * 2] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += l->offset_x;
    pos.y += l->offset_y;
    w = l->digit_w;
    pw = w / 2.0f;
    x = pos.x;
    x += pw * (4 - digits);
    if (flag == 0) {
        x += l->frac_w / 2.0f;
    }
    if (digits >= 4) {
        if (val >= 1000) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (val % 10000) / 1000);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        x += l->digit_w;
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
    }
    if (digits >= 3) {
        if (val >= 100) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (val % 1000) / 100);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        x += l->digit_w;
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
    }
    if (digits >= 2) {
        if (val >= 10) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (val % 100) / 10);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        x += l->digit_w;
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "");
    }
    HSD_SisLib_AddSubtext(t, x, pos.y, "%d", val % 10);
    for (i = 0; i < 4; i++) {
        HSD_SisLib_SetScale(t, i, l->scale_x, l->scale_y);
    }
}

void mnCreateResultBoardCtEnemyCountText(Vec3* world, s32 val, s8 digits) {
    mnCreateResultCtEnemyCountText(0, 0, world, val, digits, 0);
}

void mnCreateResultBoard2CtEnemyCountText(s8 slot, Vec3* world, s32 val, s8 digits) {
    mnCreateResultCtEnemyCountText(1, slot, world, val, digits, 0);
}

void mnCreateResultBoard4CtEnemyCountText(s8 slot, Vec3* world, s32 val, s8 digits) {
    mnCreateResultCtEnemyCountText(2, slot, world, val, digits, 0);
}

void mnDestroyResultBoardCtTexts(s8 slot) {
    MnSisTexts* d = &mnGetGlobal()->sis;

    if (d->var_slot_text[slot * 2] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot * 2]);
        d->var_slot_text[slot * 2] = NULL;
    }
    if (d->var_slot_text[slot * 2 + 1] != NULL) {
        HSD_SisLib_Destroy(d->var_slot_text[slot * 2 + 1]);
        d->var_slot_text[slot * 2 + 1] = NULL;
    }
}

void mnCreateResultBoardCtWinCountText(Vec3* world, s8 n) {
    MnGlobal* d = mnGetGlobal();
    GXColor color = {0xFF, 0xFF, 0xFF, 0x00};
    Vec3 pos;
    HSD_GObj* o;
    HSD_Text* t;
    f32 x;

    if (n > 0) {
        if (n > 99) {
            n = 99;
        }
        if (d->sis.win_count_text[0] != NULL) {
            HSD_SisLib_Destroy(d->sis.win_count_text[0]);
            d->sis.win_count_text[0] = NULL;
        }
        t = HSD_SisLib_Create(0, d->sis.canvas);
        d->sis.win_count_text[0] = t;
        initText(t, 1.0f, 10.0f, 0.0f);
        t->default_kerning = 0;
        t->text_color = color;
        o = mnGetGlobal()->camera;
        if (o != NULL) {
            lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
        }
        pos.x += (-150.0f);
        pos.y += (-58.0f);
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "\201~");
        if (n >= 10) {
            HSD_SisLib_AddSubtext(t, 16.0f + x, pos.y, "%d", (n % 100) / 10);
            HSD_SisLib_AddSubtext(t, 32.0f + x, pos.y, "%d", n % 10);
        } else {
            x = 16.0f + x;
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", n);
        }
        HSD_SisLib_SetScale(t, 0, 0.6f, 0.6f);
        HSD_SisLib_SetScale(t, 1, 0.6f, 0.6f);
        HSD_SisLib_SetScale(t, 2, 0.6f, 0.6f);
    }
}

void mnCreateResultBoard2CtWinCountText(s8 slot, Vec3* world, s8 n) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0xFF, 0xFF, 0xFF, 0x00};
    Vec3 pos;
    HSD_GObj* o;
    HSD_Text* t;
    f32 x;

    if (n > 0) {
        if (d->win_count_text[slot] != NULL) {
            HSD_SisLib_Destroy(d->win_count_text[slot]);
            d->win_count_text[slot] = NULL;
        }
        t = HSD_SisLib_Create(0, d->canvas);
        d->win_count_text[slot] = t;
        initText(t, 1.0f, 10.0f, 0.0f);
        t->default_kerning = 0;
        t->text_color = color;
        o = mnGetGlobal()->camera;
        if (o != NULL) {
            lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
        }
        pos.x += (-141.0f);
        pos.y += (-51.0f);
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "\201~");
        if (n >= 10) {
            HSD_SisLib_AddSubtext(t, 16.0f + x, pos.y, "%d", (n % 100) / 10);
            HSD_SisLib_AddSubtext(t, 32.0f + x, pos.y, "%d", n % 10);
        } else {
            x = 16.0f + x;
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", n);
        }
        HSD_SisLib_SetScale(t, 0, 0.6f, 0.6f);
        HSD_SisLib_SetScale(t, 1, 0.6f, 0.6f);
        HSD_SisLib_SetScale(t, 2, 0.6f, 0.6f);
    }
}

void mnCreateResultBoard4CtWinCountText(s8 slot, Vec3* world, s8 n) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0xFF, 0xFF, 0xFF, 0x00};
    Vec3 pos;
    HSD_GObj* o;
    HSD_Text* t;
    f32 x;

    if (n > 0) {
        if (n > 99) {
            n = 99;
        }
        if (d->win_count_text[slot] != NULL) {
            HSD_SisLib_Destroy(d->win_count_text[slot]);
            d->win_count_text[slot] = NULL;
        }
        t = HSD_SisLib_Create(0, d->canvas);
        d->win_count_text[slot] = t;
        initText(t, 1.0f, 10.0f, 0.0f);
        t->default_kerning = 0;
        t->text_color = color;
        o = mnGetGlobal()->camera;
        if (o != NULL) {
            lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
        }
        pos.x += (-134.0f);
        pos.y += (-49.0f);
        x = pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "\201~");
        if (n >= 10) {
            HSD_SisLib_AddSubtext(t, 16.0f + x, pos.y, "%d", (n % 100) / 10);
            HSD_SisLib_AddSubtext(t, 32.0f + x, pos.y, "%d", n % 10);
        } else {
            x = 16.0f + x;
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", n);
        }
        HSD_SisLib_SetScale(t, 0, 0.6f, 0.6f);
        HSD_SisLib_SetScale(t, 1, 0.6f, 0.6f);
        HSD_SisLib_SetScale(t, 2, 0.6f, 0.6f);
    }
}

void mnCreateResultAllrankCtTimeText(s8 slot, Vec3* world, s8 a, s8 b, s8 c, s8 show) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;
    s32 i;

    if (d->var_result_texts[slot * 2] != NULL) {
        HSD_SisLib_Destroy(d->var_result_texts[slot * 2]);
        d->var_result_texts[slot * 2] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_result_texts[slot * 2] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += 133.0f;
    pos.y += (-21.3f);
    x = pos.x;
    if (!show) {
        if (a > 99) {
            a = 99;
            b = 59;
            c = 99;
        }
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", a / 10);
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "%d", a % 10);
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 29.5f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", b / 10);
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "%d", b % 10);
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 59.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", c / 10);
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "%d", c % 10);
    } else {
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 29.5f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 20.0f + x, pos.y, "\201F");
        x = 59.0f + pos.x;
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        HSD_SisLib_AddSubtext(t, 11.5f + x, pos.y, "-");
    }
    for (i = 0; i < 8; i++) {
        HSD_SisLib_SetScale(t, i, 0.35f, 0.6f);
    }
}

void mnCreateResultAllrankCtDistText(s8 slot, Vec3* world, f32 val, s8 digits, s8 frac, s8 blank) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;
    s32 d1000, d100, d10, d1, f1, f2;

    val = val / 0.304788f;
    if (digits == 4 && val >= 10000.0f) {
        val = 9999.99f;
    }
    if (digits == 3 && val >= 1000.0f) {
        val = 999.99f;
    }
    d1000 = (s32)val / 1000;
    d100 = ((s32)val / 100) % 10;
    d10 = ((s32)val / 10) % 10;
    d1 = (s32)val % 10;
    f1 = (s32)(10.0f * val) % 10;
    f2 = (s32)(100.0f * val) % 10;
    if (d->var_result_texts[slot * 2] != NULL) {
        HSD_SisLib_Destroy(d->var_result_texts[slot * 2]);
        d->var_result_texts[slot * 2] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_result_texts[slot * 2] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += 131.0f;
    x = pos.x;
    pos.y += (-21.3f);
    x += 5.5f * (4 - digits);
    if (frac == 0) {
        x += 12.75f;
    }
    if (blank == 0) {
        if (digits >= 4) {
            if (val >= 1000.0f) {
                HSD_SisLib_AddSubtext(t, x, pos.y, "%d", d1000);
            } else {
                HSD_SisLib_AddSubtext(t, x, pos.y, "");
            }
            x += 11.0f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (digits >= 3) {
            if (val >= 100.0f) {
                HSD_SisLib_AddSubtext(t, x, pos.y, "%d", d100);
            } else {
                HSD_SisLib_AddSubtext(t, x, pos.y, "");
            }
            x += 11.0f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (digits >= 2) {
            if (val >= 10.0f) {
                HSD_SisLib_AddSubtext(t, x, pos.y, "%d", d10);
            } else {
                HSD_SisLib_AddSubtext(t, x, pos.y, "");
            }
            x += 11.0f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", d1);
        if (frac) {
            x += 7.5f;
            HSD_SisLib_AddSubtext(t, x, pos.y, ".");
            x += 7.0f;
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", f1);
            x += 11.0f;
            HSD_SisLib_AddSubtext(t, x, pos.y, "%d", f2);
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
    } else {
        if (digits >= 4) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
            x += 11.0f;
        }
        if (digits >= 3) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
            x += 11.0f;
        }
        if (digits >= 2) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
            x += 11.0f;
        }
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        if (frac) {
            x += 7.5f;
            HSD_SisLib_AddSubtext(t, x, pos.y, ".");
            x += 7.0f;
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
            x += 11.0f;
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
    }
    HSD_SisLib_AddSubtext(t, 9.0f + x, pos.y, "f");
    HSD_SisLib_AddSubtext(t, 16.0f + x, pos.y, "t");
    HSD_SisLib_SetScale(t, 0, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 1, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 2, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 3, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 4, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 5, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 6, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 7, 0.45f, 0.6f);
    HSD_SisLib_SetScale(t, 8, 0.45f, 0.6f);
}

void mnCreateResultAllrankCtPointsText(s8 slot, Vec3* world, s32 val, s8 digits, s8 blank) {
    MnSisTexts* d = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    Vec3 pos;
    HSD_Text* t;
    HSD_GObj* o;
    f32 x;

    if (d->var_result_texts[slot * 2] != NULL) {
        HSD_SisLib_Destroy(d->var_result_texts[slot * 2]);
        d->var_result_texts[slot * 2] = NULL;
    }
    t = HSD_SisLib_Create(0, d->canvas);
    d->var_result_texts[slot * 2] = t;
    initText(t, 1.0f, 10.0f, 0.0f);
    t->default_kerning = 0;
    t->text_color = color;
    o = mnGetGlobal()->camera;
    if (o != NULL) {
        lbvector_ProjectWorldToScreen(o->hsd_obj, world, &pos, 0);
    }
    pos.x += 138.0f;
    x = pos.x;
    pos.y += (-21.3f);
    x += 6.25f * (4 - digits);
    if (blank == 0) {
        if (digits >= 4) {
            if (val >= 1000) {
                HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (val % 10000) / 1000);
            } else {
                HSD_SisLib_AddSubtext(t, x, pos.y, "");
            }
            x += 11.5f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (digits >= 3) {
            if (val >= 100) {
                HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (val % 1000) / 100);
            } else {
                HSD_SisLib_AddSubtext(t, x, pos.y, "");
            }
            x += 11.5f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (digits >= 2) {
            if (val >= 10) {
                HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (val % 100) / 10);
            } else {
                HSD_SisLib_AddSubtext(t, x, pos.y, "");
            }
            x += 11.5f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", val % 10);
    } else {
        if (digits >= 4) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
            x += 11.5f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (digits >= 3) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
            x += 11.5f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (digits >= 2) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
            x += 11.5f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
    }
    x += 11.5f;
    HSD_SisLib_AddSubtext(t, x, pos.y, "P");
    x += 8.5f;
    HSD_SisLib_AddSubtext(t, x, pos.y, "t");
    x += 6.0f;
    HSD_SisLib_AddSubtext(t, x, pos.y, "s");
    x += 6.0f;
    HSD_SisLib_AddSubtext(t, x, pos.y, ".");
    HSD_SisLib_SetScale(t, 0, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 1, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 2, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 3, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 4, 0.45f, 0.6f);
    HSD_SisLib_SetScale(t, 5, 0.45f, 0.6f);
    HSD_SisLib_SetScale(t, 6, 0.45f, 0.6f);
    HSD_SisLib_SetScale(t, 7, 0.45f, 0.6f);
}

void mnCreateResultAllrankCtNumberText(s8 a, Vec3* world, s16 num, s8 digits, s8 e, s8 f) {
    MnSisTexts* s = &mnGetGlobal()->sis;
    GXColor color = {0, 0, 0, 0};
    HSD_Text* t;
    HSD_GObj* cam;
    Vec3 pos;
    f32 x;

    if (s->var_result_texts[a * 2] != NULL) {
        HSD_SisLib_Destroy(s->var_result_texts[a * 2]);
        s->var_result_texts[a * 2] = NULL;
    }
    t = HSD_SisLib_Create(0, s->canvas);
    s->var_result_texts[a * 2] = t;
    t->font_size.x = 1.0f;
    t->font_size.y = 1.0f;
    t->pos_x = 0.0f;
    t->pos_y = 0.0f;
    t->pos_z = 10.0f;
    t->default_kerning = 0;
    t->text_color = color;
    cam = mnGetGlobal()->camera;
    if (cam != NULL) {
        lbvector_ProjectWorldToScreen(cam->hsd_obj, world, &pos, 0);
    }
    pos.x += 143.0f;
    pos.y += (-21.3f);
    x = 6.0f * (f32)(4 - digits) + pos.x;
    if (!e) {
        x += 8.0f;
    }
    if (!f) {
        if (digits >= 4) {
            if (num >= 1000) {
                HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (num % 10000) / 1000);
            } else {
                HSD_SisLib_AddSubtext(t, x, pos.y, "");
            }
            x += 11.0f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (digits >= 3) {
            if (num >= 100) {
                HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (num % 1000) / 100);
            } else {
                HSD_SisLib_AddSubtext(t, x, pos.y, "");
            }
            x += 11.0f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (digits >= 2) {
            if (num >= 10) {
                HSD_SisLib_AddSubtext(t, x, pos.y, "%d", (num % 100) / 10);
            } else {
                HSD_SisLib_AddSubtext(t, x, pos.y, "");
            }
            x += 11.0f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        HSD_SisLib_AddSubtext(t, x, pos.y, "%d", num % 10);
    } else {
        if (digits >= 4) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
            x += 11.0f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (digits >= 3) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
            x += 11.0f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        if (digits >= 2) {
            HSD_SisLib_AddSubtext(t, x, pos.y, "-");
            x += 11.0f;
        } else {
            HSD_SisLib_AddSubtext(t, x, pos.y, "");
        }
        HSD_SisLib_AddSubtext(t, x, pos.y, "-");
    }
    HSD_SisLib_SetScale(t, 0, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 1, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 2, 0.35f, 0.6f);
    HSD_SisLib_SetScale(t, 3, 0.35f, 0.6f);
}

void mnCreateResultAllrankCtEnemyCountText(s8 a, Vec3* world, s16 c, s8 d, s8 f) {
    mnCreateResultAllrankCtNumberText(a, world, c, d, 0, f);
}

void mnShowSisFirstText(void) {
    HSD_Text* t = mnGetGlobal()->sis.text[0];
    if (t != NULL) {
        t->hidden = 0;
    }
}

void mnShowSisSecondText(void) {
    HSD_Text* t = mnGetGlobal()->sis.text[1];
    if (t != NULL) {
        t->hidden = 0;
    }
}

void mnShowSisThirdText(void) {
    HSD_Text* t = mnGetGlobal()->sis.text[2];
    if (t != NULL) {
        t->hidden = 0;
    }
}

void mnShowSisFifthText(void) {
    HSD_Text* t = mnGetGlobal()->sis.text[4];
    if (t != NULL) {
        t->hidden = 0;
    }
}

void mnShowSisSlotTexts(void) {
    s32 i;
    for (i = 0; i < 8; i++) {
        MnGlobal* d = mnGetGlobal();
        HSD_Text** t = d->sis.var_slot_text;
        if (t[(s8)i] != NULL) {
            t[(s8)i]->hidden = 0;
        }
    }
}

void mnHideSisFirstText(void) {
    HSD_Text* t = mnGetGlobal()->sis.text[0];
    if (t != NULL) {
        t->hidden = 1;
    }
}

void mnHideSisSecondText(void) {
    HSD_Text* t = mnGetGlobal()->sis.text[1];
    if (t != NULL) {
        t->hidden = 1;
    }
}

void mnHideSisThirdText(void) {
    HSD_Text* t = mnGetGlobal()->sis.text[2];
    if (t != NULL) {
        t->hidden = 1;
    }
}

void mnHideSisFifthText(void) {
    HSD_Text* t = mnGetGlobal()->sis.text[4];
    if (t != NULL) {
        t->hidden = 1;
    }
}

void mnHideSisSlotTexts(void) {
    s32 i;
    for (i = 0; i < 8; i++) {
        MnGlobal* d = mnGetGlobal();
        HSD_Text** t = d->sis.var_slot_text;
        if (t[(s8)i] != NULL) {
            t[(s8)i]->hidden = 1;
        }
    }
}

void mnDestroySisFirstText(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->sis.text[0] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[0]);
        d->sis.text[0] = NULL;
    }
}

void mnDestroySisSecondText(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->sis.text[1] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[1]);
        d->sis.text[1] = NULL;
    }
}

void mnDestroySisThirdText(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->sis.text[2] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[2]);
        d->sis.text[2] = NULL;
    }
}

void mnDestroySisFifthText(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->sis.text[4] != NULL) {
        HSD_SisLib_Destroy(d->sis.text[4]);
        d->sis.text[4] = NULL;
    }
}

void mnDestroySisSlotText(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    if (d->sis.var_slot_text[idx] != NULL) {
        HSD_SisLib_Destroy(d->sis.var_slot_text[idx]);
        d->sis.var_slot_text[idx] = NULL;
    }
}

void mnDestroySisWinCountText(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    if (d->sis.win_count_text[idx] != NULL) {
        HSD_SisLib_Destroy(d->sis.win_count_text[idx]);
        d->sis.win_count_text[idx] = NULL;
    }
}

void mnDestroySisResultText(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    if (d->sis.var_result_texts[idx] != NULL) {
        HSD_SisLib_Destroy(d->sis.var_result_texts[idx]);
        d->sis.var_result_texts[idx] = NULL;
    }
}
