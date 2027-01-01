#include "types.h"
#include "msl/runtime.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/a2d_raceinfo.h"
#include "game/gmscene.h"

void Race2D_MinorLoad(void) {
    RaceInfo* p = gmGetRaceInfo();
    GmTimeRecord10 res;
    s32 i;

    res.time = 0;
    switch (p->setting.mode) {
    case 1:
        gmGetTopRideRecord(4, p->setting.course, &res);
        break;
    case 2:
        gmGetTopRideRecord(3, p->setting.course, &res);
        break;
    }
    p->result.courseRecord = res.time;
    p->result.var_sessionRecord = 0x7FFFFFFF;
    p->result.var_storedRecord = res.time;

    switch (p->setting.gameTempo) {
    case 0:
        PadAlarm_SetReqPeriod(__cvt_dbl_usll(__cvt_sll_flt(
            __cvt_dbl_usll(0.016666668f * (f32)(*(u32*)0x800000F8 >> 2)))));
        break;
    case 2:
        PadAlarm_SetReqPeriod(__cvt_dbl_usll(1.5f * __cvt_sll_flt(
            __cvt_dbl_usll(0.016666668f * (f32)(*(u32*)0x800000F8 >> 2)))));
        break;
    case 1:
    default:
        PadAlarm_SetReqPeriod(__cvt_dbl_usll(0.016666668f * (f32)(*(u32*)0x800000F8 >> 2)));
        break;
    }

    if ((s32)(u8)p->setting.mode == 2) {
        for (i = 0; i < 4; i++) {
            if (p->setting.players[i].kind == 0) {
                p->setting.humanPlayer = i;
                break;
            }
        }
    }
    p->result.var_useRumbleMgr = 0;
    Race2D_Init(p);
}

void Race2DDebug_MinorLoad(void) {
    Race2D_Init(0);
}

void Race2D_MinorExit(void) {
    Race2D_Term();
}

void Race2D_Update(void) {
}

void Race2D_MinorThink(void) {
    s32 r = Race2D_UpdateInstance();
    s8* p;
    if (r != 0) {
        gmGetRaceInfo();
        p = gmGetMinorData();
        gmStoreDirection(r);
        gmExitMinor();
        if ((s32)*p == 0x14) {
            gmSetNextMajor(0x10);
            gmExitMajor();
        }
    }
}

void Race2D_DrawPre(void) {
}

void Race2D_DrawPost(void) {
    Race2D_Draw();
}
