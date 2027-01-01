#ifndef GAME_LBDEBUG_H
#define GAME_LBDEBUG_H

/*
 * The lb debug overlay state, .bss lbDbgState (0x138 bytes; users 0x8007E8CC..0x80083E4C): a pause
 * flag, the debug line list dbEnemyDrawLines draws through dbDrawAxes (GXSetLineWidth + GXBegin lines),
 * and a free camera (eye / dir / up).  layout = the majority over the 16 units that viewed it
 * locally (State / Obj / Item / Params); names are those units' agreed names, the rest xNNN.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "game/dbtext.h"
#include "game/flagbits.h"
#include "game/emwork.h"

struct RdWork;

/* 0x28: one debug line: dbDrawAxes(2, a, b, c) */
typedef struct LbDbgLine {
    u8 active;
    u8 pad1[3];
    Vec3 a;
    Vec3 b;
    Vec3 c;
} LbDbgLine;

/* 0x138 */
typedef struct LbDbgState {
    u8 shown : 1;                       /* the window is shown (dbEnemyShow / dbEnemyHide, dbEnemyIsShown) */
    u8 mode : 2;                        /* 1 = the enemypos page (dbEnemyOpenEnemyposPage) */
    u8 pause : 1;
    u8 tracking : 1;                    /* dbEnemyPrint follows the spawned enemy's spline position (dbEnemyStartTracking) */
    u8 rest : 3;
    u8 pad1[3];
    s32 enemypos;                       /* the enemy position shown, index + 1 (0 = none); the debug pad steps it
                                         * through 0..grGetEnemyposNum() (dbenemy.c) */
    s32 enemypos_shown;                 /* the enemypos the DbgWin text was last drawn for (dbEnemyPrint) */
    struct HSD_GObj* enemy;                /* the enemy the debug menu spawned (Enemy_Create(&params)) */
    s32 kind;                           /* the enemy kind to spawn (0..0x4E) */
    s32 kind_shown;                     /* the kind the DbgWin text was last drawn for (dbEnemyPrint; -1 = none) */
    DbgWin* obj;                        /* the DbgWin (flags 0x26) */
    LbDbgLine items[4];
    Vec3 line[2];
    EmSpawnDesc params;                 /* the debug enemy spawn desc (dbEnemySpawnAtCamera / dbEnemyInput) */
    u8 draw_cycle_a;                    /* X + pad 2 steps it 0..5: dbg_draw_flags & 0x29 = dbEnemyDrawCycleA[it] (dbEnemyInput) */
    u8 x135;
    u8 draw_cycle_b;                    /* X + pad 1 steps it 0..5: dbg_draw_flags & 0x56 = dbEnemyDrawCycleB[it] */
    union {
        u8 byte;
        DrawSwitch bits; /* dbEnemyInit sets model */
    } dbg_draw_flags;                   /* copied to every enemy's EmWork.dbg_draw_flags; X + pad 2 / X + pad 1 cycle
                                         * the 0x29 / 0x56 bits through dbEnemyDrawCycleA[draw_cycle_a] /
                                         * dbEnemyDrawCycleB[draw_cycle_b] (dbEnemyInput) */
} LbDbgState;

extern LbDbgState lbDbgState;

/* the debug windows' small state. The menu window: dbDbgMenuCreateWindow allocates the pointer and opens the window
 * (0x2B x 5). */

/* .sbss 0x805DD64C: the menu window's state (dbDbgMenuInit: a = 0xFF, flag = 0, c = 1); flag picks the colour pair. */
typedef struct LbDbgMenuState {
    u8 a;
    u8 flag : 1;
    u8 rest : 7;
    u8 c;
} LbDbgMenuState;

/* lbDbgMenuColors[LbDbgMenuState.flag]: the menu window's background / text colours (dbDbgMenuCreateWindow). */
typedef struct LbDbgMenuColor {
    GXColor bg;
    GXColor text;
} LbDbgMenuColor;
extern LbDbgMenuColor lbDbgMenuColors[];

/* .bss 0x80552DD8 (0x10): the time window (dbTimeMenuInit opens it 0x14 x 1 with dbTimeMenuPrint, which prints "Gm
 * Timeclear" in mode 0). */
typedef struct LbDbgTimeMenu {
    DbgWin* menu;
    s32 val;
    u8 mode : 2;
    u8 shown : 1;
    u8 rest : 5;
} LbDbgTimeMenu;

/* .bss 0x80552DE8 (0x20): the index window (dbIndexMenuInit opens it 0x33 x 0xB with dbIndexMenuPrint, which prints
 * entry idx[mode] of mode's list: dbGetCopyNames / dbGetStatNames / dbGetTrapNames / dbGetMachineKindNames /
 * fn_dbGetVsNames). dbIndexMenuHide / dbIndexMenuShow hide / show it (DbgWin.flags 0x40 | 0x80) and clear / set shown.
 * */
typedef struct LbDbgIndexMenu {
    /* 0x00 */ DbgWin* menu;
    /* 0x04 */ s32 idx[5];
    /* 0x18 */ u8 mode : 3;
    /* 0x18 */ u8 shown : 1;
    /* 0x18 */ u8 rest : 4;
} LbDbgIndexMenu;

/* .sbss 0x805DD650 / 0x805DD658: a debug info window and its level. dbRiderInfoInput / dbMachineInfoNextLevel step lvl through
 * -1..4 (-1 hides the window: DbgWin.flags 0x40 | 0x80); dbRiderInfoPrint / dbMachineInfoPrint print table [lvl] of
 * dbGetRiderInfoTables() / dbGetMachineInfoTables(). */
typedef struct LbDbgInfoWin {
    DbgWin* win;
    u8 x4;
    u8 a : 1;
    s8 lvl : 4;
    u8 rest : 3;
} LbDbgInfoWin;
extern LbDbgInfoWin dbMachineInfo;

/* .bss 0x80552E08 (0x38): the debug item spawner's state (dbItemInput runs it while shown is set: dbItemIsShown;
 * dbItemShow opens it (shown = 1, sel[] = 0, print_req = 1) and dbItemHide closes it, showing / hiding obj through
 * DbgWin.flags 0x40 | 0x80). kind / var_variant pick the spawned item kind and colour. */
typedef struct LbDbgItemState {
    u8 shown : 1;  /* the window is shown (dbItemShow / dbItemHide, dbItemIsShown) */
    u8 rest : 7;
    u8 pad1[3];
    s32 kind;
    s32 prev_kind; /* the kind dbItemPrint last printed (-1 after dbItemInit: forces a print) */
    s32 sel[6];    /* sel[0]: the page dbItemPrint prints (0 = the item kind, 1..4 the "EVT: ..." pages), sel[1..4] their ON / OFF */
    s32 print_req; /* 1 = print the window again, 2 = print "Data not Loaded" (dbItemPrint clears it) */
    s32 var_variant;                        /* 0x28: the variant shown after the kind ("--", "G", "GM", "A", "AM", "Y"; dbItemInput's coll_kind, setColor) */
    DbgWin* obj;
    u8 draw_cycle_a;                    /* 0x30: X + pad 2 steps it 0..5: dbg_draw_flags & 0x29 by a table (dbItemInput), as LbDbgState.draw_cycle_a */
    u8 x31;
    u8 draw_cycle_b;                    /* 0x32: X + pad 1 steps it 0..5: dbg_draw_flags & 0x56 by a table */
    union {
        u8 byte; /* the flags dbItemInput masks and copies into every item's ItWork.dbg_draw_u8 */
        DrawSwitch bits; /* dbItemInit sets model */
    } dbg_draw_flags;                   /* 0x33: copied to every item's ItWork.dbg_draw_u8 (dbItemInput), as the enemy window's dbg_draw_flags */
    u8 pad34[4];
} LbDbgItemState;

/* One line of a debug info table (dbRiderInfoPrint: dbSetCursorColumn(space), then the label) and the table. */
typedef struct LbDbgInfoEntry {
    s32 space;
    char* str;
} LbDbgInfoEntry;

typedef struct LbDbgInfoTable {
    s32 count;
    LbDbgInfoEntry* entries;
} LbDbgInfoTable;

/* DbCommon.dat (db_Setup loads it into db_commonData), the debug label archive: 19 root words, each read by one getter
 * (0x8007D538..0x8007D610). */
/* a name table split by kind: ids below the table's split point index common, the rest kind[kind][id - split]. */
typedef struct DbNameTable {
    char** common;
    char** kind[1];
} DbNameTable;

typedef struct DbCommonData {
    /* 0x00 */ LbDbgInfoTable** riderInfoTables; /* per dbRiderInfo.lvl */
    /* 0x04 */ DbNameTable* riderStateNames; /* common below RdState 0x1D, then kind[rider kind] (Kirby / Dedede / MetaKnight) */
    /* 0x08 */ DbNameTable* riderMotionNames; /* common below motion 100, then kind[rider kind] */
    /* 0x0C */ char** machineKindNames; /* 26, VcKind order (dbCopyMachineKindNames copies 0x68 bytes) */
    /* 0x10 */ LbDbgInfoTable** machineInfoTables; /* the machine info lines, per dbMachineInfo.lvl */
    /* 0x14 */ DbNameTable* machineStateNames; /* common below 8, then kind[VcWork.kind] (star / wheel) */
    /* 0x18 */ DbNameTable* machineActionNames; /* common, then kind[VcWork.kind] */
    /* 0x1C */ DbNameTable* machineMotionNames; /* common below 0x55, then kind[VcWork.kind] */
    /* 0x20 */ char** enemyNames; /* by EmKind */
    /* 0x24 */ char** copyNames; /* [0] "None", then CopyKind order (index menu mode 0) */
    /* 0x28 */ char** statNames; /* PlStatKind order (index menu mode 1) */
    /* 0x2C */ char** var_trap_names; /* Cracker / TimeBomb / Gordo / Mininado (index menu mode 2) */
    /* 0x30 */ char** var_vs_names; /* VS_Dragoon / VS_Hydra (index menu mode 4) */
    /* 0x34 */ char** cityTrialCounterLabels; /* 11 lines, [0] the column header */
    /* 0x38 */ char** airRideCounterLabels; /* 9 lines, [0] the column header */
    /* 0x3C */ char** itemNames; /* by ItKind */
    /* 0x40 */ char** positionKindNames; /* the dbposition kinds */
    /* 0x44 */ char** groundNames; /* by GrKind ("position/gr" + name) */
    /* 0x48 */ char** stageNames; /* by StKind (the 3D-mode race menu options) */
} DbCommonData;
extern DbCommonData* db_commonData;

/* .bss 0x80552D88 (4 x 0x14): the debug pad state of each port (db_RunEveryFrame, 0x8007D050, fills it from
 * HSD_PadMasterStatus when DbLevel >= 3). */
typedef struct LbDbgPad {
    /* 0x00 */ u32 hold;
    /* 0x04 */ u32 prev;
    /* 0x08 */ u32 trig;    /* hold & (prev ^ hold) */
    /* 0x0C */ u32 rel;     /* prev & (prev ^ hold) */
    /* 0x10 */ u32 repeat;  /* HSD_PadStatus.repeat */
} LbDbgPad;

/* the debug pad words of port i (db_ButtonStates[i], 0x8007D42C / 0x8007D440 / 0x8007D458): held, pressed,
 * repeat. */
#ifdef __cplusplus
extern "C" {
#endif
s32 db_ButtonsDown(s32 i);
s32 db_ButtonsPressed(s32 i);
u32 db_ButtonsRepeat(s32 i);
struct HSD_GObj;
/* dbDrawAxes returns 0 (r3 = -1 on its early exit); the wrappers below return its result, which their callers test. */
void dbDrawLineVerts(Vec3* pos, Vec3* nrm, GXColor* color);
s32 dbDrawAxes(u32 kind, Vec3* center, Vec3* dirA, Vec3* dirB);
/* the debug shapes' material / ambient colour pair (Hit_DrawCapsule .. Trigger_DrawCollision draw hit shapes with them) */
typedef struct LbDbgDrawColor {
    GXColor color;
    GXColor amb;
} LbDbgDrawColor;

extern LbDbgDrawColor var_dbMapRailColor; /* the rail pairs / rail points of the debug map */
void dbDrawCapsule(Vec3 a, Vec3 b, GXColor* mat, GXColor* amb, f32 scale);
void dbDrawQuad(Vec3* pos, Vec3* nrm, GXColor* color, GXColor* amb);
s32 dbRiderDrawAxes(struct HSD_GObj* gobj, u32 pass);
s32 dbRiderDrawInhaleAxes(struct HSD_GObj* gobj, s32 pass);
s32 dbRiderDrawVelocity(struct HSD_GObj* gobj, s32 pass); /* dbDrawVelocity's result (Rider_GX tests it) */
s32 dbRiderDrawStickDir(struct HSD_GObj* gobj, s32 pass); /* dbDrawDirection's result (Rider_GX tests it) */
s32 dbMachineDrawAxes(struct HSD_GObj* gobj, u32 pass);
s32 dbItemDrawAxes(struct HSD_GObj* gobj, u32 pass);
s32 dbEnemyDrawAxes(struct HSD_GObj* gobj, u32 pass);
s32 dbEnemyDrawVelocity(struct HSD_GObj* gobj, s32 pass);
s32 dbWeaponDrawAxes(struct HSD_GObj* gobj, u32 pass);
void dbWeaponInput(s32 port);
s32 dbMachineDrawVelocity(struct HSD_GObj* gobj, s32 pass);
s32 dbItemDrawVelocity(struct HSD_GObj* gobj, s32 pass);
s32 dbWeaponDrawVelocity(struct HSD_GObj* gobj, s32 pass);

struct Vec3;
void dbDbgMenuInit(void);
void dbDbgMenuResetState(void);
void dbDbgMenuCreateWindow(void);
void fn_dbIndexMenuUpdate(void);
void dbIndexMenuInput(s32 port);
void dbIndexMenuHide(void);
void dbIndexMenuShow(void);
void dbIndexMenuInit(void);
void dbRiderToggleFreeMove(struct HSD_GObj* gobj);
void dbRiderDrawCycleA(struct HSD_GObj* gobj);
void dbRiderDrawCycleB(struct HSD_GObj* gobj);
void dbRiderStartCopyShuffle(struct HSD_GObj* gobj);
void dbSpawnMachine(s32 player, s32 kind);
void dbMachineStartLegendaryAssembly(struct HSD_GObj* gobj, s32 machine, s32 player); /* gobj: the player's machine; machine: 0 = dragoon, 1 = hydra */
void dbRiderInfoInput(s32 port);
void fn_dbRiderInfoUpdate(void);
void dbRiderInfoInit(void);
s32 dbItemIsShown(void);
void dbItemHide(void);
void dbItemPrint(void); /* 0x8008134C, called by dbItemInput */
void dbEnemyDrawLines(void);
s32 dbEnemyIsShown(void);
void dbEnemyHide(void);
void dbEnemyShow(void);
s32 dbEnemyIsEnemyposPage(void);
void dbEnemyCloseEnemyposPage(void);
void dbEnemyOpenEnemyposPage(void);
void dbEnemyTogglePause(void);
s32 dbEnemyIsTracking(void);
void dbEnemyStopTracking(void);
void dbEnemyStartTracking(void);
void dbEnemyGetEnemyposDist(s32 slot, f32* arg1, f32* arg2);
void dbEnemyGetCourseDist(struct Vec3* v, f32* arg1, f32* arg2);
void dbEnemySetLine(struct Vec3* a, struct Vec3* b);
void dbEnemyDrawLine(void);
void dbFreezeGame(void);
void dbWeaponInit(void);
void dbAudioInit(void);
void dbAudioInput(s32 port);

struct DbgWin;
struct HSD_GObj;
s32 dbDrawVelocity(u32 kind, Vec3* pos, Vec3* vel);
s32 dbDrawDirection(u32 kind, Vec3* pos, Vec3* dir);
void dbDbgMenuInput(s32 port, u32 btn, u32 trig);
void dbTimeMenuPrint(void);
void dbRiderInfoPrint(struct DbgWin* menu);
void dbMachineDrawCycleA(struct HSD_GObj* gobj, u8 idx);
void dbMachineDrawCycleB(struct HSD_GObj* gobj, u8 idx);
void dbMachineInfoPrint(struct DbgWin* menu);
void dbItemShow(void);
void dbWeaponSetDrawFlags(struct HSD_GObj* owner, u8 val); /* compared with WeaponGObj_GetOwner; every caller passes a rider / machine GObj */
void dbAudioPrint(struct DbgWin* menu);

void dbTimeMenuInput(s32 port);
void dbTimeMenuHide(void);
void dbTimeMenuShow(void);
void dbTimeMenuInit(void);
void dbIndexMenuPrintAirRideCounters(void);

void dbIndexMenuPrintCityTrialCounters(void);
struct HSD_GObj;
struct LbDbgInfoTable;
void dbIndexMenuPrint(void);
void dbRiderInfoPrintRider(struct RdWork* p, struct HSD_GObj* gobj, struct DbgWin* con, struct LbDbgInfoTable* l);
void dbMachineInfoNextLevel(void);
void fn_8008108C(void);
void dbMachineInfoInit(void);
void dbCopyMachineKindNames(void* dst);
void dbItemInit(void);
void dbItemInput(s32 port);
void dbEnemyInput(s32 port);

/* the DbCommon.dat getters (dbinit.c), one prototype each */
LbDbgInfoTable** dbGetRiderInfoTables(void);
DbNameTable* dbGetRiderStateNames(void);
DbNameTable* dbGetRiderMotionNames(void);
char** dbGetMachineKindNames(void);
LbDbgInfoTable** dbGetMachineInfoTables(void);
DbNameTable* dbGetMachineStateNames(void);
DbNameTable* dbGetMachineActionNames(void);
DbNameTable* dbGetMachineMotionNames(void);
char** dbGetEnemyNames(void);
char** dbGetCopyNames(void);
char** dbGetStatNames(void);
char** dbGetTrapNames(void);
char** fn_dbGetVsNames(void);
char** dbGetCityTrialCounterLabels(void);
char** dbGetAirRideCounterLabels(void);
char** dbGetItemNames(void);
char** dbGetPositionKindNames(void);
char** dbGetGroundNames(void);
char** dbGetStageNames(void);

extern s32 db_mode;                         /* 0..10, stepped by the pad (db_RunEveryFrame) */
/* db_mode == 1 .. 10: which debug menu the pad drives */
BOOL dbIsModeIndex(void);
BOOL dbIsModeEffect(void);
BOOL dbIsModeEnemy(void);
BOOL dbIsModeItem(void);
BOOL dbIsModeAudio(void);
BOOL dbIsModeCamera(void);
BOOL dbIsModePosition(void);
BOOL dbIsModeTime(void);
BOOL dbIsModeCpu(void);
BOOL dbIsModeGround(void);
extern GXColor lbnet_sideAxisColor;         /* the debug axes' colours: side, */
extern GXColor lbnet_upAxisColor;           /* up */
extern GXColor lbnet_fwdAxisColor;          /* and forward */
extern LbDbgDrawColor* dbHurtColorTable[];

struct OSContext;
void db_GetGameLaunchButtonState(void);
void db_Setup(void);
void db_PrintEntityCounts(void);
void db_ClearFPUExceptions(void);
void db_SetupCrashHandler(void);
void db_RunEveryFrame(void);
void db_HSDPanicHandler(struct OSContext* ctx, ...);
void db_OSErrorHandler(s32 error, struct OSContext* ctx, ...);
#ifdef __cplusplus
}
#endif

#endif
