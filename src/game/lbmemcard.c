#include "types.h"
#include "msl/string.h"
#include "msl/stdio.h"
#include "msl/runtime.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "game/gcpmemcard.h"
#include "game/lbmemcard.h"
#include "game/lbarchive.h"
#include "game/lbnet.h"
#include "game/gmglobal.h"
#include "game/mnmenu.h"
#include "game/lbdvd.h"

u32 lbMemCardGetLastResult(void) {
    return gcpmemcard_GetLastResult();
}

McEntry lbMemCardEntries[3] = {
    { 0, 0, 0 },
    { 0, 3, 0 },
    { 0, 3, 0 },
};
McIcon lbMemCardIcon = {
    2, 0, { 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 3, 3, 2, 3 },
};
McDesc lbMemCardDesc = {
    "カービィのエアライド            ",
    "セーブデータ",
    "KA030621_0100_T030529_2154",
    lbMemCardEntries,
    &lbMemCardIcon,
};
MemcardUnk lbMemCardState;

#define OS_TIMER_CLOCK (*(u32*)0x800000F8 / 4)

s32 lbMemCardNeedsCheck(void) {
    s32 r = 0;
    if (lbMemCardGetSlotProbeChanged() != 0) {
        r = 1;
    }
    if (lbMemCardState.save_status != 0 && lbMemCardState.save_status != 4) {
        r = 1;
    }
    if (r != 0) {
        strcpy(lbMemCardDesc.title, lbMemCardState.save_name);
    }
    return r;
}

s32 lbMemCardGetSlotProbeChanged(void) {
    return gcpmemcard_GetSlotProbeChanged(0);
}

s32 lbMemCardClearSlotProbeChanged(void) {
    return gcpmemcard_SetSlotProbeChanged(0, 0);
}

void lbMemCardReqCheck(void) {
    lbMemCardState.pending = 1;
    gcpmemcard_EnqueueCheckSaveSpace(0, &lbMemCardDesc);
}

s32 lbMemCardReqCreate(void) {
    OSCalendarTime td;
    char buf[64];
    s32 ret;
    u32 clk;
    u32 sec;
    u32 i;
    s32 changed;

    lbMemCardState.pending = 1;
    ret = gcpmemcard_EnqueueCreateSaveFile(0, &lbMemCardDesc);
    clk = OS_TIMER_CLOCK;
    sec = __div2i(OSGetTime(), clk);
    OSTicksToCalendarTime((s64)sec * clk, &td);
    for (i = 0; i < 64; i++) {
        buf[i] = 0;
    }
    switch (gmGetDist()) {
    case 0:
        sprintf(buf, "%s %4d/%02d/%02d", lbMemCardState.save_name, td.year, td.mon + 1, td.mday);
        break;
    case 1:
        sprintf(buf, "%s %02d/%02d/%04d", lbMemCardState.save_name, td.mon + 1, td.mday, td.year);
        break;
    default:
        sprintf(buf, "%s %4d/%02d/%02d", lbMemCardState.save_name, td.year, td.mon + 1, td.mday);
        break;
    }
    if (strcmp(lbMemCardDesc.title, buf) != 0) {
        strcpy(lbMemCardDesc.title, buf);
        changed = 1;
    } else {
        changed = 0;
    }
    if (changed != 0) {
        ret = gcpmemcard_EnqueueWriteIconTable(0, &lbMemCardDesc);
    }
    return ret;
}

s32 lbMemCardReqSave(void) {
    OSCalendarTime td;
    char buf[64];
    s32 ret;
    u32 clk;
    u32 sec;
    u32 i;
    s32 changed;

    if ((s32)lbNetIsInitialized() != 0) {
        return -1;
    }
    if (lbMemCardUpdateSaveStatus() != 0) {
        return -1;
    }
    lbMemCardState.pending = 1;
    ret = gcpmemcard_EnqueueSave(0, &lbMemCardDesc);
    clk = OS_TIMER_CLOCK;
    sec = __div2i(OSGetTime(), clk);
    OSTicksToCalendarTime((s64)sec * clk, &td);
    for (i = 0; i < 64; i++) {
        buf[i] = 0;
    }
    switch (gmGetDist()) {
    case 0:
        sprintf(buf, "%s %4d/%02d/%02d", lbMemCardState.save_name, td.year, td.mon + 1, td.mday);
        break;
    case 1:
        sprintf(buf, "%s %02d/%02d/%04d", lbMemCardState.save_name, td.mon + 1, td.mday, td.year);
        break;
    default:
        sprintf(buf, "%s %4d/%02d/%02d", lbMemCardState.save_name, td.year, td.mon + 1, td.mday);
        break;
    }
    if (strcmp(lbMemCardDesc.title, buf) != 0) {
        strcpy(lbMemCardDesc.title, buf);
        changed = 1;
    } else {
        changed = 0;
    }
    if (changed != 0) {
        ret = gcpmemcard_EnqueueWriteIconTable(0, &lbMemCardDesc);
    }
    return ret;
}

s32 lbMemCardReqLoad(void) {
    if (lbMemCardUpdateSaveStatus() != 0) {
        return -1;
    }
    lbMemCardState.pending = 1;
    return gcpmemcard_EnqueueLoad(0, &lbMemCardDesc);
}

void lbMemCardReqDelete(void) {
    lbMemCardState.pending = 1;
    gcpmemcard_EnqueueDeleteSaveFile(0, lbMemCardDesc.fileName);
}

void lbMemCardReqFormat(void) {
    lbMemCardState.pending = 1;
    gcpmemcard_EnqueueFormat(0);
}

void fn_80078CB0(s32 arg0) {
    lbMemCardState.x1C = arg0;
}

s32 lbMemCardIsDataLoaded(void) {
    return lbMemCardState.var_save_loaded;
}

void lbMemCardSetDataLoaded(s32 loaded) {
    lbMemCardState.var_save_loaded = loaded;
}

s32 lbMemCardGetStatus(void) {
    return lbMemCardState.status;
}

void lbMemCardWaitIdle(void) {
    while (TRUE) {
        if (gcpmemcard_GetLastResult() != 0xB) {
            break;
        }
        VIWaitForRetrace();
        lbDvdCheckDiskError();
    }
}

BOOL lbMemCardIsInserted(void) {
    return gcpmemcard_GetSlotProbeResult(0) != -3;
}

void lbMemCardWriteEntryByte(s32 idx, s32 off, u8 val) {
    *(u8*)(off + (u32)lbMemCardDesc.entries[idx].data) = val;
}

void fn_lbMemCardLibTest(void) {
}

static inline s32 getState(void) {
    MemcardUnk* p = &lbMemCardState;
    return p->save_status;
}

s32 lbMemCardUpdateSaveStatus(void) {
    s32 r = gcpmemcard_GetSlotProbeChanged(0);
    switch (lbMemCardState.save_status) {
    case 0:
        if (r != 0) {
            lbMemCardState.save_status = 1;
        }
        break;
    case 3:
        if (gcpmemcard_GetSlotProbeResult(0) != 0) {
            lbMemCardState.save_status = 4;
        }
        break;
    case 4:
        if (r != 0 && gcpmemcard_GetSlotProbeResult(0) == 0) {
            lbMemCardState.save_status = 3;
        }
        break;
    }
    return getState();
}

s32 Memcard_GetSaveStatus(void) {
    return lbMemCardState.save_status;
}

void Memcard_SetSaveStatus(s32 status) {
    lbMemCardState.save_status = status;
}

s32 lbMemCardGetResult(void) {
    return lbMemCardState.result;
}

s32 lbMemCardClearResult(void) {
    lbMemCardState.result = 0;
    return 0;
}

static inline s32 getMode(void) {
    return gcpmemcard_GetState();
}

void lbMemCardThink(void) {
    MemcardUnk* s = &lbMemCardState;
    MemcardUnk* t;
    MemcardUnk* q;
    s32 r;

    if (s->pending != 0) {
        r = gcpmemcard_GetLastResult();
        t = &lbMemCardState;
        t->result = r;
        if (r != 0xB) {
            s->pending = 0;
            if (r != 0 && r != 3) {
                t->save_status = 2;
            }
        }
    }
    s = &lbMemCardState;
    if (s->save_panel_timer > 0) {
        s->save_panel_timer--;
    }
    switch (getMode()) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        q = &lbMemCardState;
        if (q->save_cam_gobj != NULL && q->save_panel_shown == 0) {
            s->save_panel_timer = 30;
            mnShowMemIcon(q->save_cam_gobj);
            q->save_panel_shown = 1;
        }
        break;
    default:
        q = &lbMemCardState;
        if (q->save_cam_gobj != NULL && q->save_panel_shown != 0 && s->save_panel_timer <= 0) {
            s->save_panel_timer = 0;
            mnHideMemIcon(q->save_cam_gobj);
            q->save_panel_shown = 0;
        }
        break;
    }
}

void lbLoadMcGame(void) {
    u8 archive[4];
    void* a;
    void* b;

    lbMemCardState.save_cam_gobj = mnCreateMemIcon();
    lbMemCardState.save_panel_shown = 0;
    lbMemCardState.save_panel_timer = 0;
    lbMemCardState.pending = 0;
    lbLoadArchive((struct HSD_Archive**)archive, "LbMcGame.dat", &a, "MemCardIcon_01", &b, "MemCardBanner_01", 0);
    lbMemCardIcon.banner = b;
    lbMemCardIcon.icon = a;
}

static inline s32 waitCard(void) {
    s32 r;
    while (TRUE) {
        r = gcpmemcard_GetLastResult();
        if (r != 0xB) {
            break;
        }
        VIWaitForRetrace();
        lbDvdCheckDiskError();
    }
    return r;
}

s32 lbMemCardLoadExisting(void) {
    MemcardUnk* s = &lbMemCardState;
    s32 r;

    s->pending = 1;
    gcpmemcard_EnqueueCheckSaveSpace(0, &lbMemCardDesc);
    waitCard();
    s->pending = 1;
    gcpmemcard_EnqueueLoad(0, &lbMemCardDesc);
    r = waitCard();
    {
        MemcardUnk* t = &lbMemCardState;
        t->status = r;
        if (r == 3) {
            t->status = 0;
        }
        if (t->status == 0) {
            lbMemCardState.var_save_loaded = 1;
            gcpmemcard_SetSlotProbeChanged(0, 0);
            lbMemCardState.save_status = 0;
            return 1;
        }
    }
    return 0;
}

s32 lbMemCardTryLoad(void) {
    MemcardUnk* s = &lbMemCardState;
    MemcardUnk* t;
    s32 r;

    s->pending = 1;
    gcpmemcard_EnqueueCheckSaveSpace(0, &lbMemCardDesc);
    r = waitCard();
    t = &lbMemCardState;
    t->status = r;
    if (r == 0) {
        s->pending = 1;
        gcpmemcard_EnqueueLoad(0, &lbMemCardDesc);
        t->status = waitCard();
    }
    if (t->status == 0) {
        lbMemCardState.var_save_loaded = 1;
        gcpmemcard_SetSlotProbeChanged(0, 0);
        lbMemCardState.save_status = 0;
        return 1;
    }
    return 0;
}

void lbMemCardResetLoadState(void) {
    lbMemCardState.var_save_loaded = 0;
    lbMemCardState.x1C = 1;
}

void lbMemCardInit(void) {
    s32 a;
    void* b;

    a = Memcard_GetSaveFileSize();
    b = gmGetClearcheckerP();
    lbMemCardEntries[1].data = b;
    lbMemCardEntries[1].size = a;
    lbMemCardEntries[1].mode = 1;
    gcpmemcard_SetSlotProbeChanged(0, 0);
    lbMemCardState.save_cam_gobj = 0;
    lbMemCardState.save_panel_shown = 0;
    lbMemCardState.save_panel_timer = 0;
    lbMemCardState.save_status = 0;
    lbMemCardState.result = 0;
    lbMemCardState.status = 0xE;
    lbMemCardState.var_save_loaded = 0;
    lbMemCardState.x1C = 0;
    lbMemCardState.pending = 0;
    switch (gmGetDist()) {
    case 0:
        lbMemCardState.save_name = "カービィのエアライド            セーブデータ";
        break;
    case 1:
        lbMemCardState.save_name = "Kirby Air Ride                  SAVE DATA";
        break;
    default:
        lbMemCardState.save_name = "カービィのエアライド            セーブデータ";
        break;
    }
    strcpy(lbMemCardDesc.title, lbMemCardState.save_name);
}
