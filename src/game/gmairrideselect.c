#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/stage.h"
#include "game/lbaudio.h"
#include "game/mnlib.h"
#include "game/gmmain.h"
#include "game/gmscene.h"
#include "game/lbdvd.h"
#include "game/lbnet.h"
#include "game/lbmemcard.h"

static inline s32 getMask(void) {
    s32 mask = 0;
    s32 i;
    for (i = 0; i < 20; i++) {
        if (HSD_PadCopyStatus[(u8)i].button & 0xC00) {
            mask |= 1 << i;
        }
    }
    return mask;
}

static inline s32 pick(GmGlobalBlockD4* r) {
    s8 n;
    s32 bit;
    if (r->selectable_mask == (r->selectable_mask & r->random_mask)) {
        r->random_mask = 0;
    }
    do {
        do {
            n = HSD_Randi(9);
            bit = 1 << n;
        } while (r->random_mask & bit);
    } while (!(r->selectable_mask & bit));
    r->random_mask |= bit;
    return n;
}

void AirRideSelect_PickRandomCourse(void) {
    GmGlobal* g;
    GmGlobalBlockD4* r;
    s32 i;
    s8 n;

    g = gmGetGlobalP();
    r = &g->air_ride_course_sel;
    r->selectable_mask = 0;
    for (i = 0; i < 10; i++) {
        if (AirRideSelect_CourseTable[i] == 8 && gmIsAirRideCourseUnlocked(8) == 0) {
            r->course[i] = 10;
        } else {
            r->course[i] = AirRideSelect_CourseTable[i];
            if (AirRideSelect_CourseTable[i] != 9) {
                r->selectable_mask |= 1 << i;
            } else {
                r->cursor = i;
            }
        }
    }
    n = pick(r);
    gmSetMap(AirRideSelect_GetCourseKind(r->course[n]));
    gmSetSelectedStage(-1);
    gmSetAirRideUraBGMPads(getMask());
}

#define F_860 99.0f
#define F_864 59.0f

static inline void moveCursor(GmGlobalBlockD4* s, u32 rpt) {
    if (rpt & 0x3000C) {
        switch (s->cursor) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            s->cursor += 5;
            break;
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            s->cursor -= 5;
            break;
        }
    } else if (rpt & 0x80002) {
        switch (s->cursor) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 5:
        case 6:
        case 7:
        case 8:
            s->cursor += 1;
            break;
        case 4:
            s->cursor = 5;
            break;
        case 9:
            s->cursor = 0;
            break;
        }
    } else if (rpt & 0x40001) {
        switch (s->cursor) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 6:
        case 7:
        case 8:
        case 9:
            s->cursor -= 1;
            break;
        case 0:
            s->cursor = 9;
            break;
        case 5:
            s->cursor = 4;
            break;
        }
    }
}
static inline void showRec1(GmGlobalBlockD4* s) {
    s8 idx;
    GmTimeRecord14* r;
    idx = s->course[s->cursor];
    if (idx == 10 || idx == 9) {
        fn_AirRideSelect_DestroySelmapTexts();
    } else {
        r = &gmGetGlobalP()->clearchecker.air_ride_records[0][idx];
        if (r->valid == -1) {
            AirRideSelect_CreateSelmapRaceTimeText(3, 99, 99, 99);
        } else if (r->time / 3600 > 99) {
            AirRideSelect_CreateSelmapRaceTimeText(3, 99, 59, 99);
        } else {
            AirRideSelect_CreateSelmapRaceTimeText(3, r->time / 3600, (r->time / 60) % 60,
                        (s32)(F_860 * (f32)(r->time % 60) / F_864));
        }
    }
}
static inline void showRec2(GmGlobalBlockD4* s) {
    s8 idx;
    GmTimeRecord14* r;
    idx = s->course[s->cursor];
    if (idx == 10 || idx == 9) {
        fn_AirRideSelect_DestroySelmapTexts();
    } else {
        r = &gmGetGlobalP()->clearchecker.air_ride_records[1][idx];
        if (r->valid == -1) {
            AirRideSelect_CreateSelmapLapTimeText(99, 99, 99);
        } else if (r->time / 3600 > 99) {
            AirRideSelect_CreateSelmapLapTimeText(99, 59, 99);
        } else {
            AirRideSelect_CreateSelmapLapTimeText(r->time / 3600, (r->time / 60) % 60,
                        (s32)(F_860 * (f32)(r->time % 60) / F_864));
        }
    }
}

void AirRideSelect_Think(void) {
    GmGlobalBlockD4* s;
    s8 n;
    s8 id;
    s8 old;
    u32 rpt;
    s32 i;
    GmGlobal* g;
    u32 trg;

    g = gmGetGlobalP();
    s = &g->air_ride_course_sel;
    if (g->air_ride_course_sel.loading_leave == 1) {
        if (gmIsBeforeMinorFrame(0x1E) == 1) {
            return;
        }
    } else if (gmIsBeforeMinorFrame(0xC) == 1) {
        return;
    }
    if (gmGetMinorExitTimer() != 0xFFFFFFFF) {
        if (gmTickMinorExitTimer() == 1) {
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    }
    if (s->mode != 0) {
        if (s->ctrl_port == 0) {
            trg = rpt = 0;
            for (i = 0; i < 20; i++) {
                trg |= HSD_PadCopyStatus[(u8)i].trigger;
                rpt |= HSD_PadCopyStatus[(u8)i].repeat;
            }
        } else {
            trg = HSD_PadCopyStatus[(u8)(s->ctrl_port - 1)].trigger;
            rpt = HSD_PadCopyStatus[(u8)(s->ctrl_port - 1)].repeat;
        }
    } else {
        trg = rpt = 0;
        for (i = 0; i < 20; i++) {
            trg |= HSD_PadCopyStatus[(u8)i].trigger;
            rpt |= HSD_PadCopyStatus[(u8)i].repeat;
        }
    }
    if (trg & 0x200) {
        lbaudio_PlayCancelSFX();
        gmStoreDirectionPort(0);
        gmStoreDirection(0x200);
        gmExitMinor();
        return;
    }
    if ((trg & 0x10) && s->mode == 0) {
        lbaudio_PlayKetteiSFX();
        gmStoreDirectionPort(0);
        gmStoreDirection(0x10);
        gmExitMinor();
        return;
    }
    if (s->ctrl_port == 0) {
        trg = rpt = 0;
        for (i = 0; i < 20; i++) {
            trg |= HSD_PadCopyStatus[(u8)i].trigger;
            rpt |= HSD_PadCopyStatus[(u8)i].repeat;
        }
    } else {
        trg = HSD_PadCopyStatus[(u8)(s->ctrl_port - 1)].trigger;
        rpt = HSD_PadCopyStatus[(u8)(s->ctrl_port - 1)].repeat;
    }
    if (trg & 0x1160) {
        id = s->course[s->cursor];
        if (id != 9 && !(s->selectable_mask & (1 << s->cursor))) {
            lbaudio_PlayBeepSFX();
            return;
        }
        lbaudio_PlayKetteiSFX();
        if (id == 9) {
            if (s->selectable_mask == (s->selectable_mask & s->random_mask)) {
                s->random_mask = 0;
            }
            do {
                n = HSD_Randi(9);
                n = (s8)n;
            } while ((s->random_mask & (1 << n)) || !(s->selectable_mask & (1 << n)));
            s->random_mask |= (1 << n);
            id = s->course[n];
            gmSetSelectedStage(-1);
        } else {
            s->random_mask = 0;
            gmSetSelectedStage(s->stage_kind[s->cursor]);
        }
        gmSetAirRideUraBGMPads(getMask());
        gmSetMap(AirRideSelect_GetCourseKind(id));
        gmStoreDirectionPort(0);
        MnLoading_CreateLeaveAnim(3, -1, 0);
        gmSetMinorExitTimer(4);
        return;
    }
    old = s->cursor;
    moveCursor(s, rpt);
    if (old == s->cursor) {
        return;
    }
    lbaudio_PlayCursorSFX();
    AirRideSelect_DeselectSelmapCursor(old);
    AirRideSelect_SelectSelmapCursor(s->cursor, s->course[s->cursor]);
    switch (s->mode) {
    case 0:
        if (s->rule == 0 && s->var_rule_value == 0) {
            AirRideSelect_CreateSelmapRuleText(s->rule, s->stage_kind[s->cursor], s->hitpoint);
        }
        break;
    case 1:
        showRec1(s);
        break;
    case 2:
        showRec2(s);
        break;
    }
}

void AirRideSelect_InitSelectData(void) {
    GmGlobalBlockD4* p = &gmGetGlobalP()->air_ride_course_sel;
    memset(p, 0, sizeof(GmGlobalBlockD4));
    p->cursor = 0;
    p->random_mask = 0;
    p->selectable_mask = 0;
    p->loading_leave = 1;
}

void AirRideSelect_SetLoadingLeave(void) {
    GmGlobal* p = gmGetGlobalP();
    p->air_ride_course_sel.loading_leave = 1;
}

void AirRideSelect_ClearLoadingLeave(void) {
    GmGlobal* p = gmGetGlobalP();
    p->air_ride_course_sel.loading_leave = 0;
}

/* cursor -> course kind; 9 = random, 8 = the course a checklist reward opens */
s8 AirRideSelect_CourseTable[10] = { 0, 5, 2, 3, 1, 4, 6, 7, 8, 9 };

static inline void initNormal(GmGlobalBlockD4* s)
{
    s32 j;
    s->selectable_mask = j = 0;
    for (; j < 10; j++) {
        if (AirRideSelect_CourseTable[j] == 8 && gmIsAirRideCourseUnlocked(8) == 0) {
            AirRideSelect_CreateSelmapCursor(j, 10);
            s->course[j] = 10;
        } else {
            if (AirRideSelect_CourseTable[j] != 9) {
                s->selectable_mask |= 1 << j;
            }
            AirRideSelect_CreateSelmapCursor(j, AirRideSelect_CourseTable[j]);
            s->course[j] = AirRideSelect_CourseTable[j];
        }
    }
}

void AirRideSelect_Init(void)
{
    s8 id;
    GmTimeRecord14* r;
    GmGlobalBlockD4* s;
    s32 i;
    s32 v;

    gmGetGlobalP();
    s = &gmGetGlobalP()->air_ride_course_sel;
    if (gmGetAirRideMode() == 2) {
        lbDvd_RequestGhostData();
        lbDvd_PreloadUpdate();
    }
    if (gmGetAirRideMode() == 0) {
        lbDvd_RequestInputSamples();
        lbDvd_PreloadUpdate();
    }
    s->mode = gmGetAirRideMode();
    mnInitSelmap();
    mnCreateSelmap();
    mnInitSelmapSis();
    if (DbLevel >= 3 &&
        (HSD_PadCopyStatus[0].button & 0x28) == 0x28) {
        s->selectable_mask = 0;
        for (i = 0; i < 10; i++) {
            if (AirRideSelect_CourseTable[i] != 9) {
                s->selectable_mask |= 1 << i;
            }
            AirRideSelect_CreateSelmapCursor(i, AirRideSelect_CourseTable[i]);
            s->course[i] = AirRideSelect_CourseTable[i];
        }
    } else {
        initNormal(s);
    }
    {
        s32 j;
        for (j = 0; j < 10; j++) {
            if (s->course[j] == 9 || s->course[j] == 10) {
                s->stage_kind[j] = -1;
            } else {
                v = AirRideSelect_GetCourseKind(s->course[j]);
                s->stage_kind[j] = stGetLapNum(v);
            }
        }
        s->rule = gmGetAirRideRule();
        if (s->rule == 0) {
            s->var_rule_value = gmGetAirRideLaps();
        } else {
            s->var_rule_value = gmGetAirRideTimeLimit() / 60;
        }
    }
    s->hitpoint = gmGetAirRideHitpoint();
    switch (gmGetAirRideMode()) {
    case 0:
        if (s->rule == 0 && s->var_rule_value == 0) {
            v = s->stage_kind[s->cursor];
        } else {
            v = s->var_rule_value;
        }
        AirRideSelect_CreateSelmapRuleText(s->rule, v, s->hitpoint);
        break;
    case 1:
        id = s->course[s->cursor];
        if (id == 10 || id == 9) {
            fn_AirRideSelect_DestroySelmapTexts();
        } else {
            r = &gmGetGlobalP()->clearchecker.air_ride_records[0][id];
            if (r->valid == -1) {
                AirRideSelect_CreateSelmapRaceTimeText(3, 99, 99, 99);
            } else if (r->time / 3600 > 99) {
                AirRideSelect_CreateSelmapRaceTimeText(3, 99, 59, 99);
            } else {
                AirRideSelect_CreateSelmapRaceTimeText(3, r->time / 3600, (r->time / 60) % 60,
                            (s32)(F_860 * (f32)(r->time % 60) / F_864));
            }
        }
        break;
    case 2:
        id = s->course[s->cursor];
        if (id == 10 || id == 9) {
            fn_AirRideSelect_DestroySelmapTexts();
        } else {
            r = &gmGetGlobalP()->clearchecker.air_ride_records[1][id];
            if (r->valid == -1) {
                AirRideSelect_CreateSelmapLapTimeText(99, 99, 99);
            } else if (r->time / 3600 > 99) {
                AirRideSelect_CreateSelmapLapTimeText(99, 59, 99);
            } else {
                AirRideSelect_CreateSelmapLapTimeText(r->time / 3600, (r->time / 60) % 60,
                            (s32)(F_860 * (f32)(r->time % 60) / F_864));
            }
        }
        break;
    }
    if (lbNetIsLinked() != 0) {
        gmSetAirRideLoserPort(-1);
        s->ctrl_port = 0;
    } else if (s->mode != 0) {
        s->ctrl_port = gmGetAirRideMenuPort() + 1;
    } else if (gmGetAirRideCourseSelect() != 2) {
        gmSetAirRideLoserPort(-1);
        s->ctrl_port = 0;
    } else if (gmGetAirRideLoserPort() != -1) {
        s->ctrl_port = gmGetAirRideLoserPort() + 1;
    } else {
        s->ctrl_port = 0;
    }
    AirRideSelect_SetSelmapSelcursorPort(s->ctrl_port);
    AirRideSelect_InitSelmapSelection(s->cursor, s->course[s->cursor], s->mode);
    if ((s32)s->loading_leave == 1) {
        MnLoading_CreateLeaveAnim(1, -1, 2);
    }
    MainMenu_PlayBGM();
    lbMemCardReqSave();
}

void AirRideSelect_MinorExit(void) {
    gmGetGlobalP();
    mnExitSelmap();
}

void AirRideSelect_MinorThink(void) {
    AirRideSelect_Think();
}
