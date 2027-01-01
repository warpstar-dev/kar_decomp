#ifndef GAME_DBCAMERA_H
#define GAME_DBCAMERA_H

/*
 * dbcamera.c (dbcamera.c's notes; 0x8008AA0C..): the debug camera slots and their menu.
 * one layout for the per-function views of the slot array (.bss dbCameraSlots, 32 x 0x58)
 * and of the menu state (.bss dbCameraMenu, 0x28).  The 0x28 camera parameters are a struct of
 * their own: dbCameraStartFree copies them whole from CmMainData.param (+0x14) and camSetCObjParam takes a pointer, so they
 * are CmCameraParam (interest at 0: dbCameraLookAt's caller passes (&eye, &target) and the debug print shows "(eye)->(interest)" from +0xC then +0).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"
#include "game/grcoursespline.h"
#include "game/cmwork.h"
#include "sysdolphin/baselib/objalloctypes.h"

struct DbgWin;

typedef struct DbCameraFlags {
    u8 var_no_follow_rider : 1;  /* dbCameraFollowInput: the interest is not moved with the rider */
    u8 var_no_translate : 1;    /* the pad does not shift the camera */
    u8 rest : 6;
} DbCameraFlags;

/* 0x58: one camera slot */
typedef struct DbCamera {
    s32 state;              /* 0x00 */
    s32 slot;               /* 0x04 */
    CmCameraParam p;        /* 0x08 */
    Vec3 ofs;               /* 0x30 */
    Vec3 interest2;         /* 0x3C */
    Vec3 eye2;              /* 0x48 */
    DbCameraFlags flags;    /* 0x54 (dbCameraFollowInput works through a pointer to it) */
    u8 pad55[3];
} DbCamera;

/* 0x28: the camera menu: its five text windows (dbCameraCreateWindows opens them) and cursor
 * state. the names follow what each window prints and what the fields drive. */
typedef struct DbCameraMenu {
    struct DbgWin* menu;    /* 0x00: "camera (%d)", the command name and the o/x slot list (dbCameraPrintMenu) */
    struct DbgWin* edit;    /* 0x04: "camera (%d) REPLAY EDIT MODE" (dbCameraPrintEdit) */
    struct DbgWin* card;    /* 0x08: the memory-card prompts ("save memory card (slot%d)", dbCameraPrintCard) */
    struct DbgWin* error;   /* 0x0C: the dbCameraData.err message */
    struct DbgWin* param;   /* 0x10: the slot's "pos" / "int" / "fovy" readout (dbCameraProc) */
    s32 active;             /* 0x14: 1 while the menu is up (dbCameraMenuInput) */
    s32 editMode;           /* 0x18: set by the "edit replay" command (dbCameraEditReplay), cleared on leaving it */
    s16 camera;             /* 0x1C: the selected camera, printed "camera (%d)" (-1 = none) */
    s16 cursor;             /* 0x1E: the command under the cursor (dbCameraMenuCommands, 0..6; entry 0 is empty) */
    s16 timer;              /* 0x20: frames the param window stays up (300 after C stick / X / Y input) */
    s16 lock;               /* 0x22: frames X / Y are masked after the X+Y up-vector reset (30) */
    struct HSD_GObj* gobj;   /* 0x24: the menu's GObj (dbCameraCreateGObj: proc dbCameraProc, draw dbCameraDraw) */
} DbCameraMenu;

/* 0x8: one command of the camera menu (.data dbCameraMenuCommands: none, "edit replay" (dbCameraEditReplay), "replay 1",
 * "replay demo", "replay all", "replay spec", "replay spec2"); dbCameraMenuInput calls func(camera, port) on A */
typedef struct NameEntry {
    char* name;
    void (*func)(s32, s32);
} NameEntry;

/*
 * 0x9C: the camera-data state, .bss dbCameraData.
 * dbCameraInitData: HSD_ObjAllocInit(&alloc, 0x9C, 4): the 0x9C camera data blocks of the 0x100-entry table
 * (dbCameraBlockTable) come from this allocator.  0x65..0x80: the memory-card save/load
 * (dbCameraCardSave / dbCameraCardLoad state machines; gcpmemcard requests).
 */
typedef struct DbCameraData {
    HSD_ObjAllocData alloc;   /* 0x00 */
    u8 timer;                 /* 0x2C: the edit window's selected row blinks (shown while < 30, wraps after 60) */
    u8 pad2D;
    s16 row;                  /* 0x2E: the edit window's row under the cursor (">") */
    s16 cur;                  /* 0x30: the selected table entry (-1 = none; dbCameraClearBlocks) */
    s16 mode;                 /* 0x32: the edit window's "mode" row ("move", "shift", "remove", ... "usb-save", 0..8) */
    s16 memcard_step;                  /* 0x34: the next memory-card step (0 = idle) */
    u8 pad36[2];
    s32 btn;                  /* 0x38..0x40: the input saved while the "dose it save" prompt is up (dbCameraConfirmSave) */
    s32 trig;                 /* 0x3C */
    s32 rep;                  /* 0x40 */
    s16 err;                  /* 0x44: the memory-card error shown */
    s16 errTimer;             /* 0x46: 1200 frames */
    s16 pickMode;             /* 0x48: the course-position pick of the p0 / p1 rows (dbCameraEditInput menu types 2 / 3): 0 off,
                                 1 choosing a spline (all drawn, pos.id's blinking; dbCameraPickPath cycles pos.id), 2 a point on pos.id's
                                 spline (only it drawn), 3 the block's flags bit 1 / 2 is set; dbCameraEditRange0Path / dbCameraEditRange1Path store
                                 pos only in 2 / 3 */
    u8 pad4A[2];
    CoursePos pos;            /* 0x4C: the picked course position (id -1 at init); dbCameraEditRange0Path / dbCameraEditRange1Path copy it to
                                 CmRegion.p0 / p1 */
    Vec3 savedEye2;           /* 0x58: the slot's eye2 saved by dbCameraPickPath; the p0 / p1 rows put it back while var_saved_eye_valid */
/* 0x64 */
    u8 var_saved_eye_valid : 1; /* 0x80: savedEye2 is set (dbCameraPickPath) */
    u8 var_region_on : 1;     /* 0x40: the camera runs dbCameraEditBlock (set after camSwitchToReplayRegion starts it, cleared after
                                 camSwitchToObjective; the edit window then shows dist..angleRight) */
    u8 var_all_regions : 1;   /* 0x20: set by the type-0 rows, cleared by type 1: dbCameraProc (mode 4) enters any block's region,
                                 without it only the edited one's */
    u8 windows_hidden : 1;    /* 0x10: the edit / card / error windows are hidden (toggled by input in dbCameraEditInput) */
    u8 : 4;
    u8 cardChan;              /* 0x65: the memory-card channel */
    u8 cardState;             /* 0x66: the save / load state (0 = idle) */
    u8 pad67;
    s32 cardReq;              /* 0x68: the gcpmemcard request id */
    u32 save_step;            /* 0x6C: memcard_step after a save (dbCameraCardSave) */
    u32 load_step;            /* 0x70: memcard_step after a load (dbCameraCardLoad) */
    u32 nofile_step;          /* 0x74: memcard_step after a load that ends with error 10 ("no file"; 0 = report it): the usb-conv
                               * loop's 9 = skip to the next course (dbCameraLoadCourse) */
    u32 broken_step;          /* 0x78: memcard_step after error 12 ("broken data"; 0 = report it): the usb-conv loop's 13 =
                               * the "%s: broken file" (b)abort (a)skip prompt */
    s32 course;               /* 0x7C: grGetCurrentCourseKind(): the save record index */
    s32 conv_course;          /* 0x80: the course kind the "usb-conv" mode (dbCameraStartUsbConv) is loading: 0 at start, the
                               * "%s: load" / "%s: usb conv" prompts name it (dbCameraGetCourseName), +1 per course while < 28, -1 when done */
    /* 0x84..0x98: what the region camera (cmreplay camReplayRegionUpdate) measured in its last frame for the edit
     * window (dbCameraPrintEdit shows them while var_region_on); set through dbCameraSetDist..dbCameraSetAngleRight,
     * one each */
    f32 dist;                 /* 0x84: |pos - target|, the camera's distance (flags 0x40 / 0x80 zoom rows; "(%d)") */
    f32 fovOffset;            /* 0x88: subtracted from the region's fov (flags 0x80: 0.1 x camDist ("max fov-") x |pos - target| / (0.1 x maxDist), at most 0.1 x camDist) */
    f32 angleUp;              /* 0x8C: the vertical angle above the base when positive (before the CmRegion.limitUp clamp; degrees shown) */
    f32 angleDown;            /* 0x90: the vertical angle below the base, negative (before the limitDown clamp) */
    f32 angleLeft;            /* 0x94: the horizontal angle on the limitLeft side */
    f32 angleRight;           /* 0x98: the horizontal angle on the limitRight side */
} DbCameraData; /* size 0x9C */

/* 0xC: one entry of the per-spline table dbCameraSplineRanges (dbCameraInitTables): the course rate at the
 * spline's two ends (grFindNearestCoursePosition of t = 0 / 1) */
typedef struct DbCameraSplineRange {
    s32 id;
    f32 start;
    f32 end;
} DbCameraSplineRange;

/* The db camera data blocks are CmRegion (game/cmwork.h).  dbCameraEditBlock is the block being edited (reset
 * from dbCameraDefaultBlock); dbCameraSave saves the used blocks back to back (count + blocks) for the memory card and
 * dbCameraUnpackBlocks loads them.  p0 / p1 rate = t scaled into that spline's range unless flags bit 1 / 2 is set. */

/* 0x8: one entry of the block table */
typedef struct DbCameraEntry {
    CmRegion* block;     /* 0x0 */
    s32 fromData;        /* 0x4: 1 = block is the stage's own region (camReplayGetRegions; the edit window prints "(dat)", else
                          * "(edit)"); such a block is not the allocator's and is not freed */
} DbCameraEntry;

/* .sbss tables dbCameraInitTables allocates (0x800 = the 0x100 block entries, 0xC00 = 0x100 spline ranges) */

struct HSD_GObj;
void dbCameraTranslate(s32 idx, f32 dx, f32 dy);
void dbCameraTranslateFollow(s32 idx, Vec3* off, f32 dx, f32 dy);
void dbCameraOrbit(Vec3* eye, Vec3* interest, Vec3* up, f32 dx, f32 dy);
void dbRotateLightDir(Vec3* dir, f32 dx, f32 dy); /* a light direction turned by the stick with dbCameraOrbit around the origin, normalized again */
void dbCameraOrbitFollow(s32 idx, Vec3* ofs, f32 dx, f32 dy);
void dbCameraFreeInput(s32 idx, u32 btn, s32 unused, f32 dx, f32 dy);
void dbCameraFollowInput(s32 idx, u32 buttons, s32 unused, s32 trig, f32 x, f32 y);
void dbCameraStop(s32 idx);
void dbCameraStartFree(s32 idx);
void dbCameraStartFollow(s32 idx);
void dbCameraCreateWindows(void);
void dbCameraPrintMenu(void);
s32 dbCameraPrintData(CmMainData* p, s32 x);
void dbCameraSetParam(s32 idx, Vec3* eye, Vec3* interest, Vec3* up, f32* fov);
void dbCameraInitCard(void);
void dbCameraInitData(void);
void dbCameraEditInput(s32 idx);
void dbCameraPrintCard(void);
void dbCameraPrintEdit(void);
void dbCameraDraw(struct HSD_GObj* gobj, u32 mode);
void dbCameraProc(struct HSD_GObj* gobj);
void dbCameraCreateGObj(void);
void dbCameraSortBlocks(void);
void dbCameraGetDate(char* buf);
void* dbCameraGetCourseName(s32 i);
void dbCameraCardSave(void);
void dbCameraCardLoad(void);
void dbCameraClearBlocks(void);
s32 dbCameraUnpackBlocks(s32 id);
s32 dbCameraSave(void);
s32 dbCameraLoad(void);
s32 dbCameraLoadCourse(s32 course);
s32 dbCameraStartUsbConv(void);

void dbCameraLookAt(Vec3* eye, Vec3* interest, Vec3* up);

void dbCameraInit(void);
void dbCameraMenuInput(s32 port);

void fn_dbPostRender(void);
void dbCameraSetDist(f32 dist);
void dbCameraSetFovOffset(f32 fovOffset);
void dbCameraSetAngleUp(f32 angleUp);
void dbCameraSetAngleDown(f32 angleDown);
void dbCameraSetAngleLeft(f32 angleLeft);
void dbCameraSetAngleRight(f32 angleRight);

BOOL dbCameraIsActive(struct HSD_GObj* gobj);
void dbCameraInput(s32 idx, s32 buttons, s32 trig, s32 rep, f32 x, f32 y);

/* dbcamera.c functions its tables and earlier functions use before their definitions (the 25-row menu handler table
 * dbCameraEditRowTable takes dbCameraEditMode..dbCameraEditProgram). */
void dbCameraReplay1(s32 camera);
void dbCameraReplayDemo(s32 camera);
void dbCameraReplayAll(s32 camera);
void dbCameraReplaySpec(void);
void dbCameraReplaySpec2(void);
void dbCameraEditReplay(s32 camera, s32 port);
s32 dbCameraEditMode(s32 btn, s32 trig, s32 rep);
s32 dbCameraEditNo(s32 btn, s32 trig, s32 rep);
s32 dbCameraEditRange0(s32 btn, s32 trig);
s32 dbCameraEditRange1(s32 btn, s32 trig);
s32 dbCameraEditRange0Path(s32 btn, s32 trig, f32 stick);
s32 dbCameraEditRange1Path(s32 btn, s32 trig, f32 stick);
s32 dbCameraEditCam0(s32 btn, s32 trig);
s32 dbCameraEditCam1(s32 btn, s32 trig);
s32 dbCameraEditFollow(s32 btn, s32 trig);
s32 dbCameraEditZoom(s32 btn, s32 trig);
s32 dbCameraEditMaxDist(s32 btn, s32 trig);
s32 dbCameraEditCamDist(s32 btn, s32 trig);
s32 dbCameraEditRadius(s32 btn, s32 trig);
s32 dbCameraEditMove(s32 btn, s32 trig);
s32 dbCameraEditSpeed(s32 btn, s32 trig);
s32 dbCameraEditLimitUp(s32 btn, s32 trig);
s32 dbCameraEditLimitDown(s32 btn, s32 trig);
s32 dbCameraEditLimitLeft(s32 btn, s32 trig);
s32 dbCameraEditLimitRight(s32 btn, s32 trig);
s32 dbCameraEditTimeout(s32 btn, s32 trig);
s32 dbCameraEditProb(s32 btn, s32 trig);
s32 dbCameraEditProgram(s32 btn, s32 trig);
s32 dbCameraCardInput(s32 btn, s32 trig, s32 rep, f32 x, f32 y);
void dbCameraInitTables(void);
void dbCameraResetBlock(void*);
s32 dbCameraConfirmSave(s32, s32, s32);

extern DbCameraData dbCameraData;

extern CmRegion dbCameraEditBlock;

extern CmRegion dbCameraDefaultBlock; /* the default db camera block (dbcamera.c) */

#endif
