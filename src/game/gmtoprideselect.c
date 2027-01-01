#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/lbdvd.h"
#include "game/lbmemcard.h"
#include "game/a2d_courseperform.h"
#include "game/mnlib.h"
#include "game/gmscene.h"

extern s8 TopRideSelect_CourseTable[8];

static inline u8 getMask(void) {
    u8 mask = 0;
    s32 i;
    for (i = 0; i < 20; i++) {
        if (HSD_PadCopyStatus[(u8)i].button & 0xC00) {
            mask |= (1 << i);
        }
    }
    return mask;
}

void TopRideSelect_PickRandomCourse(void) {
    GmGlobal* g;
    s8 r;

    g = gmGetGlobalP();
    g->top_ride_course_sel.cursor = 7;
    if ((g->top_ride_course_sel.random_mask & 0x7F) == 0x7F) {
        g->top_ride_course_sel.random_mask = 0;
    }
    do {
        r = HSD_Randi(7);
    } while (g->top_ride_course_sel.random_mask & (1 << r));
    g->top_ride_course_sel.random_mask |= (1 << r);
    gmSetTopRideCourse(TopRideSelect_CourseTable[r]);
    gmSetTopRideCourseLaps(-1);

    gmSetTopRideUraBGMPads(getMask());
}

/* cursor -> course kind; 8 = random */
s8 TopRideSelect_CourseTable[8] = { 0, 1, 2, 3, 4, 5, 6, 8 };

static inline void getTrg2(s8 port, u32* trg) {
    if (port != 0) {
        *trg = HSD_PadCopyStatus[(u8)(port - 1)].trigger;
    } else {
        s32 i;
        *trg = 0;
        for (i = 0; i < 4; i++) {
            *trg |= HSD_PadCopyStatus[i].trigger;
        }
    }
}

static inline void getTrgRpt(s8 port, u32* trg, u32* rpt) {
    if (port != 0) {
        HSD_PadStatus* in = &HSD_PadCopyStatus[(u8)(port - 1)];
        *trg = in->trigger;
        *rpt = in->repeat;
    } else {
        s32 i;
        *trg = 0;
        *rpt = 0;
        for (i = 0; i < 4; i++) {
            *trg |= HSD_PadCopyStatus[i].trigger;
            *rpt |= HSD_PadCopyStatus[i].repeat;
        }
    }
}

static inline void moveCursor(GmGlobalBlockF6* s, u32 rpt) {
    if (rpt & 0x3000C) {
        switch (s->cursor) {
        case 0:
        case 1:
        case 2:
            s->cursor += 4;
            break;
        case 3:
            s->cursor = 0;
            break;
        case 4:
        case 5:
        case 6:
            s->cursor -= 4;
            break;
        case 7:
            s->cursor = 2;
            break;
        case 8:
            break;
        }
    } else if (rpt & 0x80002) {
        switch (s->cursor) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            s->cursor += 1;
            break;
        case 7:
            s->cursor = 0;
            break;
        case 8:
            break;
        }
    } else if (rpt & 0x40001) {
        switch (s->cursor) {
        case 8:
            break;
        case 0:
            s->cursor = 7;
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            s->cursor -= 1;
            break;
        }
    }
}

void TopRideSelect_Think(void) {
    GmGlobal* g;
    GmGlobalBlockF6* s;
    s8 id;
    s8 old;
    u32 t1;
    u32 trg;
    u32 rpt;
    GmTimeRecord10* r;

    g = gmGetGlobalP();
    s = &g->top_ride_course_sel;
    if (g->top_ride_course_sel.loading_leave == 1) {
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
        getTrg2(s->ctrl_port, &t1);
    } else {
        s32 i;
        t1 = 0;
        for (i = 0; i < 4; i++) {
            t1 |= HSD_PadCopyStatus[i].trigger;
        }
    }
    if (t1 & 0x200) {
        lbaudio_PlayCancelSFX();
        gmStoreDirectionPort(0);
        gmStoreDirection(0x200);
        gmExitMinor();
        return;
    }
    if ((t1 & 0x10) && s->mode == 0) {
        lbaudio_PlayKetteiSFX();
        gmStoreDirectionPort(0);
        gmStoreDirection(0x10);
        gmExitMinor();
        return;
    }
    getTrgRpt(s->ctrl_port, &trg, &rpt);
    if (trg & 0x1160) {
        lbaudio_PlayKetteiSFX();
        id = TopRideSelect_CourseTable[s->cursor];
        if (id == 8) {
            s32 n;
            if ((s->random_mask & 0x7F) == 0x7F) {
                s->random_mask = 0;
            }
            do {
                n = HSD_Randi(7);
            } while (s->random_mask & (1 << n));
            s->random_mask |= (1 << n);
            id = TopRideSelect_CourseTable[n];
            gmSetTopRideCourse(id);
            gmSetTopRideCourseLaps(-1);
        } else {
            s->random_mask = 0;
            gmSetTopRideCourseLaps(s->course_laps[s->cursor]);
        }
        gmSetTopRideUraBGMPads(getMask());
        gmSetTopRideCourse(id);
        gmStoreDirectionPort(0);
        MnLoading_CreateLeaveAnim(4, -1, 0);
        gmSetMinorExitTimer(4);
        return;
    }
    old = s->cursor;
    moveCursor(s, rpt);
    if (old == s->cursor) {
        return;
    }
    lbaudio_PlayCursorSFX();
    TopRideSelect_DeselectSelmapCursorm2d(old);
    TopRideSelect_SelectSelmapCursorm2d(s->cursor, TopRideSelect_CourseTable[s->cursor]);
    switch (s->mode) {
    case 0:
        if (s->laps == 0) {
            TopRideSelect_CreateSelmap2dRuleText(s->course_laps[s->cursor], s->camera_kind);
        }
        break;
    case 1:
        id = TopRideSelect_CourseTable[s->cursor];
        if (id == 8) {
            fn_TopRideSelect_DestroySelmap2dTexts();
            break;
        }
        r = &gmGetGlobalP()->clearchecker.top_ride_records[0][id];
        if (r->valid == -1) {
            TopRideSelect_CreateSelmap2dRaceTimeText(5, 99, 99, 99);
        } else if (r->time / 3600 > 99) {
            TopRideSelect_CreateSelmap2dRaceTimeText(5, 99, 59, 99);
        } else {
            TopRideSelect_CreateSelmap2dRaceTimeText(5, r->time / 3600, (r->time / 60) % 60,
                        (s32)(99.0f * (f32)(r->time % 60) / 59.0f));
        }
        break;
    case 2:
        id = TopRideSelect_CourseTable[s->cursor];
        if (id == 8) {
            fn_TopRideSelect_DestroySelmap2dTexts();
            break;
        }
        r = &gmGetGlobalP()->clearchecker.top_ride_records[1][id];
        if (r->valid == -1) {
            TopRideSelect_CreateSelmap2dLapTimeText(99, 99, 99);
        } else if (r->time / 3600 > 99) {
            TopRideSelect_CreateSelmap2dLapTimeText(99, 59, 99);
        } else {
            TopRideSelect_CreateSelmap2dLapTimeText(r->time / 3600, (r->time / 60) % 60,
                        (s32)(99.0f * (f32)(r->time % 60) / 59.0f));
        }
        break;
    }
}

void TopRideSelect_InitSelectData(void) {
    GmGlobalBlockF6* p = &gmGetGlobalP()->top_ride_course_sel;
    memset(p, 0, sizeof(GmGlobalBlockF6));
    p->cursor = 0;
    p->random_mask = 0;
    p->loading_leave = 1;
}

void TopRideSelect_SetLoadingLeave(void) {
    GmGlobal* p = gmGetGlobalP();
    p->top_ride_course_sel.loading_leave = 1;
}

void TopRideSelect_ClearLoadingLeave(void) {
    GmGlobal* p = gmGetGlobalP();
    p->top_ride_course_sel.loading_leave = 0;
}

void TopRideSelect_MinorLoad(void) {
    s8 id;
    s32 i;
    GmTimeRecord10* r;
    s8* p;
    s32 v;

    GmGlobalBlockF6* st = &gmGetGlobalP()->top_ride_course_sel;
    st->mode = gmGetTopRideMode();
    mnInitSelmapm2d();
    mnCreateSelmapm2d();
    mnInitSelmapm2dSis();
    for (i = 0; i < 8; i++) {
        TopRideSelect_CreateSelmapCursorm2d(i, TopRideSelect_CourseTable[i]);
    }
    {
        s32 j;
        for (j = 0; j < 8; j++) {
            if (TopRideSelect_CourseTable[j] == 8) {
                st->course_laps[j] = -1;
            } else {
                st->course_laps[j] = CourseBgDesc_GetLapNum(TopRideSelect_CourseTable[j]);
            }
        }
        st->laps = gmGetTopRideLaps();
    }
    st->camera_kind = gmGetTopRideCameraKind();
    switch (gmGetTopRideMode()) {
    case 0:
        if (!(st->laps == 0)) {
            v = st->laps;
        } else {
            v = st->course_laps[st->cursor];
        }
        TopRideSelect_CreateSelmap2dRuleText(v, st->camera_kind);
        break;
    case 1:
        id = TopRideSelect_CourseTable[st->cursor];
        if (id == 8) {
            fn_TopRideSelect_DestroySelmap2dTexts();
        } else {
            r = &gmGetGlobalP()->clearchecker.top_ride_records[0][id];
            if (r->valid == -1) {
                TopRideSelect_CreateSelmap2dRaceTimeText(5, 99, 99, 99);
            } else if (r->time / 3600 > 99) {
                TopRideSelect_CreateSelmap2dRaceTimeText(5, 99, 59, 99);
            } else {
                TopRideSelect_CreateSelmap2dRaceTimeText(5, r->time / 3600, (r->time / 60) % 60,
                            (s32)(99.0f * (f32)(r->time % 60) / 59.0f));
            }
        }
        break;
    case 2:
        id = TopRideSelect_CourseTable[st->cursor];
        if (id == 8) {
            fn_TopRideSelect_DestroySelmap2dTexts();
        } else {
            GmTimeRecord10* rec = &gmGetGlobalP()->clearchecker.top_ride_records[1][id];
            if (rec->valid == -1) {
                TopRideSelect_CreateSelmap2dLapTimeText(99, 99, 99);
            } else if (rec->time / 3600 > 99) {
                TopRideSelect_CreateSelmap2dLapTimeText(99, 59, 99);
            } else {
                TopRideSelect_CreateSelmap2dLapTimeText(rec->time / 3600, (rec->time / 60) % 60,
                            (s32)(99.0f * (f32)(rec->time % 60) / 59.0f));
            }
        }
        break;
    }
    if (st->mode != 0) {
        st->ctrl_port = gmGetTopRideMenuPort() + 1;
    } else if (gmGetTopRideCourseSelect() != 2) {
        gmSetTopRideLoserPort(-1);
        st->ctrl_port = 0;
    } else if (gmGetTopRideLoserPort() != -1) {
        st->ctrl_port = gmGetTopRideLoserPort() + 1;
    } else {
        st->ctrl_port = 0;
    }
    TopRideSelect_SetSelmapSelcursorm2dPort(st->ctrl_port);
    TopRideSelect_InitSelmapSelection(st->cursor, TopRideSelect_CourseTable[st->cursor], st->mode);
    if (st->loading_leave == 1) {
        MnLoading_CreateLeaveAnim(2, -1, 2);
    }
    MainMenu_PlayBGM();
    lbMemCardReqSave();
    {
        PreloadScene* o = lbDvd_GetPreloadCacheScene();
        o->is_heap_persistent[2] = 1;
    }
    lbDvd_PreloadUpdate();
}

void TopRideSelect_MinorExit(void) {
    gmGetGlobalP();
    mnExitSelmapm2d();
}

void TopRideSelect_MinorThink(void) {
    TopRideSelect_Think();
}
