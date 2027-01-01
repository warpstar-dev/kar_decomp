#include "types.h"
#include "game/a2d_topride.h"
#include "dolphin/os/OSError.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_constantcurve.h"

ItemInfo TopRideItem_DataBase = {
    { /* hammer */
        10.0f, 5.0f, 20.0f, 5.0f, 2.0f, 2.0f, 500.0f, 400.0f,
        800.0f, 300.0f, 600.0f, 1.0f, 0.96f, 150.0f, 6.5f, 500.0f,
        90.0f, 90.0f, 1.0f, 5.0f, 11.0f
    },
    { /* debron */
        45.0f, 3.0f, 25.0f, 45.0f, 2.0f, 2.0f, 500.0f, 400.0f,
        800.0f, 300.0f, 600.0f, 1.12f, 70.0f, 40.0f, 100.0f, 70.0f,
        6.0f, 1.995f, 0.5f
    },
    { /* speedUp */
        50.0f, 1.0f, 40.0f, 90.0f, 3.0f, 4.0f, 500.0f, 320.0f,
        800.0f, 250.0f, 460.0f, 1.9f
    },
    { /* speedDown */
        0.0f, 80.0f, 1.0f, 10.0f, 3.0f, 3.0f, 500.0f, 400.0f,
        200.0f, 600.0f, 400.0f, 0.35f, 2.0f, 40.0f
    },
    { /* footbas */
        10.0f, 10.0f, 20.0f, 5.0f, 2.0f, 1.0f, 500.0f, 400.0f,
        800.0f, 300.0f, 600.0f, 3.0f, 8.0f, 60.0f, 99.0f, 2.0f,
        70.0f, 30.0f, 90.0f, 40.0f, 5.0f, 2.0f
    },
    { /* chargeUp */
        10.0f, 5.0f, 15.0f, 35.0f, 1.0f, 1.0f, 500.0f, 320.0f,
        800.0f, 220.0f, 500.0f, 10.0f, 1.42f, 15.0f
    },
    { /* candy */
        10.0f, 10.0f, 5.0f, 5.0f, 2.0f, 2.0f, 500.0f, 300.0f,
        650.0f, 200.0f, 480.0f, 1.1f, 2.25f, 130.0f, 20.0f, 3.0f,
        4.0f
    },
    { /* gikonoko */
        40.0f, 5.0f, 30.0f, 10.0f, 2.0f, 2.0f, 500.0f, 400.0f,
        800.0f, 300.0f, 600.0f, 1.0f, 2.0f, 7.0f, 10.0f, 10.0f,
        250.0f, 90.0f, 90.0f, 30.0f, 50.0f, 50.0f, 40.0f, 0.0f,
        6.0f, 5.0f, 2.0f, 6.0f, 5.0f
    },
    { /* drill */
        60.0f, 1.0f, 30.0f, 20.0f, 2.0f, 2.0f, 510.0f, 430.0f,
        850.0f, 330.0f, 650.0f, 10.0f, 1.6f, 3.6f, 7.0f, 490.0f,
        0.0f, 0.0f, 48.0f, 0.0f, 0.0f, 50.0f, 0.0f, 0.0f,
        150.0f, 0.0f, 0.0f, 4.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f
    },
    { /* coolen */
        15.0f, 1.0f, 10.0f, 10.0f, 1.0f, 1.0f, 500.0f, 400.0f,
        800.0f, 300.0f, 600.0f, 170.0f, 170.0f, 170.0f, 170.0f, 1.0f,
        7.0f
    },
    { /* missile */
        40.0f, 1.0f, 30.0f, 50.0f, 3.0f, 4.0f, 500.0f, 108.0f,
        300.0f, 1.2f, 4.5f, 30.0f, 460.0f, 50.0f, 50.0f, 3.0f,
        2.0f, 5.0f, 120.0f, 2.0f, 100.0f
    },
    { /* fire */
        5.0f, 5.0f, 20.0f, 30.0f, 1.0f, 3.0f, 500.0f, 30.0f,
        300.0f, 3.0f, 1.0f, 0.75f, 600.0f, 50.0f, 5.0f, 5.0f,
        60.0f
    },
    { /* kusdama */
        3.0f, 3.0f, 3.0f, 3.0f, 0.0f, 1.0f, 500.0f, 11.0f,
        240.0f, 120.0f, 22.0f, 240.0f, 120.0f, 43.0f, 240.0f, 120.0f,
        37.0f, 250.0f, 120.0f, 32.0f, 260.0f, 120.0f, 35.0f, 260.0f,
        120.0f, 36.0f, 240.0f, 100.0f, 28.0f
    },
    { /* bomb */
        20.01f, 10.1f, 40.010002f, 30.01f, 3.0f, 3.0f, 500.0f, 6.0f,
        2.0f, 4.0f, 148.0f, 180.0f, 35.0f, 133.0f, 1.0f, 6.0f,
        460.0f, 45.0f, 60.0f, 4.0f, 1.0f, 6.0f
    },
    { /* fumdon */
        5.0f, 5.0f, 10.0f, 20.0f, 2.0f, 2.0f, 500.0f, 2400.0f,
        2.0f, 4.0f, 20.0f, 400.0f, 60.0f, 65.0f, 4.0f, 1.0f,
        5.0f
    },
    { /* lantern */
        0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 400.0f, 900.0f,
        48.0f
    },
    { /* mike */
        5.0f, 1.0f, 5.0f, 10.0f, 1.0f, 1.0f, 500.0f, 10.0f,
        50.0f, 0.3f, 40.0f, 180.0f, 130.0f, 240.0f, 180.0f
    },
    { /* clacco */
        2.0f, 0.0f, 2.0f, 8.0f, 0.0f, 1.0f, 480.0f, 30.0f,
        200.0f, 120.0f, 0.12f, 0.09f, 15.0f, 0.0f, 10.0f, 20.0f,
        50.0f, 3.0f
    },
    { /* dareyanen */
        0.0f, 5.0f, 0.0f, 0.0f, 0.0f, 1.0f, 500.0f, 900.0f,
        60.0f, 255.0f, 100.0f, 220.0f, 19.0f, 10.0f
    },
    { /* smoke */
        12.0f, 2.0f, 1.0f, 2.0f, 1.0f, 1.0f, 500.0f, 32.0f,
        3.0f, 50.0f, 0.1f, 120.0f, 160.0f, 3.5f, 120.0f, 8.0f
    },
    { /* piyorin */
        0.0f, 2.0f, 1.0f, 2.0f, 0.0f, 1.0f, 500.0f, 330.0f,
        60.0f
    },
    { /* ushiroyurerun */
        0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 100.0f, 100.0f
    },
    { /* common */
        -100.0f, 0.0f, -12.0f, 1.0f, 15.0f, 0.01f, 25.5f, 0.06f,
        58.0f, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, -30.0f, 0.07f,
        51.0f, 0.69f, 94.0f, 0.0f, 100.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        -100.0f, 0.0f, 20.0f, 0.59f, 35.0f, 0.24f, 52.0f, 0.0f,
        100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, 30.0f, 0.95f,
        64.0f, 0.120001f, 84.0f, 0.0f, 100.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        20.0f, 3.0f, 7.0f, 15.0f, 0.0f, 0.0f, 13.162098f, 0.05f,
        1.0f, 0.010184f, 1.0f, 1.0f, 0.0f, 0.525f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.2288f, 1.105f, 1.065f, 1.1f, 1.035f, 1.105f,
        1.11f, 0.35f, 0.6f, 1.0f, 1.0f, 1.2f, 1.8f, 0.0f,
        1.0f, 1.40584f, 1.0f, 2.4f, 1.304003f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 70.0f, 0.982f,
        0.952f, 0.82f, 6417.0f, 711.0f, 210.0f, 5683.0f, 2001.0f, 550.0f,
        8448.0f
    }
};

ItemInfo* TopRideItem_GetDataBase(void)
{
    return &TopRideItem_DataBase;
}

void* TopRideItem_GetDataByIndex(s32 idx) {
    void* p;
    switch (idx) {
    case TOPRIDE_ITEM_HAMMER: p = &TopRideItem_DataBase.hammer; break;
    case TOPRIDE_ITEM_DEBRON: p = &TopRideItem_DataBase.debron; break;
    case TOPRIDE_ITEM_SPEEDUP: p = &TopRideItem_DataBase.speedUp; break;
    case TOPRIDE_ITEM_SPEEDDOWN: p = &TopRideItem_DataBase.speedDown; break;
    case TOPRIDE_ITEM_FOOTBAS: p = &TopRideItem_DataBase.footbas; break;
    case TOPRIDE_ITEM_CHARGEUP: p = &TopRideItem_DataBase.chargeUp; break;
    case TOPRIDE_ITEM_CANDY: p = &TopRideItem_DataBase.candy; break;
    case TOPRIDE_ITEM_GIKONOKO: p = &TopRideItem_DataBase.gikonoko; break;
    case TOPRIDE_ITEM_DRILL: p = &TopRideItem_DataBase.drill; break;
    case TOPRIDE_ITEM_COOLEN: p = &TopRideItem_DataBase.coolen; break;
    case TOPRIDE_ITEM_MISSILE: p = &TopRideItem_DataBase.missile; break;
    case TOPRIDE_ITEM_FIRE: p = &TopRideItem_DataBase.fire; break;
    case TOPRIDE_ITEM_KUSDAMA: p = &TopRideItem_DataBase.kusdama; break;
    case TOPRIDE_ITEM_BOMB: p = &TopRideItem_DataBase.bomb; break;
    case TOPRIDE_ITEM_FUMDON: p = &TopRideItem_DataBase.fumdon; break;
    case TOPRIDE_ITEM_LANTERN: p = &TopRideItem_DataBase.lantern; break;
    case TOPRIDE_ITEM_MIKE: p = &TopRideItem_DataBase.mike; break;
    case TOPRIDE_ITEM_CLACCO: p = &TopRideItem_DataBase.clacco; break;
    case TOPRIDE_ITEM_DAREYANEN: p = &TopRideItem_DataBase.dareyanen; break;
    case TOPRIDE_ITEM_SMOKE: p = &TopRideItem_DataBase.smoke; break;
    case TOPRIDE_ITEM_PIYORIN: p = &TopRideItem_DataBase.piyorin; break;
    case TOPRIDE_ITEM_USHIROYURERUN: p = &TopRideItem_DataBase.ushiroyurerun; break;
    }
    return p;
}

/* The dumpers print ItemInfo as C source.  The helpers are plain static functions: they are compiled where they
 * are defined (their literals open the .data / .sdata pools, ahead of the first dumper's own), inlined into every
 * caller and their out-of-line copies stripped by the linker. */
static inline void indent(u32 n)
{
    u32 i;
    for (i = 0; i < n; i++) OSReport("    ");
}

static void printF(char* name, f32 v, u32 n)
{
    indent(n);
    OSReport("/// %s\n", name);
    indent(n);
    OSReport("%ff,\n", v);
}

static void printRow(char* name, f32* v, u32 cnt, u32 n)
{
    u32 i;
    indent(n);
    OSReport("/// %s\n", name);
    indent(n);
    OSReport("{ ");
    for (i = 0; i < cnt; i++) OSReport("%ff, ", v[i]);
    OSReport("},\n");
}

static void printHead(ItemInfoHead* p, u32 n)
{
    indent(n);
    OSReport("{\n");
    indent(n + 1);
    OSReport("/// \224\255\220\266\212m\227\246\n");
    indent(n + 1);
    OSReport("{ %ff, %ff, %ff, %ff },\n", p->scale[0], p->scale[1], p->scale[2], p->scale[3]);
    printF("\203N\203X\203_\203}\227p\212m\227\246", p->scale[4], n + 1);
    printF("\215\305\221\345\223\257\216\236\217o\214\273\220\224", p->scale[5], n + 1);
    printF("\203A\203C\203e\203\200\216\365\226\275[f]", p->life, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoHammer_Print(ItemInfoHammer* p, u32 n) {
    indent(n);
    OSReport("/// \203n\203\223\203}\201[\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printRow("\227L\214\370\216\236\212\324[f]", p->time, 4, n + 1);
    printF("\203n\203\223\203}\201[\211\361\223]\202\265\202\342\202\267\202\263", p->spinEase, n + 1);
    printF("\203n\203\223\203}\201[\214\270\221\254\223x", p->spinDecel, n + 1);
    printF("\203n\203\223\203}\201[\215\305\215\202\221\254\223x[rpm]", p->spinMaxSpeed, n + 1);
    printF("\215U\214\202\213\205\224\274\214a[m]", p->hitRadius, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\221\254\223x[km/h]", p->knockSpeed, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\212p\223x[deg]", p->knockAngle, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\215d\222\274[f]", p->knockStun, n + 1);
    printF("\202\342\202\347\202\352\211\241\211\361\223]\220\224", p->hitSpinYaw, n + 1);
    printF("\202\342\202\347\202\352\217c\211\361\223]\220\224", p->hitSpinPitch, n + 1);
    printF("\203q\203b\203g\203X\203g\203b\203v[f]", p->hitStop, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoDebron_Print(ItemInfoDebron* p, u32 n) {
    indent(n);
    OSReport("/// \203f\203u\203\215\203\223\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printRow("\227L\214\370\216\236\212\324[f]", p->time, 4, n + 1);
    printF("\211\301\221\254\223x\217C\220\263", p->accelScale, n + 1);
    printRow("\221\253\216~\202\337\216\236\212\324[f]", p->holdTime, 4, n + 1);
    printF("\203q\203b\203g\203X\203g\203b\203v[f]", p->hitStop, n + 1);
    printF("\214\251\202\275\226\332\203X\203P\201[\203\213\222l", p->viewScale, n + 1);
    printF("\203X\203^\201[\214X\202\253\217C\220\263\222l", p->starTiltScale, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoSpeedUp_Print(ItemInfoSpeedUp* p, u32 n)
{
    indent(n);
    OSReport("/// \203X\203s\201[\203h\203A\203b\203v\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printRow("\227L\214\370\216\236\212\324[f]", p->time, 4, n + 1);
    printF("\211\301\221\254\223x\217C\220\263", p->accelScale, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoSpeedDown_Print(ItemInfoSpeedDown* p, u32 n) {
    indent(n);
    OSReport("/// \203X\203s\201[\203h\203_\203E\203\223\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printRow("\227L\214\370\216\236\212\324[f]", p->time, 4, n + 1);
    printF("\211\301\221\254\223x\217C\220\263", p->accelScale, n + 1);
    printF("\202\310\202\267\202\350\202\302\202\257\224\274\214a[m]", p->passRadius, n + 1);
    printF("\202\310\202\267\202\350\202\302\202\257\210\332\223\256\216\236\212\324[f]", p->passTireTime, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoFootbas_Print(ItemInfoFootbas* p, u32 n)
{
    f32 t;
    indent(n);
    OSReport("/// \203t\203b\203g\203o\203X\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);

    t = p->time[0];
    printRow("\227L\214\370\216\236\212\324[f]", p->time, 4, n + 1);
    printF("\224\274\214a\217C\220\263\222l", p->radiusScale, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\227\315\217C\220\263\222l", p->knockScale, n + 1);
    printF("\203X\203s\203\223\225K\227v\203`\203\203\201[\203W[%]", p->spinCharge, n + 1);
    printF("\203X\203s\203\223\216\236\212\324[f]", p->spinTime, n + 1);
    printF("\226\263\223G\212J\216n\216\236\212\324[f]", p->invincibleStart, n + 1);
    printF("\226\263\223G\216\236\212\324[f]", p->invincibleTime, n + 1);
    printF("\211\361\223]\220\224", p->spinCount, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\221\254\223x[km/h]", p->knockSpeed, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\215d\222\274[f]", p->knockStun, n + 1);
    printF("\202\342\202\347\202\352\211\361\223]\220\224", p->hitSpin, n + 1);
    printF("\203q\203b\203g\203X\203g\203b\203v[f]", p->hitStop, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoChargeUp_Print(ItemInfoChargeUp* p, u32 n)
{
    indent(n);
    OSReport("/// \203`\203\203\201[\203W\203A\203b\203v\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printRow("\227L\214\370\216\236\212\324[f]", p->time, 4, n + 1);
    printF("\203`\203\203\201[\203W\221\254\223x\214W\220\224", p->chargeSpeedScale, n + 1);
    printF("\203_\203b\203V\203\205\222\307\211\301\211\301\221\254\223x\217C\220\263", p->dashAccelScale, n + 1);
    printF("\203`\203\203\201[\203W\203_\203b\203V\203\205\216\236\212\324[f]", p->chargeDashTime, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoCandy_Print(ItemInfoCandy* p, u32 n)
{
    indent(n);
    OSReport("/// \203L\203\203\203\223\203f\203B\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printRow("\227L\214\370\216\236\212\324[f]", p->time, 4, n + 1);
    printF("\211\301\221\254\223x\217C\220\263", p->accelScale, n + 1);
    printF("\215U\214\202\224\273\222\350\224\274\214a[m]", p->hitRadius, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\221\254\223x[km/h]", p->knockSpeed, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\215d\222\274[f]", p->knockStun, n + 1);
    printF("\202\342\202\347\202\352\211\361\223]\220\224", p->hitSpin, n + 1);
    printF("\203q\203b\203g\203X\203g\203b\203v[f]", p->hitStop, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoGikonoko_Print(ItemInfoGikonoko* p, u32 n)
{
    indent(n);
    OSReport("/// \203M\203R\203m\203R\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printRow("\227L\214\370\216\236\212\324[f]", p->time, 4, n + 1);
    printF("\217\325\223\313\224\273\222\350\211~\222\214\224\274\214a[m]", p->cylRadius, n + 1);
    printF("\217\325\223\313\224\273\222\350\211~\222\214\222\267\202\263[m]", p->cylLength, n + 1);
    printF("\203q\203b\203g\203X\203g\203b\203v[f]", p->hitStop, n + 1);
    printRow("\220\201\202\253\224\362\202\316\202\265\221\254\223x[km/h]", p->knockSpeed, 3, n + 1);
    printRow("\220\201\202\253\224\362\202\316\202\265\212p\223x[deg]", p->knockAngle, 3, n + 1);
    printRow("\220\201\202\253\224\362\202\316\202\265\215d\222\274[f]", p->knockStun, 3, n + 1);
    printRow("\202\342\202\347\202\352\211\241\211\361\223]\220\224", p->hitSpinYaw, 3, n + 1);
    printRow("\202\342\202\347\202\352\217c\211\361\223]\220\224", p->hitSpinPitch, 3, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoDrill_Print(ItemInfoDrill* p, u32 n) {
    indent(n);
    OSReport("/// \203h\203\212\203\213\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printRow("\227L\214\370\216\236\212\324[f]", p->time, 4, n + 1);
    printF("\203q\203b\203g\216\236\202\314\227L\214\370\216\236\212\324\214\270\217\255[f]", p->hitTimeLoss, n + 1);
    printF("\217\325\223\313\224\273\222\350\211~\222\214\224\274\214a[m]", p->cylRadius, n + 1);
    printF("\217\325\223\313\224\273\222\350\211~\222\214\222\267\202\263[m]", p->cylLength, n + 1);
    printF("\203q\203b\203g\203X\203g\203b\203v[f]", p->hitStop, n + 1);
    printRow("\220\201\202\253\224\362\202\316\202\265\221\254\223x[km/h]", p->knockSpeed, 3, n + 1);
    printRow("\220\201\202\253\224\362\202\316\202\265\212p\223x[deg]", p->knockAngle, 3, n + 1);
    printRow("\220\201\202\253\224\362\202\316\202\265\215d\222\274[f]", p->knockStun, 3, n + 1);
    printRow("\220\201\202\253\224\362\202\316\202\265\212p\223x\202\324\202\352[deg]", p->knockAngleJitter, 3, n + 1);
    printRow("\202\342\202\347\202\352\211\241\211\361\223]\220\224", p->hitSpinYaw, 3, n + 1);
    printRow("\202\342\202\347\202\352\217c\211\361\223]\220\224", p->hitSpinPitch, 3, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoCoolen_Print(ItemInfoCoolen* p, u32 n)
{
    indent(n);
    OSReport("/// \203R\203I\203\213\203\223\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printRow("\227L\214\370\216\236\212\324[f]", p->time, 4, n + 1);
    printRow("\215d\222\274[f]", p->stunTime, 4, n + 1);
    printF("\217\325\223\313\224\273\222\350\211~\222\214\224\274\214a[m]", p->cylRadius, n + 1);
    printF("\217\325\223\313\224\273\222\350\211~\222\214\222\267\202\263[m]", p->cylLength, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoMissile_Print(ItemInfoMissile* p, u32 n)
{
    indent(n);
    OSReport("/// \203~\203T\203C\203\213\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\203~\203T\203C\203\213\221\254\223x[km/h]", p->speed, n + 1);
    printF("\220\371\211\361\220\253\224\\[deg/s]", p->turnRate, n + 1);
    printF("\203~\203T\203C\203\213\224\274\214a[m]", p->radius, n + 1);
    printF("\224\232\224\255\224\274\214a[m]", p->blastRadius, n + 1);
    printF("\224\255\216\313\216\236\224\273\222\350\202\310\202\265\216\236\212\324[f]", p->noHitTime, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\221\254\223x[km/h]", p->knockSpeed, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\212p\223x[deg]", p->knockAngle, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\215d\222\274[f]", p->knockStun, n + 1);
    printF("\202\342\202\347\202\352\211\241\211\361\223]\220\224", p->hitSpinYaw, n + 1);
    printF("\202\342\202\347\202\352\217c\211\361\223]\220\224", p->hitSpinPitch, n + 1);
    printF("\224\232\224\255\224\273\222\350\216\236\212\324[f]", p->blastTime, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\212p\223x\202\324\202\352[deg]", p->knockAngleJitter, n + 1);
    printF("\222\307\224\366\216\374\211\361\220\224", p->homingLaps, n + 1);
    printF("\224\232\224\255\216\236\214\270\221\254\227\246[%]", p->blastSlowRate, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoFire_Print(ItemInfoFire* p, u32 n)
{
    indent(n);
    OSReport("/// \203t\203@\203C\203A\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\211\212\225\254\217o\202\265\216\236\212\324[f]", p->fireTime, n + 1);
    printF("\211\212\216\365\226\275[f]", p->flameLife, n + 1);
    printF("\211\212\212\324\212u[f]", p->flameSpacing, n + 1);
    printF("\211\212\224\274\214a[m]", p->flameRadius, n + 1);
    printF("\221\254\223x\214\270\220\212\227\246", p->speedDecay, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\221\254\223x[km/h]", p->knockSpeed, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\215d\222\274[f]", p->knockStun, n + 1);
    printF("\202\342\202\347\202\352\211\241\211\361\223]\220\224", p->hitSpinYaw, n + 1);
    printF("\202\342\202\347\202\352\217c\211\361\223]\220\224", p->hitSpinPitch, n + 1);
    printF("\211\361\225\234\216\236\226\263\223G\216\236\212\324[f]", p->recoverInvincibleTime, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoKusdama_Print(ItemInfoKusdama* p, u32 n)
{
    indent(n);
    OSReport("/// \203N\203X\203_\203}\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\224\255\220\266\203A\203C\203e\203\200\220\224", p->itemCount, n + 1);
    printF("\201u\221\220\201v\224\362\202\321\216U\202\350\212p\223x[deg]", p->course[0].scatterAngle, n + 1);
    printF("\201u\221\220\201v\224\362\202\321\216U\202\350\221\254\223x[km/h]", p->course[0].scatterSpeed, n + 1);
    printF("\201u\221\220\201v\203N\203X\203_\203}\215\202\202\263[m]", p->course[0].height, n + 1);
    printF("\201u\215\273\201v\224\362\202\321\216U\202\350\212p\223x[deg]", p->course[1].scatterAngle, n + 1);
    printF("\201u\215\273\201v\224\362\202\321\216U\202\350\221\254\223x[km/h]", p->course[1].scatterSpeed, n + 1);
    printF("\201u\215\273\201v\203N\203X\203_\203}\215\202\202\263[m]", p->course[1].height, n + 1);
    printF("\201u\213\363\201v\224\362\202\321\216U\202\350\212p\223x[deg]", p->course[2].scatterAngle, n + 1);
    printF("\201u\213\363\201v\224\362\202\321\216U\202\350\221\254\223x[km/h]", p->course[2].scatterSpeed, n + 1);
    printF("\201u\213\363\201v\203N\203X\203_\203}\215\202\202\263[m]", p->course[2].height, n + 1);
    printF("\201u\211\212\201v\224\362\202\321\216U\202\350\212p\223x[deg]", p->course[3].scatterAngle, n + 1);
    printF("\201u\211\212\201v\224\362\202\321\216U\202\350\221\254\223x[km/h]", p->course[3].scatterSpeed, n + 1);
    printF("\201u\211\212\201v\203N\203X\203_\203}\215\202\202\263[m]", p->course[3].height, n + 1);
    printF("\201u\214\365\201v\224\362\202\321\216U\202\350\212p\223x[deg]", p->course[4].scatterAngle, n + 1);
    printF("\201u\214\365\201v\224\362\202\321\216U\202\350\221\254\223x[km/h]", p->course[4].scatterSpeed, n + 1);
    printF("\201u\214\365\201v\203N\203X\203_\203}\215\202\202\263[m]", p->course[4].height, n + 1);
    printF("\201u\220\205\201v\224\362\202\321\216U\202\350\212p\223x[deg]", p->course[5].scatterAngle, n + 1);
    printF("\201u\220\205\201v\224\362\202\321\216U\202\350\221\254\223x[km/h]", p->course[5].scatterSpeed, n + 1);
    printF("\201u\220\205\201v\203N\203X\203_\203}\215\202\202\263[m]", p->course[5].height, n + 1);
    printF("\201u\223S\201v\224\362\202\321\216U\202\350\212p\223x[deg]", p->course[6].scatterAngle, n + 1);
    printF("\201u\223S\201v\224\362\202\321\216U\202\350\221\254\223x[km/h]", p->course[6].scatterSpeed, n + 1);
    printF("\201u\223S\201v\203N\203X\203_\203}\215\202\202\263[m]", p->course[6].height, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoBomb_Print(ItemInfoBomb* p, u32 n)
{
    indent(n);
    OSReport("/// \203{\203\200\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\224\232\222e\214\302\220\224", p->count, n + 1);
    printF("\216\313\217o\210\312\222u\203I\203t\203Z\203b\203gy", p->launchOfsY, n + 1);
    printF("\216\313\217o\210\312\222u\203I\203t\203Z\203b\203gz", p->launchOfsZ, n + 1);
    printF("\215\305\222\341\216\313\217o\221\254\223x[km/h]", p->launchSpeedMin, n + 1);
    printF("\215\305\215\202\216\313\217o\221\254\223x[km/h]", p->launchSpeedMax, n + 1);
    printF("\216\313\217o\212p\223x[deg]", p->launchAngle, n + 1);
    printF("\217d\227\315\211\301\221\254\223x[m/s/s]", p->gravity, n + 1);
    printF("\221\254\223x\214\270\220\212\227\246", p->speedDecay, n + 1);
    printF("\224\232\224\255\224\274\214a[m]", p->blastRadius, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\221\254\223x[km/h]", p->knockSpeed, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\212p\223x[deg]", p->knockAngle, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\215d\222\274[f]", p->knockStun, n + 1);
    printF("\202\342\202\347\202\352\211\241\211\361\223]\220\224", p->hitSpinYaw, n + 1);
    printF("\202\342\202\347\202\352\217c\211\361\223]\220\224", p->hitSpinPitch, n + 1);
    printF("\224\232\224\255\224\273\222\350\216\236\212\324[f]", p->blastTime, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoFumdon_Print(ItemInfoFumdon* p, u32 n)
{
    indent(n);
    OSReport("/// \203t\203\200\203h\203\223\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\227L\214\370\216\236\212\324[f]", p->time, n + 1);
    printF("\212\264\222m\224\274\214a[m]", p->senseRadius, n + 1);
    printF("\224\232\224\255\224\274\214a[m]", p->blastRadius, n + 1);
    printF("\224\255\216\313\216\236\224\273\222\350\202\310\202\265\216\236\212\324[f]", p->noHitTime, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\221\254\223x[km/h]", p->knockSpeed, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\212p\223x[deg]", p->knockAngle, n + 1);
    printF("\220\201\202\253\224\362\202\316\202\265\215d\222\274[f]", p->knockStun, n + 1);
    printF("\202\342\202\347\202\352\211\241\211\361\223]\220\224", p->hitSpinYaw, n + 1);
    printF("\202\342\202\347\202\352\217c\211\361\223]\220\224", p->hitSpinPitch, n + 1);
    printF("\224\232\224\255\224\273\222\350\216\236\212\324[f]", p->blastTime, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoLantern_Print(ItemInfoLantern* p, u32 n)
{
    indent(n);
    OSReport("/// \203\211\203\223\203^\203\223\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\227L\214\370\216\236\212\324[f]", p->time, n + 1);
    printF("\226\276\223x", p->brightness, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoMike_Print(ItemInfoMike* p, u32 n)
{
    indent(n);
    OSReport("/// \203}\203C\203N\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\224g\226\344\224\255\220\266\216\236\215\217[f]", p->rippleStart, n + 1);
    printF("\224g\226\344\216\236\212\324[f]", p->rippleTime, n + 1);
    printF("\224g\226\344\213\255\202\263", p->rippleStrength, n + 1);
    printF("\222\342\216~\212J\216n\216\236\215\217[f]", p->stopStart, n + 1);
    printRow("\222\342\216~\216\236\212\324[f]", p->stopTime, 4, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoClacco_Print(ItemInfoClacco* p, u32 n)
{
    indent(n);
    OSReport("/// \203N\203\211\203b\203R\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\203r\203\213\203{\201[\203h\202w\203I\203t\203Z\203b\203g[Deg]", p->billboardOfsX, n + 1);
    printF("\217\343\217\270\202\311\227v\202\267\202\351\203t\203\214\201[\203\200\220\224", p->riseFrames, n + 1);
    printF("\215U\214\202\202\314\202\275\202\337\202\314\210\332\223\256\202\311\227v\202\267\202\351\203t\203\214\201[\203\200\220\224", p->moveFrames, n + 1);
    printF("\217\211\212\372\203X\203P\201[\203\213\222l", p->scaleInit, n + 1);
    printF("\220\254\222\267\214\343\202\314\203X\203P\201[\203\213\222l", p->scaleAdd, n + 1);
    printF("\221\330\213\363\215\202\223x", p->hoverHeight, n + 1);
    printF("\221\330\213\363\215\305\221\345\202w\203I\203t\203Z\203b\203g", p->hoverOfsXMax, n + 1);
    printF("\221\330\213\363\202y\203I\203t\203Z\203b\203g", p->hoverOfsZ, n + 1);
    printF("\212\341\213\205\211\302\223\256\212p\223x[Deg]", p->eyeAngle, n + 1);
    printF("\215\304\215U\214\202\227\246[%]", p->reattackRate, n + 1);
    printF("\215\305\221\345\215U\214\202\211\361\220\224", p->attackMax, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoDareyanen_Print(ItemInfoDareyanen* p, u32 n)
{
    indent(n);
    OSReport("/// \203_\203\214\203\204\203l\203\223\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\227L\214\370\216\236\212\324[f]", p->time, n + 1);
    printF("\221O\214\343\223_\226\305\216\236\212\324[f]", p->blinkTime, n + 1);
    printF("\220\324\220\254\225\252", p->red, n + 1);
    printF("\227\316\220\254\225\252", p->green, n + 1);
    printF("\220\302\220\254\225\252", p->blue, n + 1);
    printF("\203J\203\211\201[\217\346\216Z\224\344", p->colorMulRatio, n + 1);
    printF("\203J\203\211\201[\211\301\216Z\224\344", p->colorAddRatio, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoSmoke_Print(ItemInfoSmoke* p, u32 n)
{
    indent(n);
    OSReport("/// \203X\203\202\201[\203N\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\211\214\223f\202\253\217o\202\265\216\236\212\324[f]", p->smokeTime, n + 1);
    printF("\211\214\224\255\220\266\214\302\220\224", p->smokeCount, n + 1);
    printF("\211\214\223f\202\253\217o\202\265\221\254\223x[km/h]", p->smokeSpeed, n + 1);
    printF("\213\363\213C\222\357\215R", p->airDrag, n + 1);
    printF("\211\214\223f\202\253\217o\202\265\212p\223x[deg]", p->smokeAngle, n + 1);
    printF("\211\214\216\365\226\275", p->smokeLife, n + 1);
    printF("\211\214\224\274\214a", p->smokeRadius, n + 1);
    printF("\215d\222\274[f]", p->stunTime, n + 1);
    printF("\202\342\202\347\202\352\211\361\223]\220\224", p->hitSpin, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoPiyorin_Print(ItemInfoPiyorin* p, u32 n)
{
    indent(n);
    OSReport("/// \203s\203\210\203\212\203\223\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\227L\214\370\216\236\212\324[f]", p->time, n + 1);
    printF("\202\320\202\346\202\261\210\332\223\256\216\236\212\324[f]", p->chickMoveTime, n + 1);
    indent(n);
    OSReport("},\n");
}

void ItemInfoUshiroyurerun_Print(ItemInfoUshiroyurerun* p, u32 n)
{
    indent(n);
    OSReport("/// \203E\203V\203\215\203\206\203\214\203\213\203\223\n");
    indent(n);
    OSReport("{\n");
    printHead((ItemInfoHead*)p, n + 1);
    printF("\227L\214\370\216\236\212\324[f]", p->time, n + 1);
    indent(n);
    OSReport("},\n");
}

static inline void prF(char* name, f32 v)
{
    OSReport("    ");
    OSReport("/// %s\n", name);
    OSReport("    ");
    OSReport("%ff,\n", v);
}

static inline void reportPlaceRate(ItemInfo* q) {
    u32 i;
    for (i = 0; i < 4; i++) {
        OSReport("%ff, ", q->common.placeRate[i]);
    }
}
static inline void reportCourseScaleTA(ItemInfo* q) {
    u32 i;
    for (i = 0; i < 7; i++) {
        OSReport("%ff, ", q->common.courseOptionTA[i]);
    }
}
void ItemInfo_Print(ItemInfo* p)
{
    u32 i;

    OSReport("/// \203A\203C\203e\203\200\217\356\225\361\n");
    OSReport("static ItemInfo   infoDesc = {\n");
    ItemInfoHammer_Print(&p->hammer, 1);
    ItemInfoDebron_Print(&p->debron, 1);
    ItemInfoSpeedUp_Print(&p->speedUp, 1);
    ItemInfoSpeedDown_Print(&p->speedDown, 1);
    ItemInfoFootbas_Print(&p->footbas, 1);
    ItemInfoChargeUp_Print(&p->chargeUp, 1);
    ItemInfoCandy_Print(&p->candy, 1);
    ItemInfoGikonoko_Print(&p->gikonoko, 1);
    ItemInfoDrill_Print(&p->drill, 1);
    ItemInfoCoolen_Print(&p->coolen, 1);
    ItemInfoMissile_Print(&p->missile, 1);
    ItemInfoFire_Print(&p->fire, 1);
    ItemInfoKusdama_Print(&p->kusdama, 1);
    ItemInfoBomb_Print(&p->bomb, 1);
    ItemInfoFumdon_Print(&p->fumdon, 1);
    ItemInfoLantern_Print(&p->lantern, 1);
    ItemInfoMike_Print(&p->mike, 1);
    ItemInfoClacco_Print(&p->clacco, 1);
    ItemInfoDareyanen_Print(&p->dareyanen, 1);
    ItemInfoSmoke_Print(&p->smoke, 1);
    ItemInfoPiyorin_Print(&p->piyorin, 1);
    ItemInfoUshiroyurerun_Print(&p->ushiroyurerun, 1);
    OSReport("    ");
    OSReport("{\n");
    LinearCurve_Print(p->common.placeCurve[0], "\210\352\210\312\202\314\224\255\220\266\212m\227\246", 2);
    LinearCurve_Print(p->common.placeCurve[1], "\223\361\210\312\202\314\224\255\220\266\212m\227\246", 2);
    LinearCurve_Print(p->common.placeCurve[2], "\216O\210\312\202\314\224\255\220\266\212m\227\246", 2);
    LinearCurve_Print(p->common.placeCurve[3], "\216l\210\312\202\314\224\255\220\266\212m\227\246", 2);
    OSReport("    ");
    OSReport("},\n");
    OSReport("    ");
    OSReport("    ");
    OSReport("/// %s\n", "\224\255\220\266\214\302\220\224[/\225\252]");
    OSReport("    ");
    OSReport("{ ");
    reportPlaceRate(p);
    OSReport("},\n");
    ItemInfo_PrintHermitCurve(p->common.progressCurve, "\224\255\220\266\214\302\220\224\217C\220\263", 1);
    OSReport("    ");
    OSReport("/// %s\n", "\203R\201[\203X\225\312\212m\227\246\203X\203P\201[\203\213");
    OSReport("    ");
    OSReport("{ ");
    for (i = 0; i < 7; i++) {
        OSReport("%ff, ", p->common.courseScale[i]);
    }
    OSReport("},\n");
    OSReport("    ");
    OSReport("/// %s\n", "TA\227p\203R\201[\203X\225\312\212m\227\246\203X\203P\201[\203\213");
    OSReport("    ");
    OSReport("{ ");
    reportCourseScaleTA(p);
    OSReport("},\n");
    OSReport("    ");
    OSReport("/// %s\n", "\203I\203v\203V\203\207\203\223\220\335\222\350\225\312\212m\227\246\203X\203P\201[\203\213");
    OSReport("    ");
    OSReport("{ ");
    for (i = 0; i < 3; i++) {
        OSReport("%ff, ", p->common.amountOption[i]);
    }
    OSReport("},\n");
    OSReport("    ");
    OSReport("/// %s\n", "\216Q\211\301\220l\220\224\225\312\212m\227\246\203X\203P\201[\203\213");
    OSReport("    ");
    OSReport("{ ");
    for (i = 0; i < 3; i++) {
        OSReport("%ff, ", p->common.playerOption[i]);
    }
    OSReport("},\n");
    ItemInfo_PrintHermitCurve(p->common.boostRadiusCurve, "\203u\201[\203X\203g\202\311\221\316\202\267\202\351\224\274\214a[m]", 1);
    prF("\217d\227\315\211\301\221\254\223x[m/s/s]", p->common.gravity);
    prF("\221\254\223x\214\270\220\212\227\246", p->common.speedDecay);
    prF("\222n\226\312\226\200\216C\214W\220\224", p->common.groundFriction);
    prF("\222n\226\312\222e\220\253\214W\220\224", p->common.groundElasticity);
    OSReport("    ");
    OSReport("/// %s\n", "\227\220\220\224\216\355");
    OSReport("    ");
    OSReport("{ ");
    for (i = 0; i < 7; i++) {
        OSReport("%ff, ", p->common.randSeed[i]);
    }
    OSReport("},\n");
    OSReport("};\n");
}

static inline u32 KeyCount(LinearCurveCP* curve)
{
    ConstantCurve c;
    c.curve = curve;
    c.n = 10;
    return c.CountKeys();
}

void LinearCurve_Print(LinearCurveCP* d, char* name, u32 n)
{
    u32 k;
    indent(n);
    OSReport("{/// %s\n", name);
    for (k = 0; k < KeyCount(d); k++) {
        indent(n + 1);
        OSReport("%ff, %ff,\n", d[k].x, d[k].y);
    }
    if (k < 10) {
        indent(n + 1);
        OSReport("%ff\n", d[k].x);
    }
    indent(n);
    OSReport("},\n");
}

static inline void printIndent(u32 n)
{
    u32 i;
    for (i = 0; i < n; i++) {
        OSReport("    ");
    }
}

void ItemInfo_PrintHermitCurve(HermitCurveCP* self, char* name, u32 indent)
{
    u32 i;
    u32 j;

    printIndent(indent);
    OSReport("{/// %s\n", name);
    for (i = 0; i < (u32)countOf(self, 5); i++) {
        printIndent(indent + 1);
        OSReport("%ff, %ff, %ff,\n", self[i].x, self[i].y, self[i].z);
    }
    if (i < 5) {
        printIndent(indent + 1);
        OSReport("%ff\n", self[i].x);
    }
    printIndent(indent);
    OSReport("},\n");
}
