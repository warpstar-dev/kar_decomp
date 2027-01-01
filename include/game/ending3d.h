#ifndef GAME_ENDING3D_H
#define GAME_ENDING3D_H

/*
 * the Air Ride 3D ending (credits) work: 0xB0 bytes Ending3D_Init allocates into ending3D, with the
 * Ending3DAll.dat / Ending3DParam.dat archives, five sub-blocks it allocates and inits (Ending3D_CameraInit / Ending3D_CreditsInit / Ending3D_BackInit /
 * Ending3D_NamesInit / Ending3D_ScreenInit) and the 12 anim sets it loads from Ending3DAll.dat.  Anim-set names from their archive symbols
 * ("EndAir<Joint>_TopN_ACTION_<Anim>_animjoint" / "_matanim_joint").
 */

#include "types.h"

struct HSD_Archive;
struct HSD_AnimJoint;
struct HSD_MatAnimJoint;
struct HSD_ShapeAnimJoint;

/* One row of the ending's name table (Ending3DParam.dat edAirParamTbl, Ending2DParam.dat edAir2dParamTbl), indexed by name id - 2: frames until
 * the next name, and the text box size Ending3D_CreateText lays the name out in (the 3D names scale their joint by
 * width / 400, height / 160). */
typedef struct EndingParam {
    /* 0x0 */ u16 time;
    /* 0x2 */ u16 width;
    /* 0x4 */ u16 height;
} EndingParam; /* size 0x6 */

/* One HSD_JObjAddAnimAll argument triple. */
typedef struct Ending3DAnim {
    /* 0x0 */ struct HSD_AnimJoint* animjoint;
    /* 0x4 */ struct HSD_MatAnimJoint* matanim_joint;
    /* 0x8 */ struct HSD_ShapeAnimJoint* shapeanim_joint;
} Ending3DAnim; /* size 0xC */

struct HSD_GObj;
struct HSD_JObj;
struct HSD_ImageDesc;
struct LbMovie;

/* Ending3D.camera: the ending camera (Ending3D_CameraInit clears it, Ending3D_CameraCreate creates it with Ending3D_CameraDesc's CObj desc, Ending3D_CameraFree frees it). */
typedef struct Ending3DCamera {
    /* 0x0 */ struct HSD_GObj* gobj;
} Ending3DCamera; /* size 0x4 */

/* Ending3D.credits: the credits state (Ending3D_CreditsInit inits it, Ending3D_CreditsCreate creates its gobj running Ending3D_CreditsThink, Ending3D_CreditsFree frees it). */
typedef struct Ending3DCredits {
    /* 0x00 */ struct HSD_GObj* gobj;
    /* 0x04 */ s32 screen_side;      /* screen side toggle: Ending3D_FlipScreen / Ending3D_FlipNames's flag */
    /* 0x08 */ s16 flip_timer;               /* frames to the next screen flip (0x3C0) */
    /* 0x0C */ s32 name_side;        /* name side toggle: Ending3D_AddName's kind */
    /* 0x10 */ s16 name_timer;              /* frames to the next name (edAirParamTbl[entry - 2].time) */
    /* 0x14 */ s32 entry;            /* next edAirParamTbl entry (+ 2); 0x59 ends the credits */
    /* 0x18 */ s32 fade_out;         /* set on START / table end: fade out, then stop the movie */
    /* 0x1C */ f32 anim_rate;        /* Ending3D_SetAnimRate rate and timer step: 1, 6 with A, 0 with B */
} Ending3DCredits; /* size 0x20 */

/* Ending3D.back: the back movie joint (EndAirBack_TopN_joint; Ending3D_BackInit / Ending3D_BackCreate / Ending3D_BackFree). */
typedef struct Ending3DBack {
    /* 0x0 */ struct HSD_Joint* joint;
    /* 0x4 */ struct HSD_GObj* gobj;
} Ending3DBack; /* size 0x8 */

/* One HSD_Alloc(8) node of the names' JObj list (pushed at the head). */
typedef struct Ending3DNode {
    /* 0x0 */ struct HSD_JObj* jobj;
    /* 0x4 */ struct Ending3DNode* next;
} Ending3DNode;

/* Ending3D.names: the scrolling names (Ending3D_NamesInit / Ending3D_NamesCreate / Ending3D_AddName / Ending3D_NamesFree). */
typedef struct Ending3DNames {
    /* 0x00 */ struct HSD_Joint* joint[7]; /* EndAirUSNameA / USNameB / NameCopy / NameCopySlow / NameDolphin / Logo / Rot _TopN_joint */
    /* 0x1C */ struct HSD_GObj* gobj;
    /* 0x20 */ Ending3DNode* list;
} Ending3DNames; /* size 0x24 */

/* Ending3D.screen: the screen that shows the movie (Ending3D_ScreenInit / Ending3D_ScreenCreate / Ending3D_ScreenThink / Ending3D_ScreenFree / Ending3D_FlipScreen). */
typedef struct Ending3DScreen {
    /* 0x00 */ struct LbMovie* movie; /* lbhvqm_GetPicture / lbhvqm_ExitMovie / lbhvqm_CloseMovie */
    /* 0x04 */ struct HSD_Joint* screen_joint; /* EndAirScreen_TopN_joint: disp_jobj / shake_jobj / open_jobj */
    /* 0x08 */ struct HSD_Joint* rot_joint; /* EndAirRot_TopN_joint: the gobj's root */
    /* 0x0C */ struct HSD_GObj* gobj;
    /* 0x10 */ struct HSD_JObj* disp_jobj;  /* drawn (Ending3D_ScreenDraw), textured with image; copies shake_jobj rot z / trans y, open_jobj rot y / alpha */
    /* 0x14 */ struct HSD_JObj* shake_jobj; /* anim[7] EndAirScreen Shake, looped */
    /* 0x18 */ struct HSD_JObj* open_jobj;  /* anim[8] / [9] EndAirScreen OpenLR / OpenRL */
    /* 0x1C */ struct HSD_ImageDesc* image; /* the EFB copy of the movie frame */
    /* 0x20 */ s32 close_req; /* set to 1 by Ending3D_CloseScreen (credits name 0x59); the screen think frees the screen once its anim passes frame 20 */
} Ending3DScreen; /* size 0x24 */

typedef struct Ending3D {
    /* 0x00 */ struct HSD_Archive* archive;  /* Ending3DAll.dat */
    /* 0x04 */ struct HSD_Archive* param_archive;     /* Ending3DParam.dat (edAirParamTbl) */
    /* 0x08 */ Ending3DCamera* camera;
    /* 0x0C */ Ending3DCredits* credits;
    /* 0x10 */ Ending3DBack* back;
    /* 0x14 */ Ending3DNames* names;
    /* 0x18 */ Ending3DScreen* screen;
    /* 0x1C */ s32 fade;                 /* the fade (Ending3D_CreditsThink: lbfade); Ending3D_Free frees it */
    /* 0x20 */ Ending3DAnim anim[12];   /* 0 EndAirBack BackMovie; 1..5 EndAirNameA / NameB / NameCopy / NameCopySlow /
                                         * NameDolphin ..Up; 6 EndAirLogo Open; 7..9 EndAirScreen Shake / OpenLR / OpenRL;
                                         * 10 / 11 EndAirRot OpenLR / OpenRL (Ending3D_Init clears them as 2 x 6) */
} Ending3D; /* size 0xB0 */

/* ending3d.c's functions its own state code calls before their definitions. */
void Ending3D_AddName(Ending3DNames* s, u8 kind, s32 id);
void Ending3D_FlipNames(Ending3DNames* s, s32 flag);
Ending3DScreen* Ending3D_GetScreen(void);
void Ending3D_ScreenFree(Ending3DScreen* s);
void Ending3D_FlipScreen(Ending3DScreen* s, s32 flag);
void Ending3D_CreditsInit(Ending3DCredits* p);
void Ending3D_CreditsThink(struct HSD_GObj* gobj);
void Ending3D_CameraFree(Ending3DCamera* camera);
void Ending3D_CameraInit(Ending3DCamera* p);
void Ending3D_CameraCreate(Ending3DCamera* camera);
void Ending3D_CreditsCreate(Ending3DCredits* p);
void Ending3D_CreditsFree(Ending3DCredits* p);
void Ending3D_BackInit(Ending3DBack* p);
void Ending3D_BackThink(struct HSD_GObj* gobj);
void Ending3D_BackCreate(Ending3DBack* s);
void Ending3D_BackFree(Ending3DBack* p);
void Ending3D_NamesDraw(struct HSD_GObj* gobj, u32 pass);
void Ending3D_NamesInit(Ending3DNames* p);
void Ending3D_NamesThink(struct HSD_GObj* gobj);
void Ending3D_NamesCreate(Ending3DNames* s);
void Ending3D_NamesFree(Ending3DNames* s);
void Ending3D_ScreenInit(Ending3DScreen* p);
void Ending3D_ScreenDraw(struct HSD_GObj* gobj, u32 pass);
void Ending3D_ScreenThink(struct HSD_GObj* gobj);
void Ending3D_ScreenCreate(Ending3DScreen* s);
void Ending3D_Init(void);
void Ending3D_Create(void);
void Ending3D_Free(void);
void Ending3D_CloseScreen(Ending3DScreen* s);
s32 Ending3D_IsDone(void); /* the credits have ended (var_ending3DDone) */

extern Ending3DScreen* gmEnding3DScreen;
void Ending3D_SetAnimRate(void* obj, f32 rate); /* every anim of the model */

/* Ending3DParam.dat's edAirParamTbl (the 3D ending's archive loader loads it): the 3D credits' name table */
extern EndingParam* edAirParamTbl;

extern s32 var_ending3DDone;

#endif
