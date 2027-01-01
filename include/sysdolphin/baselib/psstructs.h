#ifndef SYSDOLPHIN_BASELIB_PSSTRUCTS_H
#define SYSDOLPHIN_BASELIB_PSSTRUCTS_H

/*
 * The HSD particle system's structures (sysdolphin particle.c / psappsrt.c / psdisp.c): generators
 * (HSD_Generator), particles (HSD_Particle) and the application SRT a generator / particle family
 * is placed by (HSD_psAppSRT). Names and order follow Melee's psstructs.h (refs/melee); the offsets
 * are KAR's own:
 *   HSD_Generator: Melee's layout unchanged (0x60 aux union; rect.flag at 0x90 is read).
 *   HSD_Particle: Melee's layout up to rotateTarget (0x64), then one extra f32 at 0x68 (rotateAccel, the
 *     rotation acceleration), so primColRemain .. callback sit 4 bytes later than in Melee
 *     (gen 0x8C, appsrt 0x90: psKillAllParticle), and KAR adds 0x9C..0xAF (interpreter-only, unnamed).
 *   HSD_psAppSRT: rot is followed by a word (0x20: Quaternion-sized slot), an extra Vec3 at 0x30,
 *     status/frameNum/usedCount at 0x3C/0x3D/0x3E, mmtx 0x40, and no x6C..x98 block: freefunc 0x78,
 *     idnum 0x7C.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"

typedef struct HSD_JObj HSD_JObj;
typedef struct HSD_Particle HSD_Particle;
typedef struct HSD_Generator HSD_Generator;
typedef struct HSD_psAppSRT HSD_psAppSRT;

/* size: 0x1C (texTable is open-ended) */
typedef struct HSD_PSTexGroup {
    /* 0x00 */ u32 num;
    /* 0x04 */ u32 fmt;
    /* 0x08 */ u32 tlutfmt;
    /* 0x0C */ u32 width;
    /* 0x10 */ u32 height;
    /* 0x14 */ u16 palnum;
    /* 0x16 */ u16 palflag;
    /* 0x18 */ u8* texTable[1];
} HSD_PSTexGroup;

/* size: 0x8 (formTable is open-ended) */
typedef struct HSD_PSFormGroup {
    /* 0x00 */ u32 num;
    /* 0x04 */ u8* formTable[1];
} HSD_PSFormGroup;

/* size: 0x40 (cmdList is open-ended) */
typedef struct HSD_PSCmdList {
    /* 0x00 */ u16 type;
    /* 0x02 */ u16 texGroup;
    /* 0x04 */ u16 genLife;
    /* 0x06 */ u16 life;
    /* 0x08 */ u32 kind;
    /* 0x0C */ f32 grav;
    /* 0x10 */ f32 fric;
    /* 0x14 */ f32 vx;
    /* 0x18 */ f32 vy;
    /* 0x1C */ f32 vz;
    /* 0x20 */ f32 radius;
    /* 0x24 */ f32 angle;
    /* 0x28 */ f32 random;
    /* 0x2C */ f32 size;
    /* 0x30 */ f32 param1;
    /* 0x34 */ f32 param2;
    /* 0x38 */ f32 param3;
    /* 0x3C */ u8 cmdList[1];
} HSD_PSCmdList;

/* size: 0xC */
typedef struct HSD_PSUserFunc {
    /* 0x0 */ int (*hookCreate)(HSD_Particle* pp);
    /* 0x4 */ int (*hookDelete)(HSD_Particle* pp); /* psKillAllParticle calls it after unlinking */
    /* 0x8 */ int (*setUserData)(HSD_Particle* pp, u8, f32);
} HSD_PSUserFunc;

/* size: 0x80 */
struct HSD_psAppSRT {
    /* 0x00 */ HSD_psAppSRT* next;
    /* 0x04 */ HSD_Generator* gp;
    /* 0x08 */ Vec3 translate;
    /* 0x14 */ Quaternion rot; /* KAR: a quaternion (EffectHandle_SetRotation / EffectHandle_SetOrientation) */
    /* 0x24 */ Vec3 scale;
    /* 0x30 */ Vec3 translate_ofs; /* KAR: added to translate when psdisp builds mmtx (HSD_MtxSRT); 0 from psAddGeneratorAppSRT_begin */
    /* 0x3C */ u8 status;
    /* 0x3D */ u8 frameNum;
    /* 0x3E */ u16 usedCount;
    /* 0x40 */ Mtx mmtx;
    /* 0x70 */ f32 ssx;
    /* 0x74 */ f32 ssy;
    /* 0x78 */ void (*freefunc)(HSD_psAppSRT* srt);
    /* 0x7C */ u16 idnum;
    /* 0x7E */ u8 var_billboard;  /* u8 (psdisp.c / psinterpret.c read it unsigned) */
};

/* size: 0xB0 */
struct HSD_Particle {
    /* 0x00 */ HSD_Particle* next;
    /* 0x04 */ u32 kind;
    /* 0x08 */ u8 bank;
    /* 0x09 */ u8 texGroup;
    /* 0x0A */ u8 poseNum;
    /* 0x0B */ u8 palNum;
    /* 0x0C */ u16 sizeCount;
    /* 0x0E */ u16 primColCount;
    /* 0x10 */ u16 envColCount;
    /* 0x12 */ GXColor primCol;
    /* 0x16 */ GXColor envCol;
    /* 0x1A */ u16 cmdWait;
    /* 0x1C */ u8 loopCount;
    /* 0x1D */ u8 linkNo;
    /* 0x1E */ u16 idnum;
    /* 0x20 */ u8* cmdList;
    /* 0x24 */ u16 cmdPtr;
    /* 0x26 */ u16 cmdMarkPtr;
    /* 0x28 */ u16 cmdLoopPtr;
    /* 0x2A */ u16 life;
    /* 0x2C */ Vec3 vel;
    /* 0x38 */ f32 grav;
    /* 0x3C */ f32 fric;
    /* 0x40 */ Vec3 pos;
    /* 0x4C */ f32 size;
    /* 0x50 */ f32 rotate;
    /* 0x54 */ u16 aCmpCount;
    /* 0x56 */ u8 aCmpMode;
    /* 0x57 */ u8 aCmpParam1;
    /* 0x58 */ u8 aCmpParam2;
    /* 0x59 */ u8 pJObjOfs;
    /* 0x5A */ u16 matColCount;
    /* 0x5C */ u16 ambColCount;
    /* 0x5E */ u16 rotateCount;
    /* 0x60 */ f32 sizeTarget;
    /* 0x64 */ f32 rotateTarget;
    /* 0x68 */ f32 rotateAccel; /* KAR-only: cmd 0xF3 reads it after rotateTarget; each frame rotate += rotateTarget, rotateTarget +-= rotateAccel */
    /* 0x6C */ u16 primColRemain;
    /* 0x6E */ u16 envColRemain;
    /* 0x70 */ GXColor primColTarget;
    /* 0x74 */ GXColor envColTarget;
    /* 0x78 */ u16 matColRemain;
    /* 0x7A */ u16 ambColRemain;
    /* 0x7C */ u16 aCmpRemain;
    /* 0x7E */ u8 aCmpParam1Target;
    /* 0x7F */ u8 aCmpParam2Target;
    /* 0x80 */ u8 matRGB;
    /* 0x81 */ u8 matA;
    /* 0x82 */ u8 ambRGB;
    /* 0x83 */ u8 ambA;
    /* 0x84 */ u8 matRGBTarget;
    /* 0x85 */ u8 matATarget;
    /* 0x86 */ u8 ambRGBTarget;
    /* 0x87 */ u8 ambATarget;
    /* 0x88 */ f32 trail;
    /* 0x8C */ HSD_Generator* gen;
    /* 0x90 */ HSD_psAppSRT* appsrt;
    /* 0x94 */ f32* userdata;
    /* 0x98 */ int (*callback)(HSD_Particle* pp);
    /* 0x9C */ u16 vel_flags; /* KAR-only: 1 = skip this frame's move (efPtclOnCreate has just set vel;
                                * psInterpretParticle clears it), 2 = vel2 is applied (efPtclOnCreate from
                                * EfObj.vel2, GameEffect_PtclFollowHandle) */
    /* 0x9E */ u16 x9E;
    /* 0xA0 */ Vec3 vel2; /* KAR-only: a second velocity psInterpretParticle adds to pos after vel while vel_flags 2, scaled by fric2 every frame */
    /* 0xAC */ f32 fric2; /* KAR-only: vel2's per-frame factor (EfObj.fric2; 1.0 from GameEffect_PtclFollowHandle) */
};

typedef struct auxDisc {
    f32 minAngle;
    f32 maxAngle;
} auxDisc;

typedef struct auxLine {
    f32 x2;
    f32 y2;
    f32 z2;
} auxLine;

typedef struct auxTornado {
    f32 vel;
} auxTornado;

typedef struct auxRect {
    f32 x, y, z;
    f32 xx, xy, xz;
    f32 yx, yy, yz;
    f32 zx, zy, zz;
    u16 flag;
} auxRect;

typedef struct auxCone {
    f32 minAngle;
    f32 maxAngle;
    f32 height;
} auxCone;

typedef struct auxSphere {
    f32 speed;
    f32 latMid;
    f32 latRange;
    f32 lonMid;
    f32 lonRange;
} auxSphere;

/* size: 0x94 */
struct HSD_Generator {
    /* 0x00 */ HSD_Generator* next;
    /* 0x04 */ u32 kind;
    /* 0x08 */ f32 random;
    /* 0x0C */ f32 count;
    /* 0x10 */ HSD_JObj* jobj;
    /* 0x14 */ u16 genLife;
    /* 0x16 */ u16 type;
    /* 0x18 */ u8 bank;
    /* 0x19 */ u8 linkNo;
    /* 0x1A */ u8 texGroup;
    /* 0x1B */ u8 dummy;
    /* 0x1C */ u16 idnum;
    /* 0x1E */ u16 life;
    /* 0x20 */ u8* cmdList;
    /* 0x24 */ Vec3 pos;
    /* 0x30 */ Vec3 vel;
    /* 0x3C */ f32 grav;
    /* 0x40 */ f32 fric;
    /* 0x44 */ f32 size;
    /* 0x48 */ f32 radius;
    /* 0x4C */ f32 angle;
    /* 0x50 */ u32 numChild;
    /* 0x54 */ HSD_psAppSRT* appsrt;
    /* 0x58 */ HSD_PSUserFunc* userfunc;
    /* 0x5C */ void (*callback)(HSD_Generator* gp); /* KAR: void (the effect generator-kill callback efOnGeneratorEnd); Melee int */
    /* 0x60 */ union {
        auxDisc disc;
        auxLine line;
        auxTornado tornado;
        auxRect rect;
        auxCone cone;
        auxSphere sphere;
    } aux;
};

#endif
