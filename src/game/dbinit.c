#include "types.h"
#include "dolphin/vi.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbarchive.h"
#include "game/dbcamera.h"
#include "game/lbdebug.h"
#include "game/dbposition.h"
#include "game/dbmap.h"
#include "game/dbeffect.h"
#include "game/gmglobal.h"
#include "game/lbnet.h"
#include "game/dbcpu.h"

char db_build_timestamp[] = "DATE Aug 18 2003  TIME 16:53:51";
char var_db_build_date[] = "Aug 18 2003";
char var_db_build_time[] = "16:53:51";
char gmRomInfoText[0x80] = ""; /* main prints "ROM %s Dist %s DbLevel %d" into it */

u16 db_gameLaunchButtonState;
s32 db_mode;
DbCommonData* db_commonData;
s32 DbIsExpoBuild;
s32 DbHideForceTurnOn;
s32 DbLevel;
static LbDbgPad db_ButtonStates[4];

void db_GetGameLaunchButtonState(void) {
    PADStatus pad[4];
    s32 ok;
    s32 i;

    do {
        VIWaitForRetrace();
        PADRead(pad);
        ok = 1;
        for (i = 0; i < 4; i++) {
            if (pad[i].err == -2 || pad[i].err == -3) {
                ok = 0;
            }
        }
    } while (ok == 0);

    for (i = 0; i < 4; i++) {
        if (pad[i].err == 0) {
            break;
        }
    }
    if (i != 4) {
        db_gameLaunchButtonState = pad[i].button;
    } else {
        db_gameLaunchButtonState = 0;
    }
}

void db_Setup(void) {
    s32 i;
    if (DbLevel >= 3) {
        fn_dbTextInit();
        for (i = 0; i < 4; i++) {
            db_ButtonStates[i].hold = db_ButtonStates[i].trig =
                db_ButtonStates[i].rel = db_ButtonStates[i].repeat = 0;
        }
        db_mode = 0;
        lbLoadArchive(0, "DbCommon.dat", &db_commonData, "dbLoadCommonData", 0);
        dbCameraInit();
        dbDbgMenuInit();
        dbItemInit();
        dbIndexMenuInit();
        dbRiderInfoInit();
        dbMachineInfoInit();
        dbEffectInit();
        dbEnemyInit();
        dbWeaponInit();
        dbMapInit();
        dbAudioInit();
        dbPositionInit();
        dbTimeMenuInit();
        dbCpuInit();
    }
}

#define FILTER(b)                  \
    if ((b) & 8) {                 \
        if ((b) & 1) {             \
            (b) &= ~9;             \
        }                          \
        if ((b) & 2) {             \
            (b) &= ~0xA;           \
        }                          \
    }                              \
    if ((b) & 4) {                 \
        if ((b) & 1) {             \
            (b) &= ~5;             \
        }                          \
        if ((b) & 2) {             \
            (b) &= ~6;             \
        }                          \
    }

void db_RunEveryFrame(void) {
    u32 btn;
    u32 an;
    HSD_PadStatus* in;
    s32 i;

#define base db_ButtonStates
    if (DbLevel >= 3) {
        for (i = 0; i < 4; i++) {
            if (gmIsBeforeMinorFrame(5) == 1) {
                btn = 0;
                an = 0;
            } else {
                in = &HSD_PadMasterStatus[(u8)i];
                btn = in->button;
                an = in->repeat;
            }
            FILTER(btn);
            FILTER(an);
            base[i].prev = base[i].hold;
            base[i].hold = btn;
            base[i].trig = base[i].hold & (base[i].prev ^ base[i].hold);
            base[i].rel = base[i].prev & (base[i].prev ^ base[i].hold);
            base[i].repeat = an;
        }
        for (i = 0; i < 4; i++) {
            in = &HSD_PadMasterStatus[(u8)i];
            dbCameraInput(i, base[i].hold, base[i].trig, base[i].repeat, in->nml_subStickX, in->nml_subStickY);
        }
        for (i = 0; i < 4; i++) {
            dbDbgMenuInput(i, base[i].hold, base[i].trig);
        }
        for (i = 0; i < 4; i++) {
            dbIndexMenuInput(i);
        }
        fn_dbIndexMenuUpdate();
        for (i = 0; i < 4; i++) {
            dbRiderInfoInput(i);
        }
        fn_dbRiderInfoUpdate();
        fn_8008108C();
        for (i = 0; i < 4; i++) {
            if (!(base[i].hold & 0x460) && (base[i].trig & 4)) {
                db_mode++;
                if (db_mode >= 11) {
                    db_mode = 0;
                }
            }
        }
        for (i = 0; i < 4; i++) {
            dbMapInput(i);
        }
        for (i = 0; i < 4; i++) {
            dbEffectInput(i);
        }
        for (i = 0; i < 4; i++) {
            dbEnemyInput(i);
        }
        for (i = 0; i < 4; i++) {
            dbWeaponInput(i);
        }
        for (i = 0; i < 4; i++) {
            dbItemInput(i);
        }
        for (i = 0; i < 4; i++) {
            dbAudioInput(i);
        }
        for (i = 0; i < 4; i++) {
            dbPositionUpdate(i);
        }
        for (i = 0; i < 4; i++) {
            dbTimeMenuInput(i);
        }
        for (i = 0; i < 4; i++) {
            dbCameraMenuInput(i);
        }
        for (i = 0; i < 4; i++) {
            dbCpuInput(i);
        }
        fn_800AACC0(7);
    }
}

s32 db_ButtonsDown(s32 i) {
    return db_ButtonStates[i].hold;
}

s32 db_ButtonsPressed(s32 i) {
    return db_ButtonStates[i].trig;
}

u32 db_ButtonsRepeat(s32 i) {
    return db_ButtonStates[i].repeat;
}

BOOL dbIsModeIndex(void) {
    return db_mode == 1;
}

BOOL dbIsModeEffect(void) {
    return db_mode == 2;
}

BOOL dbIsModeEnemy(void) {
    return db_mode == 3;
}

BOOL dbIsModeItem(void) {
    return db_mode == 4;
}

BOOL dbIsModeAudio(void) {
    return db_mode == 5;
}

BOOL dbIsModeCamera(void) {
    return db_mode == 6;
}

BOOL dbIsModePosition(void) {
    return db_mode == 7;
}

BOOL dbIsModeTime(void) {
    return db_mode == 8;
}

BOOL dbIsModeCpu(void) {
    return db_mode == 9;
}

BOOL dbIsModeGround(void) {
    return db_mode == 10;
}

char** dbGetCopyNames(void) {
    return db_commonData->copyNames;
}

char** dbGetStatNames(void) {
    return db_commonData->statNames;
}

char** dbGetTrapNames(void) {
    return db_commonData->var_trap_names;
}

LbDbgInfoTable** dbGetRiderInfoTables(void) {
    return db_commonData->riderInfoTables;
}

DbNameTable* dbGetRiderStateNames(void) {
    return db_commonData->riderStateNames;
}

DbNameTable* dbGetRiderMotionNames(void) {
    return db_commonData->riderMotionNames;
}

char** dbGetMachineKindNames(void) {
    return db_commonData->machineKindNames;
}

char** fn_dbGetVsNames(void) {
    return db_commonData->var_vs_names;
}

char** dbGetCityTrialCounterLabels(void) {
    return db_commonData->cityTrialCounterLabels;
}

char** dbGetAirRideCounterLabels(void) {
    return db_commonData->airRideCounterLabels;
}

LbDbgInfoTable** dbGetMachineInfoTables(void) {
    return db_commonData->machineInfoTables;
}

DbNameTable* dbGetMachineStateNames(void) {
    return db_commonData->machineStateNames;
}

DbNameTable* dbGetMachineActionNames(void) {
    return db_commonData->machineActionNames;
}

DbNameTable* dbGetMachineMotionNames(void) {
    return db_commonData->machineMotionNames;
}

char** dbGetEnemyNames(void) {
    return db_commonData->enemyNames;
}

char** dbGetItemNames(void) {
    return db_commonData->itemNames;
}

char** dbGetPositionKindNames(void) {
    return db_commonData->positionKindNames;
}

char** dbGetGroundNames(void) {
    return db_commonData->groundNames;
}

char** dbGetStageNames(void) {
    return db_commonData->stageNames;
}

void db_PrintEntityCounts(void) {
    s32 i;
    s32 n;
    HSD_GObj* p;

    OSReport("[all PLink num] -- Report --\n");
    for (i = 0; i < 10; i++) {
        OSReport("%5d ", i);
    }
    OSReport("\n");
    OSReport("------------------------------------------------------------\n");
    for (i = 0; i < 0x40; i++) {
        n = 0;
        for (p = HSD_GObjPLinkHead[(u8)i]; p != NULL; p = p->next) {
            n++;
        }
        OSReport("%5d ", n);
        if (i % 10 == 9) {
            OSReport("\n");
        }
    }
    OSReport("\n");
}
