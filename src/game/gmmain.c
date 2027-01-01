#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "game/dbscreenshot.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "msl/stdio.h"
#include "dolphin/os.h"
#include "dolphin/card.h"
#include "dolphin/dvd.h"
#include "dolphin/vi.h"
#include "game/gmglobal.h"
#include "game/lbmemory.h"
#include "game/mnlib.h"
#include "game/lbmemcard.h"
#include "game/gcpmemcard.h"
#include "game/lbnet.h"
#include "dolphin/pad.h"
#include "dolphin/arq.h"
#include "sysdolphin/baselib/video.h"
#include "sysdolphin/baselib/initialize.h"
#include "game/lbhvqm.h"
#include "game/lbheap.h"
#include "game/lbdvd.h"
#include "game/lbaudio.h"
#include "game/dbmap.h"
#include "game/lbairride.h"
#include "game/padalarm.h"
#include "dolphin/ar.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/sislib.h"
#include "game/gmmain.h"
#include "game/gmviconfigure.h"
#include "game/lbdebug.h"

static HSD_PadData var_padFirstQueue[5];

static HSD_PadData var_padSecondQueue[20];

static HSD_PadRumbleListData var_padRumbleList[12];
static u32 ar_stack[17]; /* the ARInit block stack */

void gmInitPad(void) {
    HSD_PadInit(5, var_padFirstQueue, var_padSecondQueue, 0xc, var_padRumbleList);
    HSD_PadState.clamp_stickType = 0;
    HSD_PadState.clamp_stickShift = 1;
    HSD_PadState.clamp_stickMax = 0x50;
    HSD_PadState.clamp_stickMin = 0;
    HSD_PadState.scale_stick = 0x50;
    HSD_PadState.clamp_analogLRShift = 1;
    HSD_PadState.clamp_analogLRMax = 0x8c;
    HSD_PadState.clamp_analogLRMin = 0;
    HSD_PadState.scale_analogLR = 0x8c;
    HSD_PadState.adc_type = 0;
    HSD_PadState.adc_th = 0x32;
    HSD_PadState.adc_angle = 0.5235988f;
    HSD_PadState.cross_dir = 3;
}

void fn_gmVIPostRetraceCallback(void) {
}

u32 ArenaSize;

extern s32 var_efHooksDisabled;

extern char var_db_build_time[];

extern char var_db_build_date[];

void main(void)
{
    char date[0x8C];
    HSD_GObjLibInitDataType gobjInit;
    s32 probe1;
    s32 probe0;
    u32 hi;
    u32 lo;
    char lang[4];
    char dist[4];
    void* arenaHi;
    s32 entry;

    VIInit();
    PADInit();
    CARDInit();
    db_GetGameLaunchButtonState();
    while (CARDProbeEx(0, &probe0, &probe1) == -1) {
        VIWaitForRetrace();
    }
    DbLevel = 0;
    if (DVDConvertPathToEntrynum("/debug_level_0.ini") != -1) {
        DbLevel = 0;
    } else if (DVDConvertPathToEntrynum("/debug_level_1.ini") != -1) {
        DbLevel = 1;
    } else {
        __assert("gmmain.c", 0x89, "0");
    }
    if ((db_gameLaunchButtonState & 0xC20) && DbLevel == 1) {
        DbLevel = 3;
    }
    if (DbLevel >= 3) {
        if (db_gameLaunchButtonState & 0x800) {
            DbHideForceTurnOn = 0;
        } else {
            DbHideForceTurnOn = 1;
        }
    } else {
        DbHideForceTurnOn = 0;
    }
    entry = DVDConvertPathToEntrynum("/version_e3.ini");
    DbIsExpoBuild = entry != -1;
    if (db_gameLaunchButtonState & 4) {
        var_efHooksDisabled = 1;
    }
    if ((OSGetConsoleSimulatedMemSize() >> 20) == 0x30) {
        OSAllocFromArenaHi(0x1800000, 4);
    }
    arenaHi = OSGetArenaHi();
    ArenaSize = (u8*)arenaHi - (u8*)OSGetArenaLo();
    db_SetupCrashHandler();
    db_ClearFPUExceptions();
    dbClearRandSeedRecord();
    HSD_SetInitParameter(1, 2);
    HSD_SetInitParameter(0, 0x80000);
    HSD_SetInitParameter(4, gmGetViRenderMode());
    HSD_SetInitParameter(7, 0);
    *HSD_RandSeedPtr = (s32)OSGetTick();
    {
        void* alo = OSGetArenaLo();
        void* ahi = OSGetArenaHi();
        OSSetArenaLo(OSInitAlloc(alo, ahi, 2));
    }
    lbaudio_CreateHeap();
    HSD_InitComponent();
    ARReset();
    ARInit(ar_stack, 0x10);
    ARQInit();
    PadAlarm_Init(gmInitPad);
    HSD_VISetUserPostRetraceCallback((HSD_VIRetraceCallback)fn_gmVIPostRetraceCallback);
    HSD_VISetUserGXDrawDoneCallback(HSD_VIDrawDoneXFB);
    HSD_GObjSetInitDefaults(&gobjInit);
    HSD_GObjInit(&gobjInit);
    HSD_VISetBlack(0);
    lbaudio_Init();
    lbmemory_InitARAMHeaps();
    lbheap_Init();
    lbDvd_InitPreload();
    lbArqInit();
    gmInitResetState();
    HSD_SisLib_CreateHeap(0x4800);
    if (DbLevel >= 3) {
        db_InitScreenshot();
    }
    gcpmemcard_Init(0xF);
    fn_lbNetInitLan();
    gmInitData();
    mnInitGlobal();
    lbMemCardInit();
    lbErrorText_Init();
    lbDvdInitDiskError();
    lbNetInitError();
    lbaudio_InitFGM();
    if (gmGetDist() == 0) {
        strcpy(dist, "jp");
    } else if (gmGetDist() == 1) {
        strcpy(dist, "us");
    } else {
        __assert("gmmain.c", 0xD3, "0");
    }
    if (gmGetLanguage() == 0) {
        strcpy(lang, "jp");
    } else if (gmGetLanguage() == 1) {
        strcpy(lang, "us");
    } else {
        __assert("gmmain.c", 0xDE, "0");
    }
    lbFormatBuildDate(var_db_build_date, var_db_build_time, date);
    sprintf(gmRomInfoText, "ROM %s Dist %s DbLevel %d", date, dist, DbLevel);
    OSReport("# ---------------------------------------------\n");
    OSReport("#    Kirby's Airride \n");
    OSReport("#\012");
    OSReport("# %s\n", db_build_timestamp);
    OSReport("# %s\n", gmRomInfoText);
    OSReport("# Language %s\n", lang);
    OSReport("# DbHideForceTurnOn %d\n", DbHideForceTurnOn);
    OSReport("# Arena Size %d MB\n", ArenaSize >> 20);
    lbmemory_GetARAMBounds(&lo, &hi);
    OSReport("# ARAM Free Size %d MB(%d)\n", (hi - lo) >> 20, hi - lo);
    OSReport("#\n\n");
    gmMainLoop();
}

