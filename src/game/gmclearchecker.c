#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/os/OSError.h"
#include "game/lbaudio.h"
#include "game/lbnet.h"
#include "game/gmglobal.h"
#include "game/gmclearchecker.h"

static u8 var_clearCheckerRewardsAirRide[46][3] = {
    {0x00, 0x00, 0x0E},
    {0x00, 0x00, 0x6F},
    {0x00, 0x00, 0x74},
    {0x00, 0x00, 0x5E},
    {0x00, 0x00, 0x67},
    {0x04, 0x01, 0x3C},
    {0x04, 0x01, 0x0C},
    {0x04, 0x01, 0x2F},
    {0x04, 0x01, 0x45},
    {0x04, 0x01, 0x4C},
    {0x04, 0x01, 0x3F},
    {0x04, 0x01, 0x37},
    {0x04, 0x01, 0x2A},
    {0x04, 0x01, 0x75},
    {0x04, 0x01, 0x53},
    {0x20, 0x00, 0x08},
    {0x21, 0x00, 0x11},
    {0x22, 0x00, 0x43},
    {0x23, 0x00, 0x1A},
    {0x09, 0x00, 0x58},
    {0x0A, 0x00, 0x0A},
    {0x0B, 0x00, 0x1B},
    {0x0C, 0x00, 0x2D},
    {0x0D, 0x00, 0x54},
    {0x0E, 0x00, 0x13},
    {0x0F, 0x00, 0x31},
    {0x10, 0x00, 0x1F},
    {0x11, 0x00, 0x55},
    {0x12, 0x00, 0x4D},
    {0x13, 0x00, 0x6E},
    {0x14, 0x00, 0x21},
    {0x15, 0x00, 0x0F},
    {0x16, 0x00, 0x05},
    {0x17, 0x00, 0x02},
    {0x07, 0x00, 0x00},
    {0x01, 0x00, 0x03},
    {0x06, 0x02, 0x18},
    {0x05, 0x01, 0x2C},
    {0x05, 0x01, 0x33},
    {0x05, 0x01, 0x6A},
    {0x05, 0x01, 0x26},
    {0x05, 0x01, 0x36},
    {0x05, 0x01, 0x72},
    {0x05, 0x01, 0x6B},
    {0x05, 0x01, 0x63},
    {0x05, 0x01, 0x01}
};

static u8 var_clearCheckerRewardsTopRide[33][3] = {
    {0x00, 0x00, 0x4E},
    {0x00, 0x00, 0x5B},
    {0x00, 0x00, 0x3C},
    {0x00, 0x00, 0x2A},
    {0x00, 0x00, 0x0C},
    {0x02, 0x00, 0x06},
    {0x02, 0x00, 0x74},
    {0x02, 0x00, 0x45},
    {0x24, 0x00, 0x19},
    {0x25, 0x00, 0x0B},
    {0x26, 0x00, 0x0A},
    {0x02, 0x00, 0x07},
    {0x02, 0x00, 0x66},
    {0x04, 0x01, 0x1A},
    {0x04, 0x01, 0x24},
    {0x04, 0x01, 0x33},
    {0x04, 0x01, 0x39},
    {0x04, 0x01, 0x4C},
    {0x04, 0x01, 0x43},
    {0x04, 0x01, 0x59},
    {0x04, 0x01, 0x6B},
    {0x20, 0x00, 0x00},
    {0x21, 0x00, 0x03},
    {0x22, 0x00, 0x2F},
    {0x23, 0x00, 0x5A},
    {0x06, 0x02, 0x77},
    {0x05, 0x01, 0x20},
    {0x05, 0x01, 0x73},
    {0x05, 0x01, 0x3D},
    {0x05, 0x01, 0x46},
    {0x05, 0x01, 0x52},
    {0x05, 0x01, 0x63},
    {0x05, 0x01, 0x64}
};

static u8 var_clearCheckerRewardsCity[44][3] = {
    {0x00, 0x00, 0x31},
    {0x00, 0x00, 0x0B},
    {0x00, 0x00, 0x00},
    {0x00, 0x00, 0x28},
    {0x00, 0x00, 0x3B},
    {0x04, 0x01, 0x0A},
    {0x04, 0x01, 0x06},
    {0x04, 0x01, 0x30},
    {0x04, 0x01, 0x34},
    {0x04, 0x01, 0x35},
    {0x04, 0x01, 0x32},
    {0x04, 0x01, 0x74},
    {0x04, 0x01, 0x2C},
    {0x04, 0x01, 0x72},
    {0x04, 0x01, 0x0F},
    {0x04, 0x01, 0x02},
    {0x04, 0x01, 0x07},
    {0x04, 0x01, 0x15},
    {0x04, 0x01, 0x22},
    {0x04, 0x01, 0x1C},
    {0x04, 0x01, 0x5B},
    {0x20, 0x00, 0x60},
    {0x21, 0x00, 0x4D},
    {0x22, 0x00, 0x66},
    {0x23, 0x00, 0x77},
    {0x05, 0x01, 0x04},
    {0x06, 0x02, 0x37},
    {0x1A, 0x00, 0x17},
    {0x1B, 0x00, 0x39},
    {0x1C, 0x00, 0x21},
    {0x18, 0x00, 0x6D},
    {0x1D, 0x00, 0x44},
    {0x1E, 0x00, 0x2A},
    {0x1F, 0x00, 0x2E},
    {0x19, 0x00, 0x6E},
    {0x16, 0x00, 0x2F},
    {0x17, 0x00, 0x08},
    {0x03, 0x00, 0x13},
    {0x03, 0x00, 0x59},
    {0x03, 0x00, 0x53},
    {0x03, 0x00, 0x25},
    {0x03, 0x00, 0x55},
    {0x03, 0x00, 0x0C},
    {0x08, 0x00, 0x03}
};

static u8 (*var_clearCheckerRewardTables[3])[3] = {var_clearCheckerRewardsAirRide, var_clearCheckerRewardsTopRide, var_clearCheckerRewardsCity};

static u8 var_clearCheckerRewardNums[4] = {0x2E, 0x21, 0x2C};

static u32 var_clearCheckerSeFrame[2];

static inline u8* getEntry(u8 type, u8 i) {
    if (type >= 3) {
        OSReport("error Clearchecker Type %d\n", type);
        __assert("gmclearchecker.c", 0x37, "0");
    }
    return var_clearCheckerRewardTables[type][i];
}

/* ClearChecker_GetRewardNum */
u8 ClearChecker_GetRewardNum(u8 type) {
    if (type >= 3) {
        OSReport("error Clearchecker Type %d\n", type);
        __assert("gmclearchecker.c", 0x41, "0");
    }
    return var_clearCheckerRewardNums[type];
}

/* ClearChecker_GetClearKindFromRewardKind */
u8 ClearChecker_GetClearKindFromRewardKind(u8 type, u8 i) {
    return getEntry(type, i)[2];
}

/* ClearChecker_GetRewardTypeFromRewardKind */
u8 ClearChecker_GetRewardTypeFromRewardKind(u8 type, u8 i) {
    return getEntry(type, i)[0];
}

/* ClearChecker_GetRewardValueFromRewardKind */
u8 ClearChecker_GetRewardValueFromRewardKind(u8 type, u8 i) {
    return getEntry(type, i)[1];
}

/* ClearChecker_CheckUnlocked */
s32 ClearChecker_CheckUnlocked(u8 type, u8 i) {
    u8* e = getEntry(type, i);
    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    return (p->flags[e[2]] & 8) ? TRUE : FALSE;
}

/* ClearChecker_FindRewardByClearKind */
void ClearChecker_FindRewardByClearKind(u8 type, u8 id, u8* outIdx, u8* outVal) {
    s32 i;
    u8* e;

    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    if (p->flags[id] & 6) {
        for (i = 0; i < ClearChecker_GetRewardNum(type); i++) {
            e = getEntry(type, i);
            if (id == e[2]) {
                *outIdx = i;
                *outVal = e[1];
                return;
            }
        }
    }
    *outIdx = 0xFF;
}

/* ClearChecker_SetNewUnlockNoSfx */
void ClearChecker_SetNewUnlockNoSfx(u8 type, u8 idx) {
    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    if ((s32)lbNetIsLinked() == 0) {
        if (idx >= 0x78) {
            OSReport("error Clearchecker Number %d\n", idx);
            __assert("gmclearchecker.c", 0x94, "0");
        }
        p->flags[idx] |= 1;
    }
}

/* ClearChecker_SetNewUnlock */
void ClearChecker_SetNewUnlock(u8 type, u8 idx) {
    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    if ((s32)lbNetIsLinked() == 0) {
        if (idx >= 0x78) {
            OSReport("error Clearchecker Number %d\n", idx);
            __assert("gmclearchecker.c", 0xA5, "0");
        }
        if (!(p->flags[idx] & 5) && var_clearCheckerSeFrame[0] != gmGetGameFrame()) {
            lbaudio_PlaySFXFullVolume(SFX_info_cck_open);
            var_clearCheckerSeFrame[0] = gmGetGameFrame();
        }
        p->flags[idx] |= 1;
    }
}

/* ClearChecker_MarkUnlockSfxPlayedThisFrame */
void ClearChecker_MarkUnlockSfxPlayedThisFrame(void) {
    var_clearCheckerSeFrame[0] = gmGetGameFrame();
}

/* ClearChecker_GetClearKindFlags */
u8 ClearChecker_GetClearKindFlags(u8 type, u8 idx) {
    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    if (idx >= 0x78) {
        OSReport("error Clearchecker Number %d\n", idx);
        __assert("gmclearchecker.c", 0xC6, "0");
    }
    return p->flags[idx];
}

/* ClearChecker_CheckForNewUnlocks */
s32 ClearChecker_CheckForNewUnlocks(u8 type) {
    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    s32 i;
    u8 f;

    if ((s32)lbNetIsLinked() != 0) {
        return 0;
    }
    for (i = 0; i < 0x78; i++) {
        f = p->flags[i];
        if (!(f & 4) && (f & 1)) {
            return 1;
        }
    }
    return 0;
}

/* ClearChecker_ShuffleRewardSlots */
void ClearChecker_ShuffleRewardSlots(u8 type) {
    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    s32 i;
    s32 n;
    s32 r;
    s32 id;

    for (i = 0; i < 0x78U; i++) { p->order[i] = 0xFF; }
    switch (type) {
    case 0:
        n = 1;
        p->order[var_clearCheckerRewardsAirRide[36][2]] = 0x77;
        break;
    case 1:
        n = 1;
        p->order[var_clearCheckerRewardsTopRide[25][2]] = 0x77;
        break;
    case 2:
        n = 3;
        p->order[var_clearCheckerRewardsCity[30][2]] = 0;
        p->order[var_clearCheckerRewardsCity[34][2]] = 0xB;
        p->order[var_clearCheckerRewardsCity[26][2]] = 0x77;
        break;
    }
    for (id = 0; id < 0x78; id++) {
        if (id == 0x77) {
            continue;
        }
        if (type == 2 && (id == 0 || id == 0xB)) {
            continue;
        }
        r = HSD_Randi(0x78 - id - n);
        for (i = 0; i < 0x78; i++) {
            if (p->order[i] == 0xFF) {
                if (r <= 0) {
                    p->order[i] = id;
                    break;
                }
                r--;
            }
        }
        if (i == 0x78) {
            for (i = 0; i < 0x78; i++) {
                if (p->order[i] == 0xFF) {
                    p->order[i] = id;
                    break;
                }
            }
        }
    }
}

