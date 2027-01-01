#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/graudio.h"
#include "game/gryakulib.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/grswitch.h"
#include "game/gryakuaudio.h"
#include "game/lbairride.h"
#include "game/gryakulasergate.h"
#include "game/ground.h"
#include "game/lbanim.h"
#include "game/gryakubreakfloor.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuLaserGate_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { grYakuLaserGateStop_Anim, NULL, NULL, NULL } },
    { { grYakuLaserGateWait_Anim, NULL, NULL, NULL } },
    { { fn_grYakuLaserGateRestart_Anim, NULL, NULL, NULL } },
};

/* kind 57 */
GroundYakuFuncs grYakuLaserGate_Funcs = { grYakuLaserGate_StateTable, NULL, NULL, NULL, NULL };

GroundYakuStateFuncs grYakuLaserGateCtrl_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { grYakuLaserGateCtrlActive_Anim, NULL, NULL, NULL } },
};

/* kind 58 */
GroundYakuFuncs grYakuLaserGateCtrl_Funcs = { grYakuLaserGateCtrl_StateTable, NULL, NULL, NULL, NULL };

void grYakuLaserGate_Create(HSD_GObj* ground, s32 data_kind)
{
    grYakuLaserGate_Init(grYakuCreate(Gr_YakuKind_LaserGate, data_kind), ground);
}

/* .sdata */

void grYakuLaserGate_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* data = gobj->user_data;
    data->lc.laserGate.start_frame = 0.0f;
    data->lc.laserGate.wait_timer = 0;
    grYakuLaserGateRun_Enter(gobj);
}

void grYakuLaserGateRun_Enter(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuLaserGateParam* desc = data->data->param.laserGate;
    HSD_JObjClearFlags(grGlobalP->partsAll.parts[desc->run_joint].jobj, 0x10);
    Gr_StateChange(data, 0, desc->run_motion, desc->joint_index, 0, data->lc.laserGate.start_frame, 1.0f, 0.0f);
}

static inline void enterWait(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuLaserGateParam* desc = data->data->param.laserGate;
    data->lc.laserGate.wait_timer = desc->wait;
    Gr_StateChange(data, 2, -1, desc->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuLaserGateStop_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    if (JObj_IsMatAnimPlaying(grGlobalP->partsAll.parts[data->data->param.laserGate->joint_index].jobj) == 0) {
        enterWait(gobj);
    }
}

static inline void enterRestart(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuLaserGateParam* desc = data->data->param.laserGate;
    Gr_StateChange(data, 3, desc->restart_motion, desc->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuLaserGateWait_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    data->lc.laserGate.wait_timer--;
    if (data->lc.laserGate.wait_timer <= 0) {
        enterRestart(gobj);
    }
}

void fn_grYakuLaserGateRestart_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    if (JObj_IsMatAnimPlaying(grGlobalP->partsAll.parts[data->data->param.laserGate->joint_index].jobj) == 0) {
        grYakuLaserGateRun_Enter(gobj);
    }
}

void grYakuLaserGateCtrl_Create(HSD_GObj* ground, s32 data_kind)
{
    grYakuLaserGateCtrl_Init(grYakuCreate(Gr_YakuKind_LaserGateCtrl, data_kind), ground);
}

/* helpers defined early in the original file (auto-inlined; standalone copies are dead-stripped) */
#define ASSERT_9(line, cond, msg) ((cond) ? ((void)0) : __assert("gryakulasergate.c", line, msg))

static f32* getX7C_9(struct HSD_JObj* jobj)
{
    f32* aobj = (f32*)jobj->aobj;
    ASSERT_9(0x7D, aobj, "aobj");
    return aobj;
}

static BOOL isIdle_9(HSD_GObj* gobj)
{
    GroundYaku* gyp = gobj->user_data;
    ASSERT_9(0xF4, gyp->kind == Gr_YakuKind_LaserGate, "gyp->kind == Gr_YakuKind_LaserGate");
    if (gyp->state == 0) {
        return TRUE;
    }
    return FALSE;
}

void grYakuLaserGateCtrl_Init(HSD_GObj* gobj, HSD_GObj* ground)
{
    GroundYaku* data = gobj->user_data;
    GrGlobal* other = ground->user_data;
    GroundYakuLaserGateCtrlParam* param = data->data->param.laserGateCtrl;
    s32 i;

    for (i = 0; i < param->switchZoneNum; i++) {
        grSetSwitchZoneGObj(other, gobj, param->switchZone[i]);
    }
    {
        s32 ok = 0;
        if (param->targetNum > 0 && param->targetNum <= GrYakuLaserGateCtrl_GObjNumMax) {
            ok = 1;
        }
        if (!ok) {
            __assert("gryakulasergate.c", 0x138, "0 < param->targetNum && param->targetNum <= GrYakuLaserGateCtrl_GObjNumMax");
        }
    }
    for (i = 0; i < GrYakuLaserGateCtrl_GObjNumMax; i++) {
        data->lc.laserGateCtrl.gobj[i] = NULL;
        if (i < param->targetNum) {
            data->lc.laserGateCtrl.gobj[i] = grGetYakuGObj(param->target[i]);
        }
    }
    if (data->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, -1, 0);
    }
    grYakuLaserGateCtrlIdle_Enter(gobj);
}

void grYakuLaserGateCtrlIdle_Enter(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    if (data->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&data->fgm, 0);
    }
    Gr_StateChange(data, 0, -1, -1, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuLaserGateCtrlActive_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuLaserGateCtrlParam* desc = data->data->param.laserGateCtrl;
    s32 i;
    for (i = 0; i < desc->targetNum; i++) {
        if (grYakuGetState(data->lc.laserGateCtrl.gobj[i]) == 0) {
            grYakuLaserGateCtrlIdle_Enter(gobj);
        }
    }
}

/* the laser gate controller's kind check (gryakulasergate.c line 0x198). A plain static, compiled here, so its assert
 * strings take their .data slots ahead of the 0xF4 laser gate check; auto-inlined into grYakuLaserGateCtrl_Trigger, the
 * copy stripped by mwld. */
static void checkLaserGateCtrl(GroundYaku* gyp)
{
    if (gyp->kind != Gr_YakuKind_LaserGateCtrl) {
        __assert("gryakulasergate.c", 0x198, "gyp->kind == Gr_YakuKind_LaserGateCtrl");
    }
}

static inline GroundYaku* __ir1(GroundYaku* v) { return v; }

static inline GroundYakuLaserGateParam* __ir2(GroundYakuLaserGateParam* v) { return v; }

static inline GroundYaku* __ir4(GroundYaku* v) { return v; }

static inline HSD_AObj* __bi1(GrGlobal* ground, GroundYakuLaserGateParam* gate_param) {
    HSD_JObj* jobj;
    HSD_AObj* aobj;
    jobj = ground->partsAll.parts[gate_param->joint_index].jobj;
            aobj = lbJObjGetAObj(jobj);
    return aobj;
}

static inline void __ir5_o1(HSD_GObj* v, HSD_GObj** pc) { *pc = v; }

static inline HSD_GObj* __aw1(HSD_GObj* v) { return v; }

void grYakuLaserGateCtrl_Trigger(HSD_GObj* gobj)
{
    GroundYaku* yaku;
    GroundYakuLaserGateCtrlParam* param;
    s32 i;

    yaku = gobj->user_data;
    checkLaserGateCtrl(yaku);

    param = yaku->data->param.laserGateCtrl;
    for (i = 0; i < param->targetNum; i++) {
        GroundYaku* gyp;
        HSD_GObj* gate_gobj;

        __ir5_o1(__aw1(yaku->lc.laserGateCtrl.gobj[i]), &gate_gobj);
        gyp = __ir1(gate_gobj->user_data);
        if (gyp->kind != Gr_YakuKind_LaserGate) {
            __assert("gryakulasergate.c", 0xF4, "gyp->kind == Gr_YakuKind_LaserGate");
        }

        if (gyp->state == 0) {
            GrGlobal* ground;
            GroundYakuLaserGateParam* gate_param;
            
            HSD_AObj* aobj;
            f32 zero;

            gyp = __ir1(gate_gobj->user_data);
            ground = grGlobalP;
            gate_param = __ir2(gyp->data->param.laserGate);
            aobj = __bi1(ground, gate_param);
            if (aobj == NULL) {
                __assert("gryakulasergate.c", 0x7D, "aobj");
            }
            gyp->lc.laserGate.start_frame = aobj->curr_frame;
            HSD_JObjSetFlags(ground->partsAll.parts[gate_param->run_joint].jobj, 0x10);
            zero = 0.0f;
            Gr_StateChange(gyp, 1, gate_param->stop_motion, gate_param->joint_index, 0, zero,
                          1.0f, zero);
        }
    }

    yaku = __ir4(gobj->user_data);
    if (yaku->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&yaku->fgm);
    }

    {
        f32 zero = 0.0f;
        Gr_StateChange(yaku, 1, -1, -1, 0, zero, zero, zero);
    }
}

static inline BOOL inl(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    switch (data->state) {
    case 0:
        return TRUE;
    }
    return FALSE;
}

s32 grYakuLaserGateCtrl_IsActive(HSD_GObj* gobj)
{
    s32 i;
    GroundYaku* data = gobj->user_data;
    GroundYakuLaserGateCtrlParam* desc = data->data->param.laserGateCtrl;
    for (i = 0; i < desc->targetNum; i++) {
        if (inl(data->lc.laserGateCtrl.gobj[i])) {
            return 1;
        }
    }
    return 0;
}
