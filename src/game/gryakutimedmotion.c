#include "types.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryakuaudio.h"
#include "game/grwork.h"
#include "game/grglobal.h"
#include "game/graudio.h"
#include "game/granim.h"
#include "sysdolphin/baselib/random.h"
#include "game/grlib.h"
#include "game/lbairride.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuTimedMotion_StateTable[] = {
    { { grYakuTimedMotionWait_Anim, NULL, NULL, NULL } },
    { { grYakuTimedMotionActive_Anim, NULL, NULL, NULL } },
};

/* kind 61 */
GroundYakuFuncs var_grYakuTimedMotion_Funcs = { var_grYakuTimedMotion_StateTable, NULL, NULL, NULL, NULL };

void grYakuTimedMotion_Create(void* ground, s32 data_kind)
{
    grYakuTimedMotion_Init(grYakuCreate(0x3D, data_kind), ground);
}

void grYakuTimedMotion_Init(HSD_GObj* gobj, void* ground)
{
    GroundYaku* gyp = gobj->user_data;
    GroundYakuBreakHpCollKind61Param* desc = gyp->data->param.breakHpCollKind61;
    gyp->lc.breakHpCollKind61.timer = 0;
    if (gyp->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, desc->joint_index, 0);
    }
    if (desc->fgm[0] != NULL) {
        grYakuTimedMotion_InitFgm(&gyp->lc.breakHpCollKind61.fgm[0], desc->fgm[0]);
    }
    if (desc->fgm[1] != NULL) {
        grYakuTimedMotion_InitFgm(&gyp->lc.breakHpCollKind61.fgm[1], desc->fgm[1]);
    }
    grYakuTimedMotionWait_Enter(gobj);
}

void grYakuTimedMotion_InitFgm(GroundYakuFgm* fgm, GrFgmParam* param)
{
    graudio_ClearFgmEntry(fgm);
    fgm->idData = param->idData;
    fgm->idDataNum = param->idDataNum;
    fgm->track = graudio_AllocFgmTrackByKind(param->type);
    fgm->emitter = graudio_AllocMapEmitter(0);
}

void grYakuTimedMotionWait_Enter(HSD_GObj* gobj)
{
    GrGlobal* g = grGlobalP;
    GroundYaku* gyp = gobj->user_data;
    GroundYakuBreakHpCollKind61Param* desc = gyp->data->param.breakHpCollKind61;
    s32 range;
    gyp->lc.breakHpCollKind61.timer = desc->wait_min;
    range = desc->wait_max - desc->wait_min;
    if (range > 0) {
        gyp->lc.breakHpCollKind61.timer += HSD_Randi(range);
    }
    Gr_StateChange(gyp, 0, desc->motion, desc->joint_index, 0, 0.0f, 0.0f, 0.0f);
    if (desc->stage_joint[0] != -1 && desc->stage_anim[0] != -1) {
        granim_StartPart(g->main, desc->stage_anim[0], desc->stage_joint[0], 0, 0, 0.0f, 0.0f);
        granim_StepPart(g->main, desc->stage_joint[0]);
    }
    if (desc->stage_joint[1] != -1 && desc->stage_anim[1] != -1) {
        granim_StartPart(g->main, desc->stage_anim[1], desc->stage_joint[1], 0, 0, 0.0f, 0.0f);
        granim_StepPart(g->main, desc->stage_joint[1]);
    }
}

static inline void start(HSD_GObj* gobj)
{
    GroundYaku* gyp = gobj->user_data;
    GrGlobal* g = grGlobalP;
    GroundYakuBreakHpCollKind61Param* desc = gyp->data->param.breakHpCollKind61;
    gyp->lc.breakHpCollKind61.timer = 0;
    Gr_StateChange(gyp, 1, desc->motion, desc->joint_index, 0, 0.0f, desc->restart_rate, 0.0f);
    if (desc->stage_joint[0] != -1 && desc->stage_anim[0] != -1) {
        granim_StartPart(g->main, desc->stage_anim[0], desc->stage_joint[0], 0, 0, desc->restart_rate, 0.0f);
        granim_StepPart(g->main, desc->stage_joint[0]);
    }
    if (desc->stage_joint[1] != -1 && desc->stage_anim[1] != -1) {
        granim_StartPart(g->main, desc->stage_anim[1], desc->stage_joint[1], 0, 0, desc->restart_rate, 0.0f);
        granim_StepPart(g->main, desc->stage_joint[1]);
    }
}

void grYakuTimedMotionWait_Anim(HSD_GObj* gobj)
{
    GroundYaku* gyp = gobj->user_data;
    if (gyp->lc.breakHpCollKind61.timer > 0) {
        gyp->lc.breakHpCollKind61.timer--;
    }
    if (gyp->lc.breakHpCollKind61.timer <= 0) {
        start(gobj);
    }
}

static inline void spawnA(GroundYaku* gyp, GroundYakuBreakHpCollKind61Param* desc, GroundYakuBreakHpCollKind61Spawn* e)
{
    if (gyp->lc.breakHpCollKind61.timer == e->frame) {
        s32 v = e->id;
        GrFgmParam* p = desc->fgm[0];
        Vec3 pos;

        grGetPartsTranslate(e->joint, &pos);
        graudio_ConfigureEmitterMode(p->mode, gyp->lc.breakHpCollKind61.fgm[0].emitter, p->scale, &pos);
        graudio_PlayFgmEntryId(&gyp->lc.breakHpCollKind61.fgm[0], v);
    }
}
static inline void spawnB(GroundYaku* gyp, GroundYakuBreakHpCollKind61Param* desc, GroundYakuBreakHpCollKind61Spawn* e)
{
    if (gyp->lc.breakHpCollKind61.timer == e->frame) {
        Vec3 pos;
        s32 v = e->id;
        GrFgmParam* p = desc->fgm[1];

        grGetPartsTranslate(e->joint, &pos);
        graudio_ConfigureEmitterMode(p->mode, gyp->lc.breakHpCollKind61.fgm[1].emitter, p->scale, &pos);
        graudio_PlayFgmEntryId(&gyp->lc.breakHpCollKind61.fgm[1], v);
    }
}

void grYakuTimedMotionActive_Anim(HSD_GObj* gobj)
{
    GrGlobal* gp = grGlobalP;
    GroundYaku* gyp = gobj->user_data;
    GroundYakuBreakHpCollKind61Param* desc = gyp->data->param.breakHpCollKind61;
    s32 i;

    gyp->lc.breakHpCollKind61.timer++;
    if (gyp->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, desc->joint_index, 0);
        for (i = 0; i < desc->fgm_frame_num; i++) {
            if (gyp->lc.breakHpCollKind61.timer == desc->fgm_frames[i] && HSD_Randf() <= desc->fgm_chance) {
                graudio_PlayFgmEntryId(&gyp->fgm, HSD_Randi(gyp->fgm.idDataNum));
            }
        }
    }
    if (desc->fgm[0] != NULL) {
        for (i = 0; i < desc->fgm_spawn_num; i++) {
            spawnA(gyp, desc, &desc->fgm_spawns[i]);
        }
    }
    if (desc->fgm[1] != NULL) {
        for (i = 0; i < desc->var_sub_fgm_spawn_num; i++) {
            spawnB(gyp, desc, &desc->var_sub_fgm_spawns[i]);
        }
    }
    if (JObj_IsAnimPlaying(gp->partsAll.parts[desc->joint_index].jobj) == 0) {
        if (desc->wait_min > 0) {
            grYakuTimedMotionWait_Enter(gobj);
        } else {
            start(gobj);
        }
    }
}

