#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/sislib.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnbestrapsicon.h"

s8 mnBestrapAirRideSnameTable[12] = { 2, 3, 4, 5, 6, 7, 8, 9, 10 };
s8 mnBestrapCitySnameTable[24] = { 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d,
                            0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29 };
s8 mnBestrapTopRideSnameTable[8] = { 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0 };

void mnLoadSisBestrapData(void) {
    HSD_SisLib_LoadSisFile(0, "SisBestrap.dat", "SIS_BestrapData");
}

void mnCreateSisBestrapCanvas(void) {
    MnGlobal* d = mnGetGlobal();
    d->bestrap.canvas = HSD_SisLib_CreateTextCanvas(0, 0, 0x29, 0x11, 0, 3, 0, 5);
}

void fn_mnSisBestrapNoop(void)
{
}

void mnDestroyAllSisBestrapTextHandles(void)
{
    mnBestrapSnameDestroy();
    mnDestroyRecordValueTextHandles();
}

void mnBestrapSnameDisp(u8 line, s8 sboard_kind, s8 stage_kind) {
    Vec3 v;
    f32 x;
    f32 y;
    MnBestrapTexts* base;
    HSD_Text* p;
    s32 idx;
    s16 yoff;
    u16 w;

    base = &mnGetGlobal()->bestrap;
    yoff = -9;
    switch (sboard_kind) {
    case 0:
        if (stage_kind > 8) {
            OSReport("mnBestrapSnameDisp(): stage kind %d is over!\n", stage_kind);
            return;
        }
        w = 0x62;
        idx = mnBestrapAirRideSnameTable[stage_kind];
        yoff = -0xe;
        break;
    case 1:
        if (stage_kind > 6) {
            OSReport("mnBestrapSnameDisp(): stage kind %d is over!\n", stage_kind);
            return;
        }
        w = 0x62;
        idx = mnBestrapTopRideSnameTable[stage_kind];
        break;
    case 2:
        if (stage_kind > 0x17) {
            OSReport("mnBestrapSnameDisp(): stage kind %d is over!\n", stage_kind);
            return;
        }
        w = 0x14a;
        idx = mnBestrapCitySnameTable[stage_kind];
        break;
    }
    if (line > 9) {
        OSReport("mnBestrapSnameDisp(): line %d is over!\n", line);
        return;
    }
    mnBestrapPosGetPos(line, 2, &v);
    if (base->stage_name[line] != NULL) {
        HSD_SisLib_Destroy(base->stage_name[line]);
        base->stage_name[line] = NULL;
    }
    x = -137.0f + (10.557376861572266f * v.x + 320.0f);
    y = (-9.93185043334961f * v.y + 240.0f) + (f32)yoff;
    p = HSD_SisLib_CreateGObj(0, base->canvas, x, y, 10.0f, (f32)w, 40.0f);
    p->depth_compare = 0;
    p->font_size.x = 1.0f;
    p->font_size.y = 1.0f;
    base->stage_name[line] = p;
    HSD_SisLib_SetSisText(base->stage_name[line], idx);
}

void mnBestrapSnameDestroy(void) {
    s32 i;
    MnGlobal* w = mnGetGlobal();
    MnBestrapTexts* s = &w->bestrap;
    for (i = 0; i < 9; i++) {
        if (s->stage_name[i] != NULL) {
            HSD_SisLib_Destroy(s->stage_name[i]);
            s->stage_name[i] = NULL;
        }
    }
}

static inline void textSetPos(HSD_Text* o, f32 pos_x, f32 pos_y, f32 pos_z)
{
    o->pos_x = pos_x;
    o->pos_y = pos_y;
    o->pos_z = pos_z;
}

void mnCreateRecordValueTextForLineSide(u8 line, u8 side, s8 kind, s32 value, f32 f) {
    MnBestrapTexts* s = &mnGetGlobal()->bestrap;
    Vec3 pos;
    HSD_Text* o;
    f32 sx, sy;
    s32 i;

    mnBestrapPosGetPos(line, side, &pos);
    i = (side & 1) ? line + 9 : line;
    if (s->record[i] != NULL) {
        HSD_SisLib_Destroy(s->record[i]);
        s->record[i] = NULL;
    }
    o = HSD_SisLib_Create(0, s->canvas);
    textSetPos(o, 37.0f + (10.557376861572266f * pos.x + 320.0f), -20.0f + (-9.93185043334961f * pos.y + 240.0f), 10.0f);
    o->box_size_x = 90.0f;
    o->box_size_y = 40.0f;
    o->default_kerning = 0;
    s->record[i] = o;
    if (kind != 1 && kind != 2 && kind != 3) {
        mnFormatRecordValueTextIntegerOrTime(s->record[i], kind, value);
    } else mnFormatRecordValueTextFeet(s->record[i], kind, f);
}

void mnFormatRecordValueTextIntegerOrTime(HSD_Text* t, s8 kind, s32 v) {
    s32 d3;
    s32 d0;
    s32 d1;
    s32 e1;
    s32 e2;
    s32 d2;
    f32 x;
    s32 e3;
    s32 n = 0;
    s32 j;
    s32 k;
    s32 l;
    s32 i;
    s32 e0;

    switch (kind) {
    case 0:
        if (v == 0) {
            d2 = 99;
            d1 = 99;
            d0 = 99;
        } else {
            d0 = v / 3600;
            d1 = (v / 60) % 60;
            d2 = (s32)((99.0f * (f32)(v % 60)) / 59.0f);
        }
        HSD_SisLib_AddSubtext(t, 0.0f, 0.0f, "%d", d0 / 10);
        HSD_SisLib_AddSubtext(t, 13.5f, 0.0f, "%d", d0 % 10);
        HSD_SisLib_AddSubtext(t, 23.0f, 0.0f, "\201\106");
        HSD_SisLib_AddSubtext(t, 32.0f, 0.0f, "%d", d1 / 10);
        HSD_SisLib_AddSubtext(t, 45.5f, 0.0f, "%d", d1 % 10);
        HSD_SisLib_AddSubtext(t, 55.0f, 0.0f, "\201\106");
        HSD_SisLib_AddSubtext(t, 64.0f, 0.0f, "%d", d2 / 10);
        HSD_SisLib_AddSubtext(t, 77.5f, 0.0f, "%d", d2 % 10);
        HSD_SisLib_SetScale(t, 0, 0.4f, 0.55f);
        HSD_SisLib_SetScale(t, 1, 0.4f, 0.55f);
        HSD_SisLib_SetScale(t, 2, 0.4f, 0.55f);
        HSD_SisLib_SetScale(t, 3, 0.4f, 0.55f);
        HSD_SisLib_SetScale(t, 4, 0.4f, 0.55f);
        HSD_SisLib_SetScale(t, 5, 0.4f, 0.55f);
        HSD_SisLib_SetScale(t, 6, 0.4f, 0.55f);
        HSD_SisLib_SetScale(t, 7, 0.4f, 0.55f);
        HSD_SisLib_SetScale(t, 8, 0.4f, 0.55f);
        HSD_SisLib_SetScale(t, 9, 0.4f, 0.55f);
        break;
    case 4:
    case 5:
        if (v >= 10000) {
            e3 = 9;
            e2 = 9;
            e1 = 9;
            e0 = 9;
        } else {
            e0 = v / 1000;
            e1 = (v / 100) % 10;
            e2 = (v / 10) % 10;
            e3 = v % 10;
        }
        x = 10.0f;
        x -= 15.0f;
        if (v >= 1000) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", e0);
            n = 1;
        }
        x += 15.0f;
        if (v >= 100) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", e1);
            n++;
        }
        x += 15.0f;
        if (v >= 10) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", e2);
            n++;
        }
        x += 15.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", e3);
        x += 15.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "P");
        x += 10.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "t");
        x += 8.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "s");
        x += 7.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, ".");
        for (i = 0; i < n + 1; i++) {
            HSD_SisLib_SetScale(t, i, 0.45f, 0.6f);
        }
        for (; i < n + 5; i++) {
            HSD_SisLib_SetScale(t, i, 0.5f, 0.6f);
        }
        break;
    case 6:
        if (v >= 1000) {
            d0 = d1 = d2 = 9;
        } else {
            d0 = v / 100;
            d1 = (v / 10) % 10;
            d2 = v % 10;
        }
        x = 10.0f;
        x += 30.0f;
        if (v >= 100) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d0);
            n = 1;
        }
        x += 15.0f;
        if (v >= 10) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d1);
            n++;
        }
        x += 15.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d2);
        for (j = 0; j < n + 1; j++) {
            HSD_SisLib_SetScale(t, j, 0.45f, 0.6f);
        }
        break;
    case 7:
        if (v >= 1000) {
            d0 = d1 = d2 = 9;
        } else {
            d0 = v / 100;
            d1 = (v / 10) % 10;
            d2 = v % 10;
        }
        x = 10.0f;
        x += 15.0f;
        if (v >= 100) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d0);
            n = 1;
        }
        x += 15.0f;
        if (v >= 10) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d1);
            n++;
        }
        x += 15.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d2);
        x += 18.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "\214\302");
        for (k = 0; k < n + 1; k++) {
            HSD_SisLib_SetScale(t, k, 0.45f, 0.6f);
        }
        HSD_SisLib_SetScale(t, k, 0.5f, 0.5f);
        break;
    case 8:
        if (v >= 1000) {
            d0 = d1 = d2 = 9;
        } else {
            d0 = v / 100;
            d1 = (v / 10) % 10;
            d2 = v % 10;
        }
        x = 10.0f;
        x += 15.0f;
        if (v >= 100) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d0);
            n = 1;
        }
        x += 15.0f;
        if (v >= 10) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d1);
            n++;
        }
        x += 15.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d2);
        x += 18.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "\226\207");
        for (l = 0; l < n + 1; l++) {
            HSD_SisLib_SetScale(t, l, 0.45f, 0.6f);
        }
        HSD_SisLib_SetScale(t, l, 0.5f, 0.5f);
        break;
    default:
        HSD_SisLib_AddSubtext(t, 0.0f, 0.0f, "\201\110");
        break;
    }
}

void mnFormatRecordValueTextFeet(HSD_Text* t, s8 kind, f32 f) {
    s32 d1;
    s32 d0;
    s32 d2;
    s32 n = 0;
    s32 d3;
    f32 s2;
    s32 d4;
    s32 d5;
    f32 s;
    f32 y;
    f32 x;
    s32 j;
    s32 i;

    switch (kind) {
    case 1:
    case 2:
        s = f / 0.304788f;
        if (s >= 10000.0f) {
            d5 = 9;
            d4 = 9;
            d3 = 9;
            d2 = 9;
            d1 = 9;
            d0 = 9;
        } else {
            d0 = (s32)s / 1000;
            d1 = ((s32)s / 100) % 10;
            d2 = ((s32)s / 10) % 10;
            d3 = (s32)s % 10;
            d4 = (s32)(10.0f * s) % 10;
            d5 = (s32)(100.0f * s) % 10;
        }
        x = 0.0f;
        if (s >= 1000.0f) {
            HSD_SisLib_AddSubtext(t, x, x, "%d", d0);
            n = 1;
        }
        x += 12.0f;
        if (s >= 100.0f) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d1);
            n++;
        }
        x += 12.0f;
        if (s >= 10.0f) {
            HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d2);
            n++;
        }
        x += 12.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d3);
        x += 7.5f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, ".");
        x += 6.5f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d4);
        x += 12.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "%d", d5);
        x += 10.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "f");
        x += 8.0f;
        HSD_SisLib_AddSubtext(t, x, 0.0f, "t");
        for (i = 0; i < n + 4; i++) {
            HSD_SisLib_SetScale(t, i, 0.4f, 0.6f);
        }
        HSD_SisLib_SetScale(t, i, 0.5f, 0.6f);
        HSD_SisLib_SetScale(t, i + 1, 0.5f, 0.6f);
        break;
    case 3:
        s2 = f / 0.304788f;
        if (s2 >= 10000.0f) {
            d0 = d1 = d2 = d3 = 9;
        } else {
            d0 = (s32)s2 / 1000;
            d1 = ((s32)s2 / 100) % 10;
            d2 = ((s32)s2 / 10) % 10;
            d3 = (s32)s2 % 10;
        }
        y = 10.0f;
        if (s2 >= 1000.0f) {
            HSD_SisLib_AddSubtext(t, y, 0.0f, "%d", d0);
            n = 1;
        }
        y += 15.0f;
        if (s2 >= 100.0f) {
            HSD_SisLib_AddSubtext(t, y, 0.0f, "%d", d1);
            n++;
        }
        y += 15.0f;
        if (s2 >= 10.0f) {
            HSD_SisLib_AddSubtext(t, y, 0.0f, "%d", d2);
            n++;
        }
        y += 15.0f;
        HSD_SisLib_AddSubtext(t, y, 0.0f, "%d", d3);
        y += 14.0f;
        HSD_SisLib_AddSubtext(t, y, 0.0f, "f");
        y += 8.0f;
        HSD_SisLib_AddSubtext(t, y, 0.0f, "t");
        for (j = 0; j < n + 1; j++) {
            HSD_SisLib_SetScale(t, j, 0.45f, 0.6f);
        }
        HSD_SisLib_SetScale(t, j, 0.5f, 0.6f);
        HSD_SisLib_SetScale(t, j + 1, 0.5f, 0.6f);
        break;
    }
}

void mnDestroyRecordValueTextHandles(void) {
    s32 i;
    MnGlobal* w = mnGetGlobal();
    MnBestrapTexts* s = &w->bestrap;
    for (i = 0; i < 18; i++) {
        if (s->record[i] != NULL) {
            HSD_SisLib_Destroy(s->record[i]);
            s->record[i] = NULL;
        }
    }
}
