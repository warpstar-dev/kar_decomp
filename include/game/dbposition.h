#ifndef GAME_DBPOSITION_H
#define GAME_DBPOSITION_H

/*
 * dbposition.c (0x80084BF0..): the position debugger - stored race positions shown as GObjs, saved / loaded
 * through a debug window ("Save Start" / "Save End" / "Save Error").
 * one layout for the 27 per-function views of its work (.bss dbPosWork, 0x94; every offset agreed), of the 0x3C stored
 * position records (points = [kind][500]) and of the 0x8C "Position Data" user_data of the position GObjs ("Coldn't
 * Alloc Position Data(%d)!!").  The 0x70 flag bits are signed: the s8 views' loads (sign-extended 1-bit reads) decide,
 * the u8 views compile the same.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/gobjtypes.h"

struct DbgWin;
struct MpColl;

/* the kinds (DbPosWork.kind / DbPosPoint.kind, 0..8) are the stage position lists dbPositionLoad loads and
 * dbPositionGetFileName names the save file after: start, enemy, item, itemarea, event, vehicle, vehiclearea, gdead,
 * yakumono. itemarea / vehiclearea (3 / 6) are areas: their points come in pairs (grGetItemAreapos gives both ends). */
typedef struct DbPosPoint {
    HSD_GObj* gobj;          /* 0x00: the position GObj shown for it (dbPositionCreate); NULL = free slot */
    s32 index;               /* 0x04: its slot in points[kind] (dbPositionPack renumbers) */
    s32 id;                  /* 0x08: the stage-data id the grGet*Areapos getters are called with (area kinds: index / 2) */
    s32 xC;
    f32 x10;
    s32 kind;                /* 0x14: -1 = empty (dbPositionOpen) */
    Vec3 up;                 /* 0x18 / 0x24 / 0x30: the up vector, forward vector and position the grGet*pos getters */
    Vec3 fwd;                /* fill (pos, fwd, up) and dbPositionWrite writes back out ("  {%.3f,%.3f,%.3f}") */
    Vec3 pos;
} DbPosPoint; /* 0x3C: one stored position (the Position Data copies index..pos from it) */

/* 0x10: the sphere dbPositionSetSphere / dbPositionMoveArea / dbPositionMovePoint put on a position (dbpos_sphere: radius 1, no offset;
 * mpInitSphere gets the radius and the offset, its y raised by the radius in mode 2) */
typedef struct DbPosSphere {
    f32 radius;
    Vec3 offset;
} DbPosSphere;

typedef struct DbPosData {
    HSD_GObj* gobj;          /* 0x00: the GObj this is the user_data of */
    s32 index;               /* 0x04..0x30: as DbPosPoint */
    s32 id;
    s32 xC;
    f32 x10;
    s32 kind;
    Vec3 up;                 /* 0x18: drawn as the up axis (dbPositionDraw), replaced by the ground normal (grGetFaceNormal) */
    Vec3 fwd;                /* 0x24: drawn as the forward axis; side = up x fwd */
    Vec3 pos;                /* 0x30: shown as " X / Y / Z  %.3f" (dbPositionUpdateMenu) */
    Vec3 savedUp;            /* 0x3C..0x54: the last committed up / fwd / pos (dbPositionCreate, dbPositionCommit); */
    Vec3 savedFwd;           /* dbPositionMoveArea / dbPositionMovePoint restore up / fwd from them */
    Vec3 savedPos;
    Vec3 move;               /* 0x60: this frame's move (dbPositionMoveArea / dbPositionMovePoint; dbPositionMove adds it to pos) */
    struct MpColl* sphere;     /* 0x6C: the position's mp sphere (mpAllocSphereHandle) */
    u8 hidden : 1;           /* 0x70: axes not drawn (dbPositionDraw); the blink (dbPositionBlink) toggles it */
    u8 sphereMode : 2;       /* 0 = no sphere, 1 / 2 = sphere (2: raised by its radius; dbPositionSetSphere) */
    u8 rest : 5;
    u8 pad71[3];
    s8 blinkOn;              /* 0x74..0x7C: dbPositionBlink(gobj, time, count) blink state: on/off, frames left, */
    u8 pad75[3];             /* blinks done (cleared together by dbPositionBlinkReset) */
    s32 blinkTimer;
    s32 blinkCount;
    GXColor sideColor;            /* 0x80..0x88: the colours of the three axes dbPositionDraw draws (side / up / forward); */
    GXColor upColor;            /* dbPositionSetColors sets them */
    GXColor fwdColor;
} DbPosData; /* 0x8C: one position GObj's user_data, "Position Data" (HSD_ObjAlloc'd from dbpos_data_alloc_data) */

typedef struct DbPosWork {
    u8 active;               /* 0x00: the editor is open (dbPositionOpen sets, dbPositionClose clears, dbPositionIsActive returns) */
    u8 pad1[7];
    HSD_GObj* pair;          /* 0x08: the other end of the selected area (kind 3 / 6) */
    HSD_GObj* cur;           /* 0x0C: the selected position (the camera follows it) */
    HSD_GObj* cursor;        /* 0x10: the free cursor position (dbPositionCreateCursor; shown as "----") */
    s32 port;                /* 0x14: the controller driving it */
    f32 stickX;              /* 0x18..0x24: that pad's nml_stickX/Y, nml_subStickX/Y with dead zone and clamp */
    f32 stickY;              /* (dbPositionMove) */
    f32 subStickX;
    f32 subStickY;
    f32 camDist;             /* 0x28: camera eye - interest distance kept while following cur */
    f32 x2C;
    s32 index;               /* 0x30: the slot in points[kind]; 500 = "Load", 501 = "Save" */
    s32 prevIndex;           /* 0x34 / 0x40: index / kind last shown (the menu redraws when they change) */
    s32 nextId;              /* 0x38: the id dbPositionRequest gives a new point (++ per placed area) */
    s32 kind;                /* 0x3C: the position list being edited (0..8, see above) */
    s32 prevKind;
    struct DbgWin* menu; /* 0x44 the position window (dbCreateTextWindow; "Save Start" / "Save End" ..) */
    DbPosPoint (*points)[500]; /* 0x48: [kind][500] (HSD_ObjAlloc'd 9 * 500 * 0x3C) */
    s32 count[9];            /* 0x4C: points per kind ("Max %4d") */
    s8 isArea : 1;           /* 0x70: kind is 3 or 6 */
    s8 placing_area : 1; /* the first point of an area pair is placed, the next press commits it */
    s8 area_rotated : 1; /* the pair's direction was turned by hand: the commit keeps it (dbPositionCommitAreaDir), dbPositionDraw shows its axes */
    s8 redraw : 1;           /* forces the menu redraw (dbPositionUpdateMenu) */
    s8 blink : 1;            /* cur (and pair) blink (dbPositionBlink) armed for deletion */
    s8 sphereMode : 2;       /* the sphereMode new positions get (dbPositionSetSphere with arg 1) */
    s8 f01 : 1;
    u8 pad71[3];
    s32 saveState;           /* 0x74: -1 "Save Error", 1 "Save Start" (dbPositionWrite runs), 2 "Save End" */
    s32 x78;
    s32 rowCount;            /* 0x7C: A on the cursor (point kinds) places this many points, rowSpacing apart along the
                                cursor's side axis (up x fwd); dbPositionOpen sets 1 */
    s32 x80;
    s32 x84;
    f32 rowSpacing;          /* 0x88: dbPositionOpen sets 1.0 */
    f32 x8C;
    f32 x90;
} DbPosWork;

/* 0x14: one row of dbpos_table: per stage (key; -1 ends the table), the dbpos_names index the save file name ends in
 * for each start / enemy / item / vehicle position id (st*posId; -1 = none) */
typedef struct DbPosEntry {
    s32 key;
    u8 start[4];
    u8 enemy[4];
    u8 item[4];
    u8 vehicle[4];
} DbPosEntry;

/* the functions dbposition.c exports */
void dbPositionInit(void);
void dbPositionUpdateMenu(void);
void dbPositionInputArea(s32 port);
void dbPositionInputPoint(s32 port);
void dbPositionUpdate(s32 port);
s32 dbPositionIsActive(void);
void dbPositionOpen(s32 port);
void dbPositionClose(void);
s32 dbPositionFindPoint(HSD_GObj* gobj);
void dbPositionSelectFree(void);
void dbPositionPack(void);
void dbPositionGetFileName(char* buf, u32 kind);
void dbPositionSetSaveError(void);
void dbPositionWrite(s32 idx);
void dbPositionLoad(s32 kind);
void dbPositionSetColors(HSD_GObj* gobj, GXColor* a, GXColor* b, GXColor* c);
void dbPositionDraw(HSD_GObj* gobj, u32 pass);
void dbPositionShow(HSD_GObj* gobj);
void dbPositionCommit(void);
HSD_GObj* dbPositionCreate(DbPosPoint* e, s32 port);
void dbPositionResetCursor(void);
HSD_GObj* dbPositionCreateCursor(s32 unused, s32 index, s32 kind);
HSD_GObj* dbPositionRequest(void);
void dbPositionFreeData(void* data);
void dbPositionFree(HSD_GObj* gobj);
void dbPositionDelete(HSD_GObj* gobj);
void dbPositionFreeAll(void);
void dbPositionFreeSphere(DbPosData* d);
void dbPositionSetSphere(HSD_GObj* gobj, s32 arg1);
void dbPositionClearSphere(HSD_GObj* gobj, s32 arg1);
void dbPositionAlignToGround(HSD_GObj* gobj);
void dbPositionResetAxes(HSD_GObj* gobj);
void dbPositionReload(HSD_GObj* gobj);
void dbPositionCalcRotatedCorners(Vec3* out0, Vec3* out1);
void dbPositionCommitAreaDir(void);
void dbPositionMoveArea(DbPosData* data);
void dbPositionMovePoint(DbPosData* data);
void dbPositionMove(void);
void dbPositionBlinkReset(HSD_GObj* gobj);
s32 dbPositionBlink(HSD_GObj* gobj, s32 time, s32 count);

struct HSD_GObj;
void dbAudioCreateWindow(void);
void dbAudioDraw(struct HSD_GObj* gobj, u32 pass);
void dbAudioCreateGObj(void);

#endif
