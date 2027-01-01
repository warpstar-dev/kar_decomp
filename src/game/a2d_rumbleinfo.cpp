#include "types.h"
#include "msl/string.h"
#include "game/a2d_bginfo.h"
#include "dolphin/os/OSError.h"
#include "game/a2d_tuningdb.h"

/* the number of curves (the last row of RumbleInfo_CurveTable is zero) */
extern "C" u32 RumbleInfo_GetNum(RumbleInfo* self)
{
    return 0x16;
}

extern "C" char* RumbleInfo_GetLabel(RumbleInfo* self, s32 i) {
    return RumbleInfo_CurveTable[i].label;
}

LinearCurve RumbleInfo_GetByName(void* self, const char* name)
{
    u32 i;
    for (i = 0; i < 0x16; i++) {
        if ((s32)strcmp(RumbleInfo_CurveTable[i].label, name) == 0) {
            break;
        }
    }
    return LinearCurve(RumbleInfo_CurveTable[i].curve, RumbleInfo_CurveTable[i].n);
}

extern "C" {
/* the LinearCurveCP tables (16 keys each) */
LinearCurveCP pushCurve[16] = {{0.0f, 0.1f}, {2.304688f, 0.059375f}, {4.609375f, 0.0f}, {6.53125f, 0.0125f}, {8.375f}};
LinearCurveCP maxChargeCurve[16] = {{0.0f, 1.0f}, {4.609375f, 1.0f}, {8.53125f, 0.0f}, {13.375f}};
LinearCurveCP dashCurve[16] = {{0.0f, 1.0f}, {12.0f, 1.0f}, {15.125f, 0.0f}, {19.53125f}};
LinearCurveCP collWallCurve[16] = {{0.0f, 0.0f}, {1.0f, 0.45f}, {2.0f, 0.45f}, {2.5f, 0.0f}, {3.0f}};
LinearCurveCP scrapeWallCurve[16] = {{0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {1.1875f, 0.0f}, {1.78125f, 0.1f}, {3.078125f, 0.0f}, {14.726562f, 0.0f}, {15.550781f, 0.05f}, {16.46289f, 0.0f}, {18.375f}};
LinearCurveCP crushCurve[16] = {{0.0f, 1.0f}, {25.0f, 1.0f}, {30.75f, 0.0f}, {33.5f, 0.375f}, {47.0f, 0.2f}};
LinearCurveCP roughGroundCurve[16] = {{0.0f, 0.0f}, {3.0f, 0.15f}, {12.5f, 0.125f}, {14.0f, 0.0f}, {19.0f}};
LinearCurveCP bumpGroundCurve[16] = {{0.0f, 0.3f}, {3.0f, 0.3f}, {6.0f, 0.0f}, {8.75f, 0.0f}, {11.5f, 0.2f}, {14.25f, 0.2f}, {25.0f}};
LinearCurveCP explodeCurve[16] = {{0.0f, 1.0f}, {24.0f, 1.0f}, {32.0f, 0.0f}, {34.5f, 0.0f}, {38.75f, 0.45f}, {46.875f, 0.0f}, {48.9375f, 0.0f}, {51.46875f, 0.3f}, {60.0f}};
LinearCurveCP getItemCurve[16] = {{0.0f, 0.8f}, {3.0f, 0.8f}, {5.0f, 0.2f}, {16.0f}};
LinearCurveCP changeSpeedCurve[16] = {{0.0f, 0.0f}, {15.0f, 0.15f}, {30.0f, 0.55f}, {60.0f}};
LinearCurveCP downCurve[16] = {{0.0f, 0.5f}, {6.0f, 0.5f}, {10.0f, 0.0f}, {18.0f, 0.0f}, {21.0f, 0.2f}, {24.0f, 0.2f}, {26.5f, 0.0f}, {37.0f, 0.0f}, {37.125f}};
LinearCurveCP numbCurve[16] = {{0.0f, 1.0f}, {24.0f, 1.0f}, {30.0f, 0.25f}, {44.0f, 0.275f}, {74.0f, 0.1f}};
LinearCurveCP attackCurve[16] = {{0.0f, 1.0f}, {20.0f, 1.0f}, {28.0f, 0.0f}, {31.0f, 0.1f}, {34.5f, 0.3f}, {38.0f}};
LinearCurveCP pressCurve[16] = {{0.0f, 0.0f}, {30.0f, 1.0f}, {60.0f}};
LinearCurveCP landingCurve[16] = {{0.0f, 1.0f}, {5.0f, 1.0f}, {5.5f, 0.0f}, {7.75f, 1.0f}, {9.0f}};
LinearCurveCP bridgeCurve[16] = {{0.0f, 0.45f}, {27.0f, 0.4f}, {44.0f}};
LinearCurveCP craterCollCurve[16] = {{0.0f, 1.0f}, {7.0f, 1.0f}, {18.0f, 0.0f}, {26.0f}};
LinearCurveCP volcanicBombCurve[16] = {{0.0f, 0.8f}, {23.0f, 0.45f}, {28.0f}};
LinearCurveCP whirlpoolCurve[16] = {{0.0f, 1.0f}, {30.0f, 1.0f}, {47.0f, 0.5f}, {60.0f}};
LinearCurveCP tireDragCurve[16] = {{0.0f, 0.45f}, {15.0f, 0.0f}, {18.0f, 0.8f}, {27.5f, 0.0f}, {102.0f, 0.3f}};
LinearCurveCP equipCurve[16] = {{0.0f, 0.45f}, {15.0f, 0.0f}, {18.0f, 0.8f}, {27.5f, 0.0f}, {102.0f, 0.3f}};

LinearCurveDesc RumbleInfo_CurveTable[23] = {
    {"\203v\203b\203V\203\205", "pushCurve", 0x10, pushCurve},
    {"\215\305\221\345\203`\203\203\201[\203W", "maxChargeCurve", 0x10, maxChargeCurve},
    {"\203_\203b\203V\203\205", "dashCurve", 0x10, dashCurve},
    {"\225\307\202\240\202\275\202\350", "collWallCurve", 0x10, collWallCurve},
    {"\225\307\202\261\202\267\202\350", "scrapeWallCurve", 0x10, scrapeWallCurve},
    {"\203N\203\211\203b\203V\203\205", "crushCurve", 0x10, crushCurve},
    {"\203\211\203t", "roughGroundCurve", 0x10, roughGroundCurve},
    {"\202\305\202\261\202\332\202\261", "bumpGroundCurve", 0x10, bumpGroundCurve},
    {"\224\232\224\255", "explodeCurve", 0x10, explodeCurve},
    {"\203A\203C\203e\203\200\203Q\203b\203g", "getItemCurve", 0x10, getItemCurve},
    {"\203X\203s\201[\203h\225\317\211\273", "changeSpeedCurve", 0x10, changeSpeedCurve},
    {"\203_\203E\203\223", "downCurve", 0x10, downCurve},
    {"\203r\203\212\203r\203\212", "numbCurve", 0x10, numbCurve},
    {"\203A\203^\203b\203N", "attackCurve", 0x10, attackCurve},
    {"\222\327\202\263\202\352", "pressCurve", 0x10, pressCurve},
    {"\222\205\222n", "landingCurve", 0x10, landingCurve},
    {"\222\265\202\313\213\264", "bridgeCurve", 0x10, bridgeCurve},
    {"\211\316\214\373\217\325\223\313", "craterCollCurve", 0x10, craterCollCurve},
    {"\211\316\216R\222e\224\255\216\313", "volcanicBombCurve", 0x10, volcanicBombCurve},
    {"\221\352\222\331\212\252\202\253\215\236\202\334\202\352", "whirlpoolCurve", 0x10, whirlpoolCurve},
    {"\203^\203C\203\204\202\320\202\253\202\270\202\350", "tireDragCurve", 0x10, tireDragCurve},
    {"\221\225\224\365\222\206", "equipCurve", 0x10, equipCurve},
    {0, 0, 0, 0},
};

/* the curve of entry id (the RumbleInfo_GetByName of an index) */
LinearCurve RumbleInfo_GetCurve(RumbleInfo* self, s32 id)
{
    return LinearCurve(RumbleInfo_CurveTable[(unsigned long)id].curve, RumbleInfo_CurveTable[id].n);
}

/* RumbleInfo_GetCurve with its two words in locals: one body for both differs in 3 instructions */
static inline LinearCurve GetCurve(s32 id)
{
    LinearCurveCP* curve = RumbleInfo_CurveTable[id].curve;
    s32 n = RumbleInfo_CurveTable[id].n;
    return LinearCurve(curve, n);
}

/* the curves as C source */
void RumbleInfo_Print(RumbleInfo* self)
{
    u32 i;

    for (i = 0; i < RumbleInfo_GetNum(self); i++) {
        u32 n;
        u32 k;

        OSReport("/// %s\n", RumbleInfo_CurveTable[i].label);
        OSReport("static LinearCurveCP %s[%d] = {\n", RumbleInfo_CurveTable[i].name, RumbleInfo_CurveTable[i].n);
        {
            LinearCurve c = GetCurve(i);
            n = c.GetKeyCount();
        }
        for (k = 0; k < n; k++) {
            LinearCurveCP* pt = &RumbleInfo_CurveTable[i].curve[k];
            OSReport("    %ff, %ff,\n", pt->x, pt->y);
        }
        OSReport("    0\n};\n\n");
    }
}

/* registers every curve in TuningDB's item map under "振動" (rumble) as {keys, 0x80 bytes} */

static inline void reg(void* keys)
{
    dynamic_cast<TuningDB*>(Singleton<TuningDB>::instance)->add("振動", keys, 0x80);
}

void RumbleInfo_RegisterCurves(RumbleInfo* self) {
    reg(pushCurve);
    reg(maxChargeCurve);
    reg(dashCurve);
    reg(collWallCurve);
    reg(scrapeWallCurve);
    reg(crushCurve);
    reg(roughGroundCurve);
    reg(bumpGroundCurve);
    reg(explodeCurve);
    reg(getItemCurve);
    reg(changeSpeedCurve);
    reg(downCurve);
    reg(numbCurve);
    reg(attackCurve);
    reg(pressCurve);
    reg(landingCurve);
    reg(bridgeCurve);
    reg(craterCollCurve);
    reg(volcanicBombCurve);
    reg(whirlpoolCurve);
    reg(tireDragCurve);
    reg(equipCurve);
}

} /* extern "C" */
