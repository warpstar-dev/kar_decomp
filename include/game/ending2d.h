#ifndef GAME_ENDING2D_H
#define GAME_ENDING2D_H

/*
 * the 2D ending (credits) work: 0x148 bytes Ending2D_Init allocates into ending2D, with the
 * Ending2DAll.dat / Ending2DParam.dat archives (edAir2dParamTbl), four sub-blocks it allocates
 * and inits (Ending2D_CreditsInit / Ending2D_CameraInit / Ending2D_GroundInit / Ending2D_NamesInit) and the 25 anim sets it
 * loads from Ending2DAll.dat ("EndUe<Joint>_TopN_ACTION_<Anim>_animjoint").  Ending2D_Create creates the gobjs, Ending2D_Free frees
 * everything.
 */

#include "types.h"
#include "game/ending3d.h"

struct HSD_Archive;
struct HSD_GObj;
struct HSD_JObj;

/* Ending2D.camera: the camera (Ending2D_CameraCreate: Ending2D_CameraDesc's CObj, interest = shake's position (Ending2D_CameraThink); Ending2D_CameraFree frees it). */
typedef struct Ending2DCamera {
    /* 0x0 */ struct HSD_GObj* gobj;
    /* 0x4 */ struct HSD_JObj* shake;
    /* 0x8 */ struct HSD_Joint* shake_joint; /* EndUeShake_TopN_joint */
    /* 0xC */ s32 shake_request; /* set by a name node when its hit / crash sound plays (ending2d.c signal); Ending2D_CameraThink plays anim[22] on shake and clears it */
} Ending2DCamera; /* size 0x10 */

/* Ending2D.credits: the credits state (Ending2D_CreditsInit inits it, Ending2D_CreditsCreate creates its gobj running Ending2D_CreditsThink, Ending2D_CreditsFree frees it). */
typedef struct Ending2DCredits {
    /* 0x00 */ struct HSD_GObj* gobj;
    /* 0x04 */ s32 next_kind; /* the next name's kind (sis index), 2 at init; Ending2D_AddName(names, next_kind), edAir2dParamTbl[next_kind - 2].time; 0x36 ends */
    /* 0x08 */ f32 timer;            /* frames to the next name (edAir2dParamTbl[next_kind - 2].time) */
    /* 0x0C */ s32 done;             /* set on START / table end: fade out */
    /* 0x10 */ s32 a_pressed; /* button A (0x100) went down this frame (Ending2D_CreditsThink); the names play anim[23] (Push) */
    /* 0x14 */ s32 a_released; /* button A went up this frame; the names play anim[24] (UnPush) */
    /* 0x18 */ s32 a_held; /* button A held: the names run at half rate and the timer counts 0.5 per frame */
} Ending2DCredits; /* size 0x1C */

/* Ending2D.ground: the ground (EndUeGround_TopN_joint; Ending2D_GroundInit / Ending2D_GroundCreate / Ending2D_GroundFree). */
typedef struct Ending2DGround {
    /* 0x0 */ struct HSD_GObj* gobj;
    /* 0x4 */ struct HSD_Joint* joint;
} Ending2DGround; /* size 0x8 */

/* One HSD_Alloc(0x20) node of the names list (Ending2D_AddName pushes them at the head). */
typedef struct Ending2DNode {
    /* 0x00 */ struct HSD_JObj* j0;
    /* 0x04 */ struct HSD_JObj* j1;
    /* 0x08 */ struct HSD_JObj* j2;
    /* 0x0C */ s32 kind;
    /* 0x10 */ f32 rate;              /* HSD_AObjSetRate on j0 / j1 (Ending2D_NamesThink) */
    /* 0x14 */ s32 free_at_end; /* the node is unlinked and its joints unref'd once j0's animation ends (addNode argument: 1, 0 for kind 7) */
    /* 0x18 */ s32 hit_played; /* the node's SFX_a2d_ending_hit / crash played and camera->shake_request set once (checkFrame) */
    /* 0x1C */ struct Ending2DNode* next;
} Ending2DNode; /* size 0x20 */

/* Ending2D.names: the names (Ending2D_NamesInit / Ending2D_NamesCreate / Ending2D_AddName / Ending2D_NamesFree). */
typedef struct Ending2DNames {
    /* 0x00 */ struct HSD_Joint* joint[23]; /* EndUeUSNameA..G / NameCopy / NameCopyStop / NameDolphin, their ..Shadow, NameHal /
                                      * NameNinten / NamePushShadow _TopN_joint */
    /* 0x5C */ Ending2DNode* list;
    /* 0x60 */ struct HSD_GObj* gobj; /* runs Ending2D_NamesThink, drawn by Ending2D_NamesDraw */
} Ending2DNames; /* size 0x64 */

typedef struct Ending2D {
    /* 0x00 */ struct HSD_Archive* archive;  /* Ending2DAll.dat */
    /* 0x04 */ struct HSD_Archive* param_archive;     /* Ending2DParam.dat */
    /* 0x08 */ Ending2DCamera* camera;
    /* 0x0C */ Ending2DCredits* credits;
    /* 0x10 */ Ending2DGround* ground;
    /* 0x14 */ Ending2DNames* names;
    /* 0x18 */ s32 fade;                 /* the fade (Ending2D_CreditsThink: lbfade); Ending2D_Free frees it */
    /* 0x1C */ Ending3DAnim anim[25];   /* 0..6 EndUeNameA..G; 7 NameCopy; 8 NameCopyStop; 9 NameDolphin; 10..16 NameA..G Shadow
                                         * (16 + matanim); 17 NameCopyShadow; 18 NameCopyStopShadow; 19 NameDolphinShadow; 20 NameHal;
                                         * 21 NameNinten; 22 EndUeShake Shake; 23 / 24 EndUeNamePushShadow Push / UnPush */
} Ending2D; /* size 0x148 */

/* endingtext.c: a credits name's text, drawn by the SIS library into an image (Ending2D_AddName shows it on the name
 * joints) */
struct HSD_Text;
struct HSD_ImageDesc;
struct HSD_Text* Ending3D_CreateText(s32 sis_idx, u32 w, u32 h);           /* the text canvas for sis_idx, w x h */
void Ending3D_SetJObjImage(struct HSD_JObj* jobj, struct HSD_ImageDesc* desc);
struct HSD_ImageDesc* Ending3D_CreateTextImage(struct HSD_Text* p, s32 lines); /* render p into a new image */
void Ending3D_DrawTextLine(u32 n, u32 h);
struct HSD_ImageDesc;
struct HSD_TObj;
struct HSD_Text;
struct HSD_TObj* Ending3D_LoadImageTObj(struct HSD_ImageDesc* desc);
void fn_Ending3D_DestroyText(struct HSD_Text* text);

void Ending2D_Init(void);
s32 Ending2D_IsDone(void);
void Ending2D_Create(void);
void Ending2D_Free(void);
void Ending2D_CreditsInit(Ending2DCredits* p);
void Ending2D_CreditsThink(struct HSD_GObj* gobj);
void Ending2D_CreditsCreate(Ending2DCredits* p);
void Ending2D_CreditsFree(Ending2DCredits* p);
void Ending2D_CameraInit(Ending2DCamera* p);
void Ending2D_CameraThink(struct HSD_GObj* gobj);
void Ending2D_CameraCreate(Ending2DCamera* s);
void Ending2D_CameraFree(Ending2DCamera* p);
void Ending2D_GroundInit(Ending2DGround* p);
void Ending2D_GroundCreate(Ending2DGround* s);
void Ending2D_GroundFree(Ending2DGround* p);
void Ending2D_NamesInit(Ending2DNames* s);
void Ending2D_NamesDraw(void* unused, u32 x);
void Ending2D_NamesThink(void);
void Ending2D_NamesCreate(Ending2DNames* p);
void Ending2D_AddName(Ending2DNames* d, s32 kind);
void Ending2D_NamesFree(Ending2DNames* self);

extern Ending2D* ending2D;
/* Ending2DParam.dat's edAir2dParamTbl (the 2D ending's archive loader loads it): the 2D credits' name table */
extern EndingParam* edAir2dParamTbl;

extern s32 var_ending2DDone;

#endif
