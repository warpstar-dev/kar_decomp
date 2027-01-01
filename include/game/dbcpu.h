#ifndef GAME_DBCPU_H
#define GAME_DBCPU_H

/*
 * the CPU debug menu (0x80096CBC..0x80098940; its window is titled "cpu"; no file string, so the file name is
 * unproven: kar_wj puts these functions in dbcamera). One state block, .bss dbCpu (0x58):
 * mode 0 picks a CPU rider (cpGlobal.cpuBuff[sel]), mode 1 edits the obstacle spheres ("obstacle %d/%d"), mode 2 the
 * good points ("good %d/%d", kind "pass"/"push"/"wait"); cmd is the edit menu entry ("new", .., "del", "init",
 * "save"; -1 = moving the point). The five views (dbCpuInit init, dbCpuInput input, dbCpuPrint text,
 * dbCpuCreateWindow menu, dbCpuDraw draw) agree on every offset.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"

struct DbgWin;
struct CpObstacle;
struct CpGood;

typedef struct DbCpu {
    /* 0x00 */ s32 active;               /* set while the menu is up (dbIsModeCpu), the draw tests it */
    /* 0x04 */ s32 x4;                   /* 1 at init */
    /* 0x08 */ struct DbgWin* menu;      /* dbCreateTextWindow(.., dbCpuPrint) */
    /* 0x0C */ s32 sel;                  /* rider index (mode 0) or point index; -1 = none */
    /* 0x10 */ s32 mode;
    /* 0x14 */ s32 cmd;
    /* 0x18 */ s32 entry;                /* which CpWork slot the draw shows: -1 all, -2 the ranges `id` and `br` instead */
    /* 0x1C */ Vec3 pos;                 /* the point being edited (" %1.2f %1.2f %1.2f %1.1f") */
    /* 0x28 */ f32 r;
    /* 0x2C */ s32 kind;                 /* the good point's kind (0..2) */
    /* 0x30 */ struct CpObstacle* obstacle; /* 64 entries (HSD_Alloc(0x400)) */
    /* 0x34 */ s32 obstacleNum;
    /* 0x38 */ struct CpGood* good;      /* 64 entries (HSD_Alloc(0x500)) */
    /* 0x3C */ s32 goodNum;
    /* 0x40 */ Vec3 eye;                 /* camera 0's CObj (HSD_CObjGetEyePosition / GetInterest) */
    /* 0x4C */ Vec3 interest;
} DbCpu; /* size 0x58 */

extern DbCpu dbCpu;

struct HSD_GObj;
struct CpWork;
void dbCpuPrint(struct DbgWin* m);
void dbCpuCreateWindow(void);
void dbCpuDrawAxes(Vec3* pos, GXColor* color, f32 lz, f32 ly, f32 lx);
void dbCpuDrawTarget(struct CpWork* cp, u32 pass);
void dbCpuDraw(struct HSD_GObj* gobj, u32 pass);

void dbCpuCreateGObj(void);

void dbRecordRandSeed(void);
void dbResetRandSeed(void);
struct DispItem* dbPrintRandSeed(void);

#ifdef __cplusplus
extern "C" {
#endif
void dbCpuInit(void);
void dbCpuInput(s32 port);
#ifdef __cplusplus
}
#endif

#endif
