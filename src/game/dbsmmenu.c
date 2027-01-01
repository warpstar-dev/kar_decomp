#include "types.h"
#include "sysdolphin/baselib/sislib.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/controller.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/dbmenu.h"

static u8 dbSmmenuCanvas;
HSD_Text* var_dbSmmenuHeadText;
HSD_Text* dbSmmenuText;
GXColor dbSmmenuTextColor = { 0xCA, 0xBC, 0x9F, 0xFF };

void dbCreateSmmenuCanvas(void)
{
    dbSmmenuCanvas = HSD_SisLib_CreateTextCanvas(0, 0, 0x1C, 0x13, 0, 0x12, 1, 0);
}

/* dbSmmenuScroll (0x10 bytes; dbCreateSmmenuText starts y at 240.0f) */
typedef struct Scroll {
    f32 x0;
    f32 y;
    f32 pad[2];
} Scroll;

Scroll dbSmmenuScroll;

void dbScrollSmmenuText(HSD_GObj* gobj) {
    HSD_PadStatus* in = HSD_PadMasterStatus;
    HSD_Text* text = dbSmmenuText;
    u32 held = in->repeat;
    f32 y;

    if (held & 8) {
        dbSmmenuScroll.y += 19.2f;
    } else if (held & 4) {
        dbSmmenuScroll.y -= 19.2f;
    } else if (held & 0x800) {
        dbSmmenuScroll.y += 240.0f;
    } else if (held & 0x400) {
        dbSmmenuScroll.y -= 240.0f;
    }

    y = 19.2f * HSD_SisLib_CountNewlines(text, 2);
    y = 400.0f - y;
    if (dbSmmenuScroll.y >= 240.0f) {
        dbSmmenuScroll.y = 240.0f;
    } else if (dbSmmenuScroll.y <= y) {
        dbSmmenuScroll.y = y;
    }
    {
        f32 t = dbSmmenuScroll.y;
        text->pos_x = 40.0f;
        text->pos_y = t;
        text->pos_z = 10.0f;
    }
}

void dbCreateSmmenuText(void)
{
    HSD_Text* c;
    HSD_Text* c2;

    c = HSD_SisLib_Create(0, dbSmmenuCanvas);
    var_dbSmmenuHeadText = c;
    c->font_size.x = 1.0f;
    c->font_size.y = 1.0f;
    c->pos_x = 0.0f;
    c->pos_y = 0.0f;
    c->pos_z = 10.0f;
    c->default_kerning = 1;
    c->text_color = dbSmmenuTextColor;
    c2 = HSD_SisLib_CreateGObj(0, dbSmmenuCanvas, 40.0f, 240.0f,
                     10.0f, 540.0f, 480.0f);
    dbSmmenuText = c2;
    dbSmmenuScroll.y = 240.0f;
    c2->font_size.x = 1.0f;
    c2->font_size.y = 1.0f;
    HSD_GObj_SetupProc(c2->entity, dbScrollSmmenuText, 0);
    HSD_SisLib_LoadSisFile(0, "SisSmmenu.dat", "SIS_SmmenuData");
    HSD_SisLib_SetSisText(c2, 2);
}

/* the two texts dbCreateSmmenuText creates */

void dbDestroySmmenuText(void)
{
    if (var_dbSmmenuHeadText != NULL) {
        HSD_SisLib_Destroy(var_dbSmmenuHeadText);
        var_dbSmmenuHeadText = NULL;
    }
    if (dbSmmenuText != NULL) {
        HSD_SisLib_Destroy(dbSmmenuText);
        dbSmmenuText = NULL;
    }
}

