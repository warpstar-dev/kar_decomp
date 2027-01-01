#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include <sysdolphin/baselib/jobj.h>
#include "sysdolphin/baselib/mtx.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/graudio.h"
#include "game/gryakuaudio.h"
#include "game/grlib.h"
#include "game/gryakulib.h"
#include "game/gryakueffect.h"

void grYakuInitFgm(GroundYaku* gyp) {
    GroundYakuData* d = gyp->data;
    GrFgmParam* q = d->fgm_param;
    graudio_ClearFgmEntry(&gyp->fgm);
    if (q != NULL) {
        gyp->fgm.idData = q->idData;
        gyp->fgm.idDataNum = q->idDataNum;
        gyp->fgm.track = graudio_AllocFgmTrackByKind(q->type);
        gyp->fgm.emitter = graudio_AllocMapEmitter(1);
    }
}

void grYakuStopFgm(GroundYaku* gyp) {
    graudio_StopFgmEntry(&gyp->fgm);
}

void gryakuaudio_ConfigureFgmEmitterFromJoint(HSD_GObj* gobj, s32 jointName, s32 flag) {
    Vec3 pos;
    GroundYaku* gy = gobj->user_data;
    GrFgmParam* fgm = gy->data->fgm_param;
    if (fgm->position != NULL) {
        graudio_ConfigureEmitterMode(fgm->mode, gy->fgm.emitter, fgm->scale, fgm->position);
        return;
    }
    if (jointName == Gr_Parts_None) {
        __assert((char*)"gryakuaudio.c", 0xB6, (char*)"jointName != Gr_Parts_None");
    }
    if (flag != 0) {
        gryakulib_GetAnchorWorldTranslate(gobj, jointName, &pos);
    } else {
        grGetPartsTranslate(jointName, &pos);
    }
    graudio_ConfigureEmitterMode(fgm->mode, gy->fgm.emitter, fgm->scale, &pos);
}

void gryakuaudio_UpdateScaledJointFgmEmitter(HSD_GObj* gobj, s32 part) {
    Vec3 pos;
    f32 m[3][4];
    HSD_JObj* jobj;
    GroundYaku* d;
    Vec3 scale;
    GrFgmParam* e;
    f32 s;
    d = gobj->user_data;
    jobj = d->stage_jobj;
    e = d->data->fgm_param;
    PSMTXCopy(HSD_JObjGetMtxPtr(jobj), m);
    gryakueffect_ScaleOrientationMatrix(m, 1.0f / grGetStageScale());
    HSD_MtxGetScale(m, &scale);
    s = scale.x > scale.z ? scale.x : scale.z;
    gryakulib_GetAnchorWorldTranslate(gobj, part, &pos);
    graudio_ConfigureEmitterMode(e->mode, d->fgm.emitter, e->scale * s, &pos);
}
