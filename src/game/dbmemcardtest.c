#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/vi.h"
#include "sysdolphin/baselib/random.h"
#include "game/dbmenu.h"
#include "game/gmglobal.h"
#include "game/gcpmemcard.h"
#include "game/camera.h"

s32 dbMemCardTestMenuCallback(s32 ev) {
    if (ev == 0) {
        dbMenuRequestClose(dbMenuGetCurrent());
    }
    return 0;
}

/* The debug top menu's "MemCard Test" page. */
MenuItem dbMemCardTestMenuItems[] = {
    { 0, NULL, "< MemCard Test >" },
    { 1, dbMemCardTestGotoUtility, "GOTO UTILITY" },
    { 1, dbMemCardTestReqCheck, "REQ CHECK" },
    { 1, dbMemCardTestReqSave, "REQ SAVE" },
    { 1, dbMemCardTestReqLoad, "REQ LOAD" },
    { 1, dbMemCardTestReqCreate, "REQ CREATE" },
    { 1, dbMemCardTestReqDelete, "REQ DELETE" },
    { 1, dbMemCardTestReqFormat, "REQ FORMAT" },
    { 1, dbMemCardTestRegionWrite, "REGION WRITE" },
    { 1, dbMemCardTestRegionInfo, "REGION INFO" },
    { 1, dbMemCardTestLibTest, "LIB TEST" },
    { 10 },
};

char* cardResultNames[16] = {
    "READY", "BUSY", "WRONGDEVICE", "NOCARD", "NOFILE", "IOERROR", "BROKEN", "EXIST", "NOENT", "INSSPACE",
    "NOPERM", "LIMIT", "NAMETOOLONG", "ENCODING", "CANCELED", "FATAL_ERROR",
};

static char* memCardResultNames[27] = {
    "Ready", "NoCheck", "BrokenRegion", "OldData", "NoRegion", "BrokenFile", "NoFile", "NoMemory", "FileMax",
    "Encoding", "Format", "Busy", "Other", "Fatal", "NoCard", "WrongDevice", "Illegal", "Sleep", "Check",
    "Format", "Create", "Delete", "Rename", "Save", "Load", "Icon", NULL,
};

s32 dbMemCardTestGotoUtility(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(0x12);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

s32 dbMemCardTestReqCheck(s32 ev) {
    s32 timeout;
    s32 r;

    if (ev == 1) {
        lbMemCardReqCheck();
        timeout = 0x708;
        while (1) {
            r = lbMemCardGetLastResult();
            if (r == 0xB) {
                gcpmemcard_FlushLogBuffer();
            } else {
                OSReport("\n");
                OSReport("[MemCardTest] result = %s\n", memCardResultNames[r]);
                break;
            }
            if (timeout-- < 0) {
                OSReport("[MemCardTest] time out ...\n");
                break;
            }
            VIWaitForRetrace();
        }
    }
    return 0;
}

s32 dbMemCardTestReqSave(s32 ev) {
    s32 timeout;
    s32 r;

    if (ev == 1) {
        lbMemCardReqSave();
        timeout = 0x708;
        while (1) {
            r = lbMemCardGetLastResult();
            if (r == 0xB) {
                gcpmemcard_FlushLogBuffer();
            } else {
                OSReport("\n");
                OSReport("[MemCardTest] result = %s\n", memCardResultNames[r]);
                break;
            }
            if (timeout-- < 0) {
                OSReport("[MemCardTest] time out ...\n");
                break;
            }
            VIWaitForRetrace();
        }
    }
    return 0;
}

s32 dbMemCardTestReqLoad(s32 ev) {
    s32 timeout;
    s32 r;

    if (ev == 1) {
        lbMemCardReqLoad();
        timeout = 0x708;
        while (1) {
            r = lbMemCardGetLastResult();
            if (r == 0xB) {
                gcpmemcard_FlushLogBuffer();
            } else {
                OSReport("\n");
                OSReport("[MemCardTest] result = %s\n", memCardResultNames[r]);
                break;
            }
            if (timeout-- < 0) {
                OSReport("[MemCardTest] time out ...\n");
                break;
            }
            VIWaitForRetrace();
        }
    }
    return 0;
}

s32 dbMemCardTestReqCreate(s32 ev) {
    s32 timeout;
    s32 r;

    if (ev == 1) {
        lbMemCardReqCreate();
        timeout = 0x708;
        while (1) {
            r = lbMemCardGetLastResult();
            if (r == 0xB) {
                gcpmemcard_FlushLogBuffer();
            } else {
                OSReport("\n");
                OSReport("[MemCardTest] result = %s\n", memCardResultNames[r]);
                break;
            }
            if (timeout-- < 0) {
                OSReport("[MemCardTest] time out ...\n");
                break;
            }
            VIWaitForRetrace();
        }
    }
    return 0;
}

s32 dbMemCardTestReqDelete(s32 ev) {
    s32 timeout;
    s32 r;

    if (ev == 1) {
        lbMemCardReqDelete();
        timeout = 0x708;
        while (1) {
            r = lbMemCardGetLastResult();
            if (r == 0xB) {
                gcpmemcard_FlushLogBuffer();
            } else {
                OSReport("\n");
                OSReport("[MemCardTest] result = %s\n", memCardResultNames[r]);
                break;
            }
            if (timeout-- < 0) {
                OSReport("[MemCardTest] time out ...\n");
                break;
            }
            VIWaitForRetrace();
        }
    }
    return 0;
}

s32 dbMemCardTestReqFormat(s32 ev) {
    s32 timeout;
    s32 r;

    if (ev == 1) {
        lbMemCardReqFormat();
        timeout = 0x708;
        while (1) {
            r = lbMemCardGetLastResult();
            if (r == 0xB) {
                gcpmemcard_FlushLogBuffer();
            } else {
                OSReport("\n");
                OSReport("[MemCardTest] result = %s\n", memCardResultNames[r]);
                break;
            }
            if (timeout-- < 0) {
                OSReport("[MemCardTest] time out ...\n");
                break;
            }
            VIWaitForRetrace();
        }
    }
    return 0;
}

s32 dbMemCardTestRegionWrite(s32 ev) {
    s32 a;
    u8 b;
    if (ev == 1) {
        a = HSD_Randi(10000);
        b = HSD_Randi(0x100);
        lbMemCardWriteEntryByte(1, a, b);
        OSReport("[MemCardTest] Region[%d] Offset[%d] <---- WRITE:%d\n", 1, a, b);
    }
    return 0;
}

s32 dbMemCardTestRegionInfo(s32 ev) {
    return 0;
}

s32 dbMemCardTestLibTest(s32 ev) {
    if (ev == 1) {
        fn_lbMemCardLibTest();
    }
    return 0;
}
