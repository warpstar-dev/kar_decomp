#ifndef GAME_ENDINGCITY_H
#define GAME_ENDINGCITY_H

/*
 * The City Trial ending scene (archive "EndingCtAll.", ScEndCity_* / GrdEndCity1_* / EndCity<Machine>_TopN_* sections):
 * endingCity (.bss 0x2E0).  EndingCity_LoadArchive clears 0x2DC bytes, inits the 8-byte object pool and loads the archive
 * (lbLoadArchive) plus the per-machine model table. section names decoded from EndingCity_LoadArchive's string offsets.
 */

#include "types.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
struct HSD_GObj;

struct HSD_Archive;
struct HSD_JObj;
struct HSD_DObj;
struct HSD_Joint;
struct HSD_AnimJoint;
struct HSD_MatAnimJoint;
struct HSD_FogDesc;
union HSD_CObjDesc;
struct LightList;

/* the models' gobj user data */
typedef struct EndingCityModel {
    /* 0x0 */ s32 idx;           /* the partner gobj's index in EndingCity.machine_ptc_gobjs (EndingCity_MachineThink) */
    /* 0x4 */ HSD_GObj* shadow;  /* its lbshadow gobj (lbShadow_Activate / lbShadow_Deactivate / lbShadow_SetCenter) */
} EndingCityModel;

typedef struct EndingCity {
    /* 0x000 */ HSD_ObjAllocData pool;   /* the EndingCityModel user data (8 bytes; EndingCity_LoadArchive inits it; EndingCity_FreeModel, the
                                          * user-data destructor EndingCity_CreateModels installs, frees into it) */
    /* 0x02C */ struct HSD_Archive* archive;
    /* 0x030 */ union HSD_CObjDesc* camera;            /* ScEndCity_cam_int1_camera (EndingCity_CreateCamera: lbcamera_LoadDescUpdateAspect) */
    /* 0x034 */ struct HSD_CameraAnim* camanim; /* ScEndCity_cam_int1_camanim (HSD_CObjAddAnim) */
    /* 0x038 */ struct LightList** lights;            /* ScEndCity_scene_lights (EndingCity_CreateLights: LObj_CreateAll) */
    u8 pad3C[0x40 - 0x3C];
    /* the archive sections (EndingCity_LoadArchive; field names from the section-name suffixes): */
    /* 0x040 */ struct HSD_Joint* joints[7]; /* [0] EndCityUSBlack_ZZBlackC_joint, [1] EndCityLogo_TopN_joint, [2] GrdEndCity1_TopN_joint,
                                          * [3] / [4] GrdEndCity1_DragonNa / Nb_joint, [5] GrdEndCity1_BgN_joint,
                                          * [6] EndCityKirby_TopN_joint (HSD_JObjLoadJoint, lbCopyJointSRTAll) */
    /* 0x05C */ struct HSD_AnimJoint* animjoints[5]; /* their _animjoints: USBlack, Grd TopN, DragonNa, DragonNb, Kirby */
    /* 0x070 */ struct HSD_MatAnimJoint* matanim_joints[4]; /* the _matanim_joints: Grd TopN, DragonNa, DragonNb, Kirby */
    /* 0x080 */ struct HSD_FogDesc* fog_desc; /* ScGrdCity1_fog (HSD_FogLoadDesc -> fog) */
    /* 0x084 */ struct HSD_Fog* fog;     /* HSD_FogSet around EndingCity_GroundGX's render */
    /* 0x088 */ HSD_GObj* camera_gobj;   /* EndingCity_CreateCamera */
    /* 0x08C */ HSD_GObj* lights_gobj;   /* EndingCity_CreateLights */
    /* 0x090 */ HSD_GObj* usblack_gobj;  /* the EndCityUSBlack model gobj, joints[0] (EndingCity_CreateModels; usblack_joints are its joints) */
    /* 0x094 */ HSD_GObj* logo_gobj;     /* the EndCityLogo model gobj, joints[1] */
    /* 0x098 */ HSD_GObj* ground_gobj;   /* the GrdEndCity1 ground gobj, joints[2] (EndingCity_CreateModels with arg0 != 0 only) */
    /* 0x09C */ HSD_GObj* bg_gobj;       /* the GrdEndCity1_BgN gobj, joints[5] */
    /* 0x0A0 */ HSD_GObj* kirby_gobj;           /* a model gobj (EndingCityModel user data; EndingCity_DeactivateKirbyShadow / EndingCity_HideKirby) */
    /* 0x0A4 */ struct HSD_JObj* kirby_shadow_joint;/* Kirby's joint 5: Kirby's shadow is centred halfway between it and machine_gobjs[7] */
    /* 0x0A8 */ struct HSD_JObj* usblack_joints[17]; /* per machine, the usblack_gobj joint EndingCity_GetUsblackJointIndex(i) (EndingCity_CreateModels);
                                          * EndingCity_UsblackThink: the first one not hidden (flag 0x10) */
    /* per machine (EndingCity_LoadArchive's 5-name table at String__EndCityDevil_TopN_joint + 0x9D4; machines in alphabetical order): */
    /* 0x0EC */ struct HSD_Joint* machine_joints[17];               /* EndCity<Machine>_TopN_joint */
    /* 0x130 */ struct HSD_AnimJoint* machine_animjoints[17];       /* EndCity<Machine>_TopN_ACTION_Ending_animjoint */
    /* 0x174 */ struct HSD_MatAnimJoint* machine_matanim_joints[17]; /* EndCity<Machine>_TopN_ACTION_Ending_matanim_joint */
    /* 0x1B8 */ struct HSD_Joint* machine_ptc_joints[17];           /* EndCity<Machine>Ptc_TopN_joint (seven machines, else NULL) */
    /* 0x1FC */ struct HSD_AnimJoint* machine_ptc_animjoints[17];   /* its _ACTION_Ending_animjoint */
    /* 0x240 */ HSD_GObj* machine_gobjs[17]; /* the EndCity<Machine>_TopN models, machine_joints / animjoints / matanim_joints (EndingCityModel user
                                          * data), shown / hidden by EndingCity_ShowMachine / EndingCity_HideMachine */
    /* 0x284 */ HSD_GObj* machine_ptc_gobjs[17]; /* their EndCity<Machine>Ptc_TopN models, machine_ptc_joints / animjoints (Rex, Rocket,
                                          * Scooter, Slick, Turbo, Wagon, Wheelie; else NULL), animated with them (EndingCity_MachineThink) */
    /* 0x2C8 */ struct HSD_DObj* shadow_dobjs[2]; /* the city model's DObjs 0x42 / 0x43, which receive the shadows; EndingCity_EnableGroundShadow / EndingCity_DisableGroundShadow set / clear RENDER_SHADOW on their mobjs */
    /* 0x2D0 */ u32 x2D0;                /* EndingCity_CreateModels clears it */
    /* 0x2D4 */ s32 fade;                /* lbfade id (EndingCity_StartFadeOut creates it once; EndingCity_IsFadeFinished: lbfade_IsFinished) */
    /* 0x2D8 */ u32 timer;               /* EndingCity_UsblackThink sets 100, EndingCity_TickTimer counts it down */
} EndingCity; /* size 0x2DC */

extern EndingCity endingCity;

/* the scene's own functions (EndingCity_CreateModels installs them as GObj procs / GX links / the user-data
 * destructor) */
void EndingCity_UsblackThink(HSD_GObj* gobj);
void EndingCity_ModelGX(struct HSD_GObj* gobj, u32 b);
void EndingCity_MachineThink(HSD_GObj* gobj);
void EndingCity_UpdateMachineShadow(HSD_GObj* gobj);
void EndingCity_UpdateKirbyShadow(HSD_GObj* gobj);
void EndingCity_FreeModel(void* user_data);
void EndingCity_GroundThink(HSD_GObj* g);
void EndingCity_GroundGX(struct HSD_GObj* gobj, u32 pass);
struct HSD_DObj* EndingCity_GetDObjAtIndex(struct HSD_JObj* jobj, s32 n);
void EndingCity_KirbyThink(HSD_GObj* g);

/* the scene functions its per-frame callback EndingCity_MinorThink calls */
s32 EndingCity_IsCameraAnimDone(void);
u32 EndingCity_GetUsblackJointIndex(s32 x); /* the usblack joint index of machine x */
u32 fn_EndingCity_GetUsblackJointMachine(u32 x);
void EndingCity_PauseAll(void);
void EndingCity_ResumeAll(void);
BOOL EndingCity_IsTimerRunning(void);
u32 EndingCity_TickTimer(void);
f32 EndingCity_GetCameraFrame(void);
void EndingCity_ShowMachine(s32 i);
void EndingCity_HideMachine(u32 i);
void EndingCity_PauseMachine(s32 i);
void EndingCity_ResumeMachine(s32 i);
void EndingCity_StartFadeOut(s32 arg);
s32 EndingCity_IsFadeFinished(void);
BOOL EndingCity_IsFading(void);
void EndingCity_LoadArchive(void);
void EndingCity_CameraThink(HSD_GObj* g);
void EndingCity_CameraGX(HSD_GObj* gobj, u32 pass);
void EndingCity_CreateCamera(void);
void EndingCity_CreateLights(void);
void EndingCity_ActivateMachineShadow(s32 i);
void EndingCity_DeactivateKirbyShadow(void);
void EndingCity_HideKirby(void);
/* the camera events of EndingCity_MinorThink: the argument is the camera frame */
void EndingCity_PlaySwishSFX(s32 frame);
void EndingCity_DisableGroundShadowCallback(s32 frame);
void EndingCity_EnableGroundShadowCallback(s32 frame);
void EndingCity_HideKirbyCallback(s32 frame);
void EndingCity_SwitchToMachineShadow(s32 frame);
void EndingCity_DisableGroundShadow(void);
void EndingCity_EnableGroundShadow(void);
void EndingCity_CreateModels(s32 arg0);

#endif
