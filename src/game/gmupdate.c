#include "types.h"
#include "msl/string.h"
#include "msl/runtime.h"
#include "dolphin/gxcolor.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "dolphin/gx.h"
#include "dolphin/dvd.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/initialize.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/hsd_3924.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/video.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/sobjlib.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/perf.h"
#include "game/gmglobal.h"
#include "game/dbscreenshot.h"
#include "game/lbaudio.h"
#include "game/lbnet.h"
#include "game/lbheap.h"
#include "game/gmmain.h"
#include "game/mnlib.h"
#include "game/lbmemcard.h"
#include "game/lbhvqm.h"
#include "game/gmscene.h"
#include "game/lbfade.h"
#include "game/lbkdcoll.h"
#include "game/lbrumble.h"
#include "game/dbmenu.h"
#include "game/lbdvd.h"
#include "game/dbcamera.h"
#include "game/dbcpu.h"
#include "game/mnmenu.h"
#include "game/lbdebug.h"
#include "game/padalarm.h"

GmHSDUpdate* gmGetHSDUpdate(void) {
    return &gmGetGlobalP()->hsd_update;
}

s32 gmGetGameFrame(void) {
    return gmGetGlobalP()->hsd_update.game_frame;
}

s32 gmCheckFreezeGameFlag(s32 kind) {
    GmGlobal* gp = gmGetGlobalP();
    return gp->hsd_update.freeze_flags & (1ULL << kind);
}

s32 gmGetFreezeGameFlag(void) {
    return gmGetGlobalP()->hsd_update.freeze_flags;
}

void gmSetFreezeGameFlag(s32 kind) {
    GmGlobal* gp = gmGetGlobalP();
    gp->hsd_update.freeze_flags |= 1ULL << kind;
}

void gmUnsetFreezeGameFlag(s32 kind) {
    GmGlobal* gp = gmGetGlobalP();
    gp->hsd_update.freeze_flags &= ~(1ULL << kind);
}

s32 gmCheckFreezeToggle(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        HSD_PadStatus* p = &HSD_PadMasterStatus[(u8)i];
        if (p->err == 0 && (p->trigger & 4) && (p->button & 0x20)) {
            return 1;
        }
    }
    return 0;
}

s32 gmCheckGameFreezeToggle(void) {
    s8* err;
    HSD_PadStatus* p;
    s32 i;
    for (i = 0; i < 4; i++) {
        p = &HSD_PadMasterStatus[(u8)i];
        err = &p->err;
        if (*err == 0) {
            if (gmIsReplay()) {
                if (*err == 0 && (p->trigger & 4) && (p->button & 0x20)) {
                    return 1;
                }
            } else if (p->trigger & 0x1000) {
                return 1;
            }
        }
    }
    return 0;
}

s32 gmCheckFreezeStep(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        HSD_PadStatus* p = &HSD_PadMasterStatus[(u8)i];
        if (p->err == 0 && (p->repeat & 0x10)) {
            return 1;
        }
    }
    return 0;
}

static GXColor var_gmFrameCountBgColor = { 0, 0, 0, 0 };
static GXColor var_gmFrameCountStepBgColor = { 0x40, 0x40, 0x40, 0xFF };
/* the p_links each GmGlobal freeze flag stops (buttonMask ORs them into plink_blacklist); defined ahead of the dump
 * reports, its .data slot comes first */
static u64 var_gmFreezeMaskTable[8] = {
    0x0000000000000000ULL, 0x00000001E743FFFEULL, 0x00000001E543F7FEULL, 0x00000001E543FFFEULL,
    0x000000000743FFFEULL, 0x0000000000000000ULL, 0x0000000000000000ULL, 0x0000000000000000ULL,
};

struct HSD_GObj* var_gmFrameCountGObj;
void (*var_gmFrameCountCallback)(void);
s32 var_gmFrameCountCycle;
s32 var_gmForceSingleFrame;
s32 var_gmStepAtSceneInit;

static inline BOOL toggle(void) {
    GXColor c1;
    GXColor c0;
    var_gmFrameCountCycle++;
    if (var_gmFrameCountCycle > 2) {
        var_gmFrameCountCycle = 0;
    }
    if (var_gmFrameCountGObj) {
        if (var_gmFrameCountCycle == 0) {
            fn_gmDestroyFrameCountText(var_gmFrameCountGObj);
            var_gmFrameCountGObj = NULL;
            return FALSE;
        } else {
            c1 = var_gmFrameCountStepBgColor;
            HSD_DebugText_SetBgColor(&c1);
            return FALSE;
        }
    } else {
        var_gmFrameCountGObj = gmCreateFrameCountText(0x26, 0x3F, 0, 0xFE);
        c0 = var_gmFrameCountBgColor;
        HSD_DebugText_SetBgColor(&c0);
        if (var_gmFrameCountCallback != NULL) {
            var_gmFrameCountCallback();
        }
        return TRUE;
    }
}

void Debug_GlobalPadHotkeyCheck(GmFreezeCallbacks* cb) {
    s32 i;

    for (i = 0; i < 4; i++) {
        HSD_PadStatus* p = &HSD_PadMasterStatus[(u8)i];
        if ((p->button & 0x20) && (p->trigger & 2)) {
            if (toggle()) {
                lbheap_Report();
                OSReport("[hsdDumpClassStat] -- Report --\n");
                hsdDumpClassStat(0, 0, 1);
                OSReport("\n");
                OSReport("[HSD_ObjDumpStat] -- Report --\n");
                HSD_ObjDumpStat();
                OSReport("\n");
                db_PrintEntityCounts();
            }
        }
    }
    db_CheckScreenshot();
    if (gmIsBeforeMinorFrame(5) != 1) {
        if (cb->toggle != NULL && cb->toggle()) {
            if (gmCheckFreezeGameFlag(0)) {
                gmUnsetFreezeGameFlag(0);
            } else {
                gmSetFreezeGameFlag(0);
            }
        }
        if (gmCheckFreezeGameFlag(0)) {
            if (cb->step != NULL && cb->step()) {
                gmGetGlobalP()->hsd_update.step_flags |= 1;
            }
        }
        if (gmGetCurrentMinor() == 0x12) {
            if (gmCheckFreezeGameFlag(0)) {
                for (i = 0; i < 4; i++) {
                    if ((HSD_PadMasterStatus[(u8)i].button & 0x160) == 0x160) {
                        gmStoreDirection(0x100);
                        gmExitMinor();
                        lbaudio_StopPrimaryBGM();
                        lbaudio_StopAllFGM();
                        lbaudio_ResumeAllSFX();
                        lbaudio_RaiseBGMVolume();
                    }
                }
            }
        }
    }
}

void gmSetGameFreezeCallbacks(void) {
    GmGlobal* gp = gmGetGlobalP();
    gp->hsd_update.freeze_cb.toggle = gmCheckGameFreezeToggle;
    gp->hsd_update.freeze_cb.step = gmCheckFreezeStep;
}

void gmSetDiskError(s8 disk_error) {
    gmGetGlobalP()->hsd_update.disk_error = disk_error;
}

u8 gmGetDiskError(void) {
    return gmGetGlobalP()->hsd_update.disk_error;
}

void gmResetGame(void) {
    u8 menu;
    u32 buttons;

    menu = gmGetCurrentMajor();
    gmResetState.reset_kind = 1;
    if (lbNetIsInitialized() != 0) {
        lbNetShutdown();
        gmResetState.reset_kind = 2;
    }
    if (gmResetState.reset_request == 2) {
        gmResetState.reset_kind = 2;
    }
    if (menu == 0xD && gmIsProgressiveAsking() != 0) {
        gmResetState.reset_kind = 3;
    }
    PadAlarm_RenewMasterStatus();
    buttons = HSD_PadMasterStatus[0].button | HSD_PadMasterStatus[1].button;
    buttons |= HSD_PadMasterStatus[2].button;
    buttons |= HSD_PadMasterStatus[3].button;
    if (gmResetState.reset_request == 1) {
        HSD_PadReset();
    }
    lbMemCardWaitIdle();
    gmInitData();
    mnInitGlobal();
    lbaudio_InitFGM();
    lbaudio_StopAllFGM();
    lbaudio_StopBGM();
    lbhvqm_Shutdown();
    lbMemCardResetLoadState();
    gmClearSceneData();
    gmInitMinorData();
    if (gmResetState.reset_kind == 3) {
        if (VIGetDTVStatus() != 0 && ((buttons & 0x200) || OSGetProgressiveMode() == 1)) {
            gmSetNextMajor(0xD);
        } else {
            OSSetProgressiveMode(0);
            gmSetNextMajor(0x12);
        }
    } else {
        gmSetNextMajor(0x12);
    }
    gmExitMajor();
    HSD_VISetBlack(0);
}

void gmExitMinor(void) {
    GmGlobal* g;
    g = gmGetGlobalP();
    g->hsd_update.exit_minor = TRUE;
}

void gmRequestSingleFrame(void) {
    GmGlobal* g;
    g = gmGetGlobalP();
    g->hsd_update.var_single_frame = TRUE;
}

static inline void step(void) {
    var_gmFrameCountCycle++;
    if (var_gmFrameCountCycle > 2) {
        var_gmFrameCountCycle = 0;
    }
    if (var_gmFrameCountGObj != NULL) {
        if (var_gmFrameCountCycle == 0) {
            fn_gmDestroyFrameCountText(var_gmFrameCountGObj);
            var_gmFrameCountGObj = NULL;
        } else {
            GXColor c = var_gmFrameCountStepBgColor;
            HSD_DebugText_SetBgColor(&c);
        }
    } else {
        GXColor c;
        var_gmFrameCountGObj = gmCreateFrameCountText(0x26, 0x3F, 0, 0xFE);
        c = var_gmFrameCountBgColor;
        HSD_DebugText_SetBgColor(&c);
        if (var_gmFrameCountCallback != NULL) {
            var_gmFrameCountCallback();
        }
    }
}

void gmInitMinorScene(GmSceneProcs* procs) {
    GmHSDUpdate* sub;
    GmGlobal* g;
    HSD_GObjLibInitDataType init;

    sub = &gmGetGlobalP()->hsd_update;
    memset(sub, 0, 0x50);
    sub->procs = procs;
    PadAlarm_SetReqPeriod(__cvt_dbl_usll((0.016666668f * (f32)(*(u32*)0x800000F8 >> 2))));
    PadAlarm_ResetTimer();
    sub->var_single_frame = 0;
    sub->direction_port = 0;
    sub->direction = 0;
    sub->minor_frame = 0;
    sub->minor_exit_timer = -1;
    g = gmGetGlobalP();
    g->hsd_update.disk_error = 0;
    var_gmFrameCountGObj = NULL;
    var_gmFrameCountCallback = NULL;
    var_gmFrameCountCycle = 0;
    g = gmGetGlobalP();
    g->hsd_update.freeze_cb.toggle = gmCheckFreezeToggle;
    g->hsd_update.freeze_cb.step = gmCheckFreezeStep;
    HSD_SetZSortMode(0, 0);
    HSD_GObjSetInitDefaults(&init);
    init.gproc_pri_max = 0x17;
    var_sobjGObjKind = GObj_AddFuncTable(&init, &var_sobjGObjFuncs);
    HSD_SObjLib_Init();
    init.plink_skip_mask = &sub->plink_skip_mask;
    HSD_GObjInit(&init);
    HSD_DebugText_ClearCallbacks();
    dbMenuInitScene();
    Pad_Init();
    lbfade_Init();
    lbLoadRumble();
    lbLoadMcGame();
    if (var_gmStepAtSceneInit != 0) {
        step();
        step();
    }
}

static inline u64 buttonMask(u8 b)
{
    int i;
    u64 result = 0;
    for (i = 0; i < 8; i++) {
        if (b & 1) {
            result |= var_gmFreezeMaskTable[i];
        }
        b >>= 1;
    }
    return result;
}

static inline u64 maybeMask(GmGlobal* gp, u8 b)
{
    u64 r = buttonMask(b);
    if (gp->hsd_update.advance) {
        return r;
    } else {
        return -1ULL;
    }
}

static inline s32 stepFlag(s32 bit)
{
    GmGlobal* g = gmGetGlobalP(); return g->hsd_update.step_flags & (1ULL << bit);
}

s32 gmUpdateFrames(s32 count)
{
    s32 i;
    GmGlobal* g2;
    s32 ret;
    GmGlobal* gp;
    s32 on;

    gp = gmGetGlobalP();
    ret = 0;
    if (gp->hsd_update.var_single_frame != 0 || var_gmForceSingleFrame != 0) {
        count = 1;
    }
    lbNetApplySeedSync();
    if (HSD_PadGetResetSwitch() != 0) {
        if (DVDCheckDisk() == 0) {
            gmResetSystem(0);
        } else {
            gmResetState.reset_request = 1;
        }
        ret = 1;
    } else {
        for (i = 0; i < count; i++) {
            HSD_PerfSetStartTime();
            PadAlarm_RenewMasterStatus();
            if (DbLevel >= 3) {
                Debug_GlobalPadHotkeyCheck(&gp->hsd_update.freeze_cb);
            }
            on = stepFlag(0) || !gmCheckFreezeGameFlag(0);
            gp->hsd_update.advance = on != 0;
            if (gp->hsd_update.advance) {
                PadAlarm_ApplyReqPeriod();
                PadAlarm_RenewCopyStatus();
                if (PadAlarm_IsTimerElapsed(0) != 0) {
                    Pad_Update();
                    gmCountMinorFrame();
                    if (gp->hsd_update.procs->update != NULL) {
                        gp->hsd_update.procs->update();
                    }
                }
            }
            g2 = gmGetGlobalP();
            if (g2->hsd_update.freeze_flags != g2->hsd_update.prev_freeze_flags || g2->hsd_update.step_flags != g2->hsd_update.prev_step_flags) {
                g2->hsd_update.plink_blacklist = maybeMask(g2, g2->hsd_update.freeze_flags);
                g2->hsd_update.prev_freeze_flags = g2->hsd_update.freeze_flags;
                g2->hsd_update.prev_step_flags = g2->hsd_update.step_flags;
                g2->hsd_update.step_flags = 0;
            }
            g2->hsd_update.plink_skip_mask = g2->hsd_update.plink_blacklist;
            if (PadAlarm_IsTimerElapsed(0) == 0) {
                g2->hsd_update.plink_skip_mask |= -1ULL;
            }
            HSD_GObj_RunProcs();
            if (gp->hsd_update.advance && PadAlarm_IsTimerElapsed(0) != 0) {
                if (gp->hsd_update.game_frame != -2U) {
                    gp->hsd_update.game_frame++;
                }
                if (gp->hsd_update.procs->update_late != NULL) {
                    gp->hsd_update.procs->update_late();
                }
            }
            if (gp->hsd_update.procs->frame != NULL) {
                gp->hsd_update.procs->frame();
            }
            dbRecordRandSeed();
            HSD_PerfSetCPUTime();
        }
        HSD_RandSeedPtr = &HSD_RandDrawSeed;
        GXInvalidateVtxCache();
        GXInvalidateTexAll();
        if (gp->hsd_update.procs->draw_pre != NULL) {
            gp->hsd_update.procs->draw_pre();
        }
        HSD_StartRender(0);
        GObj_RunGXLinkMaxCallbacks();
        HSD_EndRender();
        if (gp->hsd_update.procs->draw_post != NULL) {
            gp->hsd_update.procs->draw_post();
        }
        if (DbLevel >= 3) {
            fn_dbPostRender();
        }
        HSD_PerfSetDrawTime();
        HSD_VICopyXFBAsync(HSD_RP_SCREEN);
        if (gp->hsd_update.draw_frame != -2U) {
            gp->hsd_update.draw_frame++;
        }
        if (DbLevel >= 3) {
            db_TakeScreenshotIfPending();
        }
        HSD_PerfSetTotalTime();
        HSD_PerfInitStat();
        HSD_RandSeedPtr = &HSD_RandDefaultSeed;
    }
    gp = gmGetGlobalP();
    gp->hsd_update.disk_error = 0;
    return ret;
}

void gmRunMinorLoop(void) {
    GmGlobal* g = gmGetGlobalP();

    if (lbNetGetLinkMode() == 0) {
        HSD_PadFlushQueue(2);
    } else {
        lbNetRequestSeedSync();
    }

    while (g->hsd_update.exit_minor == 0) {
        PadAlarm_ReceiveMessage(0);
        lbMemCardThink();
        if (lbDvdStepDiskError() != 0) {
            if (lbDvdDiskErrorThink() != 0) {
                break;
            }
        } else if (lbNetCheckError() != 0) {
            if (lbNetErrorThink() != 0) {
                break;
            }
        } else {
            u8 r;
            if ((r = PadAlarm_GetPadQueueNum()) != 0 && gmUpdateFrames(r) != 0) {
                break;
            }
        }
    }
    HSD_VIWaitXFBFlush();
    lbStopRumbleAll();
}
