#include "types.h"
#include "msl/string.h"
#include "dolphin/os.h"
#include "game/gmglobal.h"
#include "game/lbnet.h"
#include "game/mnmenu.h"
#include "game/gmscene.h"

GmTimeRecord14* gmGetAirRideRecords(void) {
    return gmGetClearcheckerP()->air_ride_records[0];
}

GmTimeRecord10* gmGetTopRideRecords(void) {
    return gmGetClearcheckerP()->top_ride_records[0];
}

GmStadiumRecord* gmGetStadiumRecords(void) {
    return gmGetClearcheckerP()->stadium_records;
}

void gmClearAirRideRecords(void) {
    GmTimeRecord14* p = gmGetClearcheckerP()->air_ride_records[0];
    s32 i;
    memset(p, 0, 0x168);
    for (i = 0; i < 9; i++) {
        p[i].valid = -1;
        p[i].is_bike = -1;
        p[i].machine_kind = 0x13;
        p[i].color = -1;
        p[i].new_record = 0;
        p[i].time = 0;
        p[i].date.sec = 0;
        p[i].date.min = 0;
        p[i].date.hour = 0;
        p[i].date.mday = 0;
        p[i].date.mon = 0;
        p[i].date.year = 0;
    }
    for (i = 0; i < 9; i++) {
        p[i + 9].valid = -1;
        p[i + 9].is_bike = -1;
        p[i + 9].machine_kind = 0x13;
        p[i + 9].color = -1;
        p[i + 9].new_record = 0;
        p[i + 9].time = 0;
        p[i + 9].date.sec = 0;
        p[i + 9].date.min = 0;
        p[i + 9].date.hour = 0;
        p[i + 9].date.mday = 0;
        p[i + 9].date.mon = 0;
        p[i + 9].date.year = 0;
    }
}

void gmClearTopRideRecords(void) {
    GmTimeRecord10 (*t)[8] = gmGetClearcheckerP()->top_ride_records;
    s32 i;
    memset(t, 0, 0x100);
    for (i = 0; i < 8; i++) {
        t[0][i].valid = -1;
        t[0][i].color = -1;
        t[0][i].new_record = 0;
        t[0][i].time = 0;
        t[0][i].date.sec = 0;
        t[0][i].date.min = 0;
        t[0][i].date.hour = 0;
        t[0][i].date.mday = 0;
        t[0][i].date.mon = 0;
        t[0][i].date.year = 0;
    }
    for (i = 0; i < 8; i++) {
        t[1][i].valid = -1;
        t[1][i].color = -1;
        t[0][i].new_record = 0;
        t[1][i].time = 0;
        t[1][i].date.sec = 0;
        t[1][i].date.min = 0;
        t[1][i].date.hour = 0;
        t[1][i].date.mday = 0;
        t[1][i].date.mon = 0;
        t[1][i].date.year = 0;
    }
}

void gmClearStadiumRecords(void) {
    GmStadiumRecord* p = gmGetClearcheckerP()->stadium_records;
    s32 i;
    memset(p, 0, 0x1E0);
    for (i = 0; i < 24; i++) {
        p[i].valid = -1;
        p[i].is_bike = -1;
        p[i].machine_kind = 0x13;
        p[i].color = -1;
        p[i].kind = -1;
        p[i].new_record = 0;
        p[i].value.i = 0;
        p[i].date.sec = 0;
        p[i].date.min = 0;
        p[i].date.hour = 0;
        p[i].date.mday = 0;
        p[i].date.mon = 0;
        p[i].date.year = 0;
    }
}

s32 gmGetAirRideRecord(s32 kind, s32 idx, GmTimeRecord14* out) {
    GmTimeRecord14 (*t)[9] = gmGetClearcheckerP()->air_ride_records;
    if (kind == 4) {
        GmTimeRecord14* e = &t[0][idx];
        if (e->valid == -1) {
            return 0;
        }
        *out = *e;
    } else {
        GmTimeRecord14* e = &t[0][idx];
        if (e[9].valid == -1) {
            return 0;
        }
        *out = e[9];
    }
    return 1;
}

void gmClearAirRideNewRecord(s32 kind, s32 idx) {
    GmTimeRecord14 (*p)[9] = gmGetClearcheckerP()->air_ride_records;
    if (kind == 4) {
        p[0][idx].new_record = 0;
    } else {
        p[1][idx].new_record = 0;
    }
}

static inline s32 setAirRideRecord(s32 kind, s32 idx, GmTimeRecord14* r) {
    GmTimeRecord14 (*t)[9] = gmGetClearcheckerP()->air_ride_records;
    if (kind == 4) {
        if (t[0][idx].valid == -1) {
            t[0][idx] = *r;
            t[0][idx].new_record = 1;
            return 1;
        }
        if (r->time <= t[0][idx].time) {
            t[0][idx] = *r;
            t[0][idx].new_record = 1;
            return 1;
        }
    } else {
        if (t[1][idx].valid == -1) {
            t[1][idx] = *r;
            t[1][idx].new_record = 1;
            return 1;
        }
        if (r->time <= t[1][idx].time) {
            t[1][idx] = *r;
            t[1][idx].new_record = 1;
            return 1;
        }
    }
    return 0;
}

s32 gmUpdateAirRideRecords(void) {
    GmTimeRecord14 r;
    s32 idx;
    GmGlobalEntryAC8* src;
    GmRaceResult* res;
    s32 kind;
    s32 result;
    s32 i;
    GmGlobal* g;

    g = gmGetGlobalP();
    src = g->ply_desc;
    res = &g->race_result;
    gmGetClearcheckerP();
    if (gmGetCurrentAirRideMode() != 1 && gmGetCurrentAirRideMode() != 2) {
        return 0;
    }
    if ((s32)lbNetIsLinked() != 0) {
        return 0;
    }
    if (gmGetGameTempo() != 1) {
        return 0;
    }
    result = 0;
    if (gmGetRule() == 4) {
        kind = 4;
    } else if (gmGetRule() == 3) {
        kind = 3;
    }
    idx = gmGetMap();
    for (i = 0; i < 4; i++) {
        if (src[i].p_kind == 0 && res->finished[i] == 0 &&
            (gmGetCurrentAirRideMode() != 1 || res->goal[i] != 0)) {
            r.valid = src[i].rider_kind;
            r.is_bike = src[i].is_bike;
            r.machine_kind = src[i].machine_kind;
            r.color = src[i].color;
            r.date.sec = res->cal[i].sec;
            r.date.min = res->cal[i].min;
            r.date.hour = res->cal[i].hour;
            r.date.mday = res->cal[i].mday;
            r.date.mon = res->cal[i].mon + 1;
            r.date.year = res->cal[i].year;
            if (gmGetCurrentAirRideMode() == 1) {
                r.time = res->time[i];
            } else if (gmGetCurrentAirRideMode() == 2) {
                r.time = res->best_lap[i];
            }
            if (r.time != 0) {
                if (r.time >= 360000) {
                    r.time = 359999;
                }
                result |= setAirRideRecord(kind, idx, &r);
            }
        }
    }
    return result;
}

s32 gmGetTopRideRecord(s32 kind, s32 i, GmTimeRecord10* out) {
    GmTimeRecord10* p = gmGetClearcheckerP()->top_ride_records[0];
    if (kind == 4) {
        if (p[i].valid == -1) {
            return 0;
        }
        *out = p[i];
    } else {
        if (p[i + 8].valid == -1) {
            return 0;
        }
        *out = p[i + 8];
    }
    return 1;
}

void gmClearTopRideNewRecord(s32 kind, s32 i) {
    GmTimeRecord10 (*t)[8] = gmGetClearcheckerP()->top_ride_records;
    if (kind == 4) {
        t[0][i].new_record = 0;
    } else {
        t[1][i].new_record = 0;
    }
}

/* s8 as the target code needs (the u8 definitions in a shared prototype change the compares / idx extension) */

static inline s32 setTopRideRecord(s32 kind, s32 idx, GmTimeRecord10* r) {
    GmTimeRecord10 (*t)[8] = gmGetClearcheckerP()->top_ride_records;
    if (kind == 4) {
        if (t[0][idx].valid == -1) {
            t[0][idx] = *r;
            t[0][idx].new_record = 1;
            return 1;
        }
        if (r->time <= t[0][idx].time) {
            t[0][idx] = *r;
            t[0][idx].new_record = 1;
            return 1;
        }
    } else {
        if (t[1][idx].valid == -1) {
            t[1][idx] = *r;
            t[1][idx].new_record = 1;
            return 1;
        }
        if (r->time <= t[1][idx].time) {
            t[1][idx] = *r;
            t[1][idx].new_record = 1;
            return 1;
        }
    }
    return 0;
}

s32 gmUpdateTopRideRecords(void) {
    GmTimeRecord10 r;
    OSCalendarTime td;
    s32 kind;
    s32 result;
    s32 i;
    s32 idx;
    RaceInfo* p;

    (u8*)gmGetGlobalP();
    gmGetClearcheckerP();
    if (gmGetCurrentTopRideMode() != 1 && gmGetCurrentTopRideMode() != 2) {
        return 0;
    }
    if ((s32)lbNetIsLinked() != 0) {
        return 0;
    }
    result = 0;
    if (gmGetCurrentTopRideMode() == 1) {
        kind = 4;
    } else if (gmGetCurrentTopRideMode() == 2) {
        kind = 3;
    }
    idx = gmGetTopRideCourse();
    for (i = 0; i < 4; i++) {
        if (gmGetTopRidePlayerKind(i) != 0) {
            continue;
        }
        p = &gmGetGlobalP()->race_info;
        if (gmGetCurrentTopRideMode() != 1 || p->result.finished[i] != 0) {
            r.valid = gmGetTopRideMachine(i);
            r.color = gmGetTopRideColor(i);
            OSTicksToCalendarTime(gmGetTopRideRecordDate(), (OSCalendarTime*)&td);
            r.date.sec = td.sec;
            r.date.min = td.min;
            r.date.hour = td.hour;
            r.date.mday = td.mday;
            r.date.mon = td.mon + 1;
            r.date.year = td.year;
            if (gmGetCurrentTopRideMode() == 1) {
                r.time = gmGetTopRideRaceFrames(i);
            } else if (gmGetCurrentTopRideMode() == 2) {
                r.time = gmGetTopRideCourseRecord();
            }
            if (r.time != 0) {
                if (r.time >= 360000) {
                    r.time = 359999;
                }
                result |= setTopRideRecord(kind, idx, &r);
            }
        }
    }
    return result;
}

void gmClearStadiumNewRecord(s32 i) {
    GmClearchecker* p = gmGetClearcheckerP();
    p->stadium_records[i].new_record = 0;
}

static inline s32 setStadiumRecord(s32 kind, s32 idx, GmStadiumRecord* r) {
    /* idx is the record's byte offset (idx * 0x14 is computed once, right after gmGetCurrentStadiumKind) */
    GmStadiumRecord* p = (GmStadiumRecord*)((u8*)gmGetClearcheckerP()->stadium_records + idx);
    if (p->valid == -1) {
        *p = *r;
        p->new_record = 1;
        return 1;
    }
    switch (kind) {
    case 0:
        if (r->value.i <= p->value.i) {
            *p = *r;
            p->new_record = 1;
            return 1;
        }
        break;
    case 1:
        if (r->value.i >= p->value.i) {
            *p = *r;
            p->new_record = 1;
            return 1;
        }
        break;
    case 2:
        if (r->value.f >= p->value.f) {
            *p = *r;
            p->new_record = 1;
            return 1;
        }
        break;
    }
    return 0;
}

s32 gmUpdateStadiumRecord(void) {
    GmStadiumRecord r;
    s32 idx;
    GmGlobalEntryAC8* src;
    GmRaceResult* res;
    s32 kind;
    s32 result;
    s32 i;
    GmGlobal* g;

    g = gmGetGlobalP();
    src = g->ply_desc;
    res = &g->race_result;
    gmGetClearcheckerP();
    if (gmGetCurrentCityMode() != 1) {
        return 0;
    }
    if ((s32)lbNetIsLinked() != 0) {
        return 0;
    }
    if (gmGetGameTempo() != 1) {
        return 0;
    }
    result = 0;
    switch (gmGetRule()) {
    case 7:
    case 15:
    case 18:
        kind = 0;
        break;
    case 9:
    case 13:
    case 14:
        kind = 1;
        break;
    case 8:
    case 11:
        kind = 2;
        break;
    }
    idx = gmGetCurrentStadiumKind() * 0x14;
    for (i = 0; i < 4; i++) {
        if (src[i].p_kind == 0 && res->finished[i] == 0 &&
            (kind != 0 || res->goal[i] != 0)) {
            r.valid = src[i].rider_kind;
            r.is_bike = src[i].is_bike;
            r.machine_kind = src[i].machine_kind;
            r.color = src[i].color;
            r.kind = kind;
            r.date.sec = res->cal[i].sec;
            r.date.min = res->cal[i].min;
            r.date.hour = res->cal[i].hour;
            r.date.mday = res->cal[i].mday;
            r.date.mon = res->cal[i].mon + 1;
            r.date.year = res->cal[i].year;
            switch (kind) {
            case 0:
                r.value.i = res->time[i];
                break;
            case 1:
                r.value.i = res->score[i];
                break;
            case 2:
                r.value.f = res->dist[i];
                break;
            }
            if (kind == 0) {
                if (r.value.i == 0) {
                    continue;
                }
                if (r.value.i >= 360000) {
                    r.value.i = 359999;
                }
            }
            result |= setStadiumRecord(kind, idx, &r);
        }
    }
    return result;
}

void fn_80042570(void) {
    gmGetGlobalP();
}

void fn_80042590(void) {
    gmGetGlobalP();
}

void fn_800425B0(void) {
    gmGetGlobalP();
}

void fn_800425D0(void) {
    gmGetGlobalP();
}
