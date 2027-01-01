#include "types.h"
#include "msl/string.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/gmscene.h"
#include "game/lbmemcard.h"
#include "game/mnlib.h"
#include "game/mnbestrapbg.h"
#include "game/mnbestrapsicon.h"

void Sboard_InputThink(void) {
    GmGlobal* g = gmGetGlobalP();
    s32 changed = 0;
    u64 pressed = Pad_GetRepeat(0x14);
    u64 held = Pad_GetDown(0x14);
    s32 id;

    if (gmGetCurrentMajor() != 3) {
        if (held & 0x1F60) {
            lbaudio_PlayKetteiSFX();
            gmSetNextMinor(-1);
            gmExitMinor();
            return;
        }
    } else {
        if (held & 0x80522) {
            lbaudio_PlaySFXFullVolume(SFX_info_cck_move);
            id = gmGetCurrentMinor() + 1;
            gmSetNextMinor(id > 0x25 ? 0x23 : id);
            gmExitMinor();
            return;
        }
        if (held & 0x40841) {
            lbaudio_PlaySFXFullVolume(SFX_info_cck_move);
            id = gmGetCurrentMinor() - 1;
            gmSetNextMinor(id < 0x23 ? 0x25 : id);
            gmExitMinor();
            return;
        }
    }
    if (pressed & 0x10008) {
        if (g->sboard_more_up != 0) {
            lbaudio_PlayCursorSFX();
            changed = 1;
            g->sboard_scroll--;
        }
    } else if (pressed & 0x20004) {
        if (g->sboard_more_down != 0) {
            lbaudio_PlayCursorSFX();
            changed = 1;
            g->sboard_scroll++;
        }
    }
    if (changed) {
        Sboard_UpdateRecords();
        Sboard_UpdateScrollArrows();
    }
    if (held & 0x200) {
        lbaudio_PlayCancelSFX();
        gmSetNextMinor(-1);
        gmExitMinor();
    }
}

void Sboard_MinorExit(void) {
    s32 i;

    switch (gmGetGlobalP()->sboard_kind) {
    case 0:
        for (i = 0; i <= 8; i++) {
            gmClearAirRideNewRecord(4, i);
            gmClearAirRideNewRecord(3, i);
        }
        break;
    case 1:
        for (i = 0; i <= 6; i++) {
            gmClearTopRideNewRecord(4, i);
            gmClearTopRideNewRecord(3, i);
        }
        break;
    case 2:
        for (i = 0; i <= 0x17; i++) {
            gmClearStadiumNewRecord(i);
        }
        break;
    }
    mnExitSboard();
}

void Sboard_MinorThink(void) {
    Sboard_InputThink();
}

void SboardAirRide_MinorLoad(void) {
    GmGlobal* g1 = gmGetGlobalP();
    GmGlobal* g2 = gmGetGlobalP();
    memset(&gmGetGlobalP()->sboard_kind, 0, 0xC);
    mnInitSboard();
    mnCreateBestrap();
    g2->sboard_scroll = 0;
    g2->sboard_more_up = 0;
    g2->sboard_more_down = 0;
    if (gmGetCurrentMajor() != 3) {
        fn_mnbestrapbg_SetSboardBgSubtitlePairVisible(0);
    } else {
        fn_mnbestrapbg_SetSboardBgSubtitlePairVisible(1);
    }
    g1->sboard_kind = 0;
    mnBestrapBgSetKind(g1->sboard_kind);
    Sboard_UpdateRecords();
    Sboard_UpdateScrollArrows();
    lbMemCardReqSave();
}

void SboardTopRide_MinorLoad(void) {
    GmGlobal* g1 = gmGetGlobalP();
    GmGlobal* g2 = gmGetGlobalP();
    memset(&gmGetGlobalP()->sboard_kind, 0, 0xC);
    mnInitSboard();
    mnCreateBestrap();
    g2->sboard_scroll = 0;
    g2->sboard_more_up = 0;
    g2->sboard_more_down = 0;
    if (gmGetCurrentMajor() != 3) {
        fn_mnbestrapbg_SetSboardBgSubtitlePairVisible(0);
    } else {
        fn_mnbestrapbg_SetSboardBgSubtitlePairVisible(1);
    }
    g1->sboard_kind = 1;
    mnBestrapBgSetKind(g1->sboard_kind);
    Sboard_UpdateRecords();
    Sboard_UpdateScrollArrows();
    lbMemCardReqSave();
}

void SboardStadium_MinorLoad(void) {
    GmGlobal* g2 = gmGetGlobalP();
    GmGlobal* g = gmGetGlobalP();

    memset(&gmGetGlobalP()->sboard_kind, 0, 0xC);
    mnInitSboard();
    mnCreateBestrap();
    g->sboard_scroll = 0;
    g->sboard_more_up = 0;
    g->sboard_more_down = 0;
    if (gmGetCurrentMajor() != 3) {
        fn_mnbestrapbg_SetSboardBgSubtitlePairVisible(0);
    } else {
        fn_mnbestrapbg_SetSboardBgSubtitlePairVisible(1);
    }
    g2->sboard_kind = 2;
    mnBestrapBgSetKind(g2->sboard_kind);
    SboardStadium_InitScroll();
    Sboard_UpdateRecords();
    Sboard_UpdateScrollArrows();
    lbMemCardReqSave();
}

void Sboard_UpdateRecords(void) {
    switch (gmGetGlobalP()->sboard_kind) {
    case 0:
        SboardAirRide_UpdateRecords();
        return;
    case 1:
        SboardTopRide_UpdateRecords();
        return;
    case 2:
        SboardStadium_UpdateRecords();
        return;
    }
}

void Sboard_UpdateScrollArrows(void) {
    GmGlobal* p = gmGetGlobalP();
    mnbestrapbg_SetSboardBgArrowsVisible(p->sboard_more_up, p->sboard_more_down);
}

s8 var_SboardAirRide_CourseOrder[] = { 0, 5, 2, 3, 1, 4, 6, 7, 8, 0, 0, 0, 0, 0, 0, 0 };

void SboardAirRide_UpdateRecords(void) {
    GmRecordDate p1;
    GmRecordDate p2;
    GmTimeRecord14* tbl;
    GmTimeRecord14* e;
    s8 b;
    GmGlobal* g;
    s8 j;
    s32 i;

    g = gmGetGlobalP();
    tbl = gmGetAirRideRecords();
    g->sboard_more_up = 0;
    j = 0;
    g->sboard_more_down = 0;
    for (i = 0; i < 9 && j <= 8; j++) {
        b = var_SboardAirRide_CourseOrder[j];
        if ((b != 8 ? 1 : gmIsAirRideCourseUnlocked(8)) != 0) {
            mnBestrapNumSetVisible(i, 3, 1);
            mnBestrapSnameDisp(i, g->sboard_kind, b);
            e = &tbl[(s8)b];
            p1 = e->date;
            mnBestrapNumSetDate(i, 2, &p1);
            if (e->new_record != 0) {
                mnBestrapNumSetNewRecord(i, 2, 1);
            } else {
                mnBestrapNumSetNewRecord(i, 2, 0);
            }
            if (e->valid == 0) {
                mnBestrapSiconSetMachine(i, 2, g->sboard_kind, e->is_bike, e->machine_kind);
            } else {
                mnBestrapSiconSetMachine(i, 2, g->sboard_kind, -1, -1);
            }
            mnBestrapKiconSetRider(i, 2, g->sboard_kind, e->valid, e->color);
            mnCreateRecordValueTextForLineSide(i, 2, 0, e->time, 0.0f);
            p2 = e[9].date;
            mnBestrapNumSetDate(i, 1, &p2);
            if (e[9].new_record != 0) {
                mnBestrapNumSetNewRecord(i, 1, 1);
            } else {
                mnBestrapNumSetNewRecord(i, 1, 0);
            }
            if (e[9].valid == 0) {
                mnBestrapSiconSetMachine(i, 1, g->sboard_kind, e[9].is_bike, e[9].machine_kind);
            } else {
                mnBestrapSiconSetMachine(i, 1, g->sboard_kind, -1, -1);
            }
            mnBestrapKiconSetRider(i, 1, g->sboard_kind, e[9].valid, e[9].color);
            mnCreateRecordValueTextForLineSide(i, 1, 0, e[9].time, 0.0f);
            i++;
        }
    }
    for (; i < 9; i++) {
        mnBestrapNumSetVisible(i, 3, 0);
        mnBestrapSiconSetVisible(i, 3, 0);
        mnBestrapKiconSetVisible(i, 3, 0);
    }
}

void SboardTopRide_UpdateRecords(void) {
    GmRecordDate p1;
    GmRecordDate p2;
    GmGlobal* g;
    GmTimeRecord10* e;
    s8 j;
    s32 i;

    g = gmGetGlobalP();
    e = gmGetTopRideRecords();
    g->sboard_more_up = 0;
    j = 0;
    i = 0;
    g->sboard_more_down = 0;
    for (; i < 9 && j <= 6; i++, e++, j++) {
        mnBestrapNumSetVisible(i, 3, 1);
        mnBestrapSnameDisp(i, g->sboard_kind, j);
        p1 = e->date;
        mnBestrapNumSetDate(i, 2, &p1);
        if (e->new_record != 0) {
            mnBestrapNumSetNewRecord(i, 2, 1);
        } else {
            mnBestrapNumSetNewRecord(i, 2, 0);
        }
        mnBestrapSiconSetMachine(i, 2, g->sboard_kind, -1, e->valid);
        mnBestrapKiconSetRider(i, 2, g->sboard_kind, 0, e->color);
        mnCreateRecordValueTextForLineSide(i, 2, 0, e->time, 0.0f);
        p2 = e[8].date;
        mnBestrapNumSetDate(i, 1, &p2);
        if (e[8].new_record != 0) {
            mnBestrapNumSetNewRecord(i, 1, 1);
        } else {
            mnBestrapNumSetNewRecord(i, 1, 0);
        }
        mnBestrapSiconSetMachine(i, 1, g->sboard_kind, -1, e[8].valid);
        mnBestrapKiconSetRider(i, 1, g->sboard_kind, 0, e[8].color);
        mnCreateRecordValueTextForLineSide(i, 1, 0, e[8].time, 0.0f);
    }
    for (; i < 9; i++) {
        mnBestrapNumSetVisible(i, 3, 0);
        mnBestrapSiconSetVisible(i, 3, 0);
        mnBestrapKiconSetVisible(i, 3, 0);
    }
}

static inline s32 countAll(void) {
    s32 i;
    s32 c = 0;
    for (i = 0; i <= 0x17; i++) {
        if (gmIsStadiumAvailable(i) != 0) {
            c++;
        }
    }
    return c;
}

static inline s32 countUpTo(s32 n) {
    s32 i;
    s32 c = 0;
    if (n > 0x17) {
        return c;
    }
    for (i = 0; i <= n; i++) {
        if (gmIsStadiumAvailable(i) != 0) {
            c++;
        }
    }
    return c;
}

void SboardStadium_InitScroll(void) {
    GmGlobal* g;
    s32 total;
    s32 n;
    s32 cnt;

    g = gmGetGlobalP();
    if (gmGetCurrentMajor() != 3) {
        n = gmGetCurrentStadiumKind();
        total = countAll();
        cnt = countUpTo(n);
        if (total <= 9) {
            g->sboard_scroll = 0;
        }
        if (cnt <= 5) {
            g->sboard_scroll = 0;
        } else if (cnt >= total - 4) {
            g->sboard_scroll = total - 9;
        } else {
            g->sboard_scroll = cnt - 5;
        }
    }
}

void SboardStadium_UpdateRecords(void) {
    GmRecordDate p1;
    GmGlobal* g;
    GmStadiumRecord* e;
    s8 j;
    s32 i;
    s32 skip;
    s8 k;

    g = gmGetGlobalP();
    e = gmGetStadiumRecords();
    j = 0;
    skip = g->sboard_scroll;
    g->sboard_more_up = 0;
    i = 0;
    g->sboard_more_down = 0;
    for (; i < 9 && j <= 0x17; e++, j++) {
        if (gmIsStadiumAvailable(j) != 0) {
            if (skip > 0) {
                skip--;
                g->sboard_more_up = 1;
            } else {
                mnBestrapNumSetVisible(i, 2, 0);
                mnBestrapNumSetVisible(i, 1, 1);
                mnBestrapSnameDisp(i, g->sboard_kind, j);
                p1 = e->date;
                mnBestrapNumSetDate(i, 1, &p1);
                if (e->new_record != 0) {
                    mnBestrapNumSetNewRecord(i, 1, 1);
                } else {
                    mnBestrapNumSetNewRecord(i, 1, 0);
                }
                if (e->valid == 0) {
                    mnBestrapSiconSetMachine(i, 1, g->sboard_kind, e->is_bike, e->machine_kind);
                } else {
                    mnBestrapSiconSetMachine(i, 1, g->sboard_kind, -1, -1);
                }
                mnBestrapKiconSetRider(i, 1, g->sboard_kind, e->valid, e->color);
                mnBestrapSiconSetVisible(i, 2, 0);
                mnBestrapKiconSetVisible(i, 2, 0);
                k = gmGetStadiumResultKind(j);
                switch (k) {
                case -1:
                    break;
                case 0:
                    mnCreateRecordValueTextForLineSide(i, 1, k, e->value.i, 0.0f);
                    break;
                case 1:
                case 2:
                case 3:
                    mnCreateRecordValueTextForLineSide(i, 1, k, 0, e->value.f);
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                    mnCreateRecordValueTextForLineSide(i, 1, k, e->value.i, 0.0f);
                    break;
                }
                i++;
            }
        }
    }
    for (; j <= 0x17; j++) {
        if (gmIsStadiumAvailable(j) != 0) {
            g->sboard_more_down = 1;
            break;
        }
    }
    for (; i < 9; i++) {
        mnBestrapNumSetVisible(i, 3, 0);
        mnBestrapSiconSetVisible(i, 3, 0);
        mnBestrapKiconSetVisible(i, 3, 0);
    }
}
