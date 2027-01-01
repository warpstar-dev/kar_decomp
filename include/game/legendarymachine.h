#ifndef GAME_LEGENDARYMACHINE_H
#define GAME_LEGENDARYMACHINE_H

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/objalloctypes.h"

struct HSD_JObj;

/* The Legendary Air Ride machine assembly cutscene (the LegendaryMachine_* functions at 0x80283838..0x80284004:
 * LegendaryMachine_CreateAssembly, LegendaryMachine_AssemblyThink, LegendaryMachine_LoadAssemblyArchive, ...).  vcStartLegendaryAssembly and Machine_OnTouchItem fill an
 * argument and call LegendaryMachine_StartAssembly, which hands it to LegendaryMachine_CreateAssembly; that allocates
 * the assembly state (LegendaryMachine_AssemblyStateAllocData pool) as the user data of a GObj whose proc is
 * LegendaryMachine_AssemblyThink. */

/* the archive's vsData public (vsDataDragoon / vsDataHydra; karchipelago docs): two model descs
 * {joint, FigaTree, MatAnimJoint} and the camera-animation desc */
struct CmAnimDesc;
typedef struct LegendaryMachineModelDesc {
    struct HSD_Joint* joint;
    struct FigaTree* tree;
    struct HSD_MatAnimJoint* matanim;
} LegendaryMachineModelDesc;
typedef struct LegendaryMachineVsData {
    LegendaryMachineModelDesc* glow; /* anchors the camera and gives the end frame */
    LegendaryMachineModelDesc* parts;
    struct CmAnimDesc** camera; /* *camera: the assembly camera animation (camCreateAnimCamera, cmlib.c's CmAnimDesc) */
} LegendaryMachineVsData;

/* LegendaryMachine_StartAssembly / LegendaryMachine_CreateAssembly's argument (filled by vcStartLegendaryAssembly and
 * Machine_OnTouchItem from the machine's VcWork) */
typedef struct LegendaryMachineAssemblyArg {
    /* 0x00 */ s32 machine; /* 0: Dragoon, 1: Hydra (callers) */
    /* 0x04 */ u8 player;
    u8 pad5[3];
    /* 0x08 */ Vec3 pos;
    /* 0x14 */ Vec3 forward;
    /* 0x20 */ Vec3 up;
} LegendaryMachineAssemblyArg; /* size 0x2C */

/* the proc's user data (LegendaryMachine_AssemblyStateAllocData pool): LegendaryMachine_CreateAssembly stores the GObj
 * in gobj, the argument's player / machine / position / forward / up, the archive's vsData, timer 0x1C and state 1 */
typedef struct LegendaryMachineAssemblyState {
    /* 0x00 */ HSD_GObj* gobj;
    /* 0x04 */ HSD_GObj* parts_model;  /* from vsData->parts */
    /* 0x08 */ HSD_GObj* glow_model;   /* from vsData->glow */
    /* 0x0C */ u8 player;
    u8 padD[3];
    /* 0x10 */ s32 camera;             /* camCreateAnimCamera's camera slot, freed by fn_camDestroyAnimCamera */
    /* 0x14 */ LegendaryMachineVsData* vsData; /* LegendaryMachine_LoadAssemblyArchive(machine) */
    /* 0x18 */ f32 rate;               /* frame += rate (LegendaryMachine_AdvanceAssemblyAnims) */
    /* 0x1C */ f32 frame;
    /* 0x20 */ f32 end_frame;          /* LegendaryMachine_GetAssemblyEndFrame */
    /* 0x24 */ Vec3 pos;
    /* 0x30 */ Vec3 forward;
    /* 0x3C */ Vec3 up;
    /* 0x48 */ s32 machine;            /* 0: Dragoon, 1: Hydra */
    /* 0x4C */ s32 timer;              /* frames to wait in states 1 and 3 */
    /* 0x50 */ s32 state;              /* 1: wait, then create the models; 2: animate them; 3: wait, then finish (back to 2); 4: idle */
} LegendaryMachineAssemblyState; /* size 0x54 */

extern HSD_ObjAllocData LegendaryMachine_AssemblyStateAllocData; /* the LegendaryMachineAssemblyState pool */

void LegendaryMachine_InitAssemblyAlloc(void); /* inits the pool in the City */
void LegendaryMachine_FreeAssemblyState(void* s);
void LegendaryMachine_CreateAssembly(LegendaryMachineAssemblyArg* arg);
void LegendaryMachine_AssemblyThink(HSD_GObj* gobj);
void LegendaryMachine_StartAssembly(LegendaryMachineAssemblyArg* arg);
LegendaryMachineVsData* LegendaryMachine_LoadAssemblyArchive(s32 machine);
void LegendaryMachine_FreeAssemblyArchive(s32 machine);
void LegendaryMachine_AdvanceAssemblyAnims(LegendaryMachineAssemblyState* s);
void LegendaryMachine_CancelPieceHitstop(void);
void LegendaryMachine_PreloadAssemblyArchives(s32 a);
void LegendaryMachine_RenderAssemblyModel(HSD_GObj* gobj, u32 pass);
/* the end frame is its FigaTree's frame count */
f32 LegendaryMachine_GetAssemblyEndFrame(LegendaryMachineAssemblyState* s, LegendaryMachineModelDesc* desc);
void LegendaryMachine_BindAssemblyAnims(LegendaryMachineAssemblyState* s, struct HSD_JObj* jobj, LegendaryMachineModelDesc* desc);

/* The legendary-piece hitstop (LegendaryPiece_* at 0x80284004..0x80284264): a KO freezes the game; vcOnKO hands
 * LegendaryPiece_CreateHitstop (through fn_LegendaryPiece_StartHitstop) VcCommonParam's ko_hitstop_frames /
 * ko_hitstop_slow_frames / ko_hitstop_slow_scale, LegendaryPiece_HitstopThink counts timer down frozen, then runs phase
 * 1 for slow_frames frames with the pad alarm period scaled by slow_period_scale, and frees the GObj;
 * LegendaryMachine_CancelPieceHitstop ends it early through LegendaryPiece_DestroyHitstop. */

/* LegendaryPiece_CreateHitstop's argument (vcOnKO: VcCommonParam ko_hitstop_frames / ko_hitstop_slow_frames / ko_hitstop_slow_scale) */
typedef struct LegendaryPieceHitstopArg {
    /* 0x0 */ s32 freeze_frames;       /* -> LegendaryPieceHitstopState.timer and freeze_frames */
    /* 0x4 */ s32 slow_frames;       /* -> LegendaryPieceHitstopState.slow_frames */
    /* 0x8 */ f32 slow_period_scale;       /* -> LegendaryPieceHitstopState.slow_period_scale */
} LegendaryPieceHitstopArg;

/* the hitstop GObj's user data (LegendaryPiece_HitstopAllocData pool, 0x18-byte entries: LegendaryPiece_InitHitstopAlloc) */
typedef struct LegendaryPieceHitstopState {
    /* 0x00 */ HSD_GObj* gobj;
    /* 0x04 */ s32 phase;    /* 0: frozen, 1: the slowed tail (LegendaryPiece_HitstopThink frees the GObj when it ends) */
    /* 0x08 */ s32 timer;    /* frames left in the phase */
    /* 0x0C */ s32 freeze_frames;       /* phase 0's length (only stored) */
    /* 0x10 */ s32 slow_frames;         /* phase 1's length */
    /* 0x14 */ f32 slow_period_scale;   /* phase 1's pad alarm period scale */
} LegendaryPieceHitstopState; /* size 0x18 */

extern HSD_ObjAllocData LegendaryPiece_HitstopAllocData; /* the LegendaryPieceHitstopState pool (LegendaryPiece_InitHitstopAlloc) */

void LegendaryPiece_InitHitstopAlloc(void); /* inits the pool while damage is enabled */
void LegendaryPiece_FreeHitstopState(void* s);
void LegendaryPiece_CreateHitstop(LegendaryPieceHitstopArg* arg);
void LegendaryPiece_HitstopThink(HSD_GObj* g);
void LegendaryPiece_DestroyHitstop(LegendaryPieceHitstopState* s);

void fn_LegendaryPiece_StartHitstop(struct LegendaryPieceHitstopArg* arg);
void fn_LegendaryMachine_Init(void);
void fn_LegendaryPiece_Init(void);

#endif
