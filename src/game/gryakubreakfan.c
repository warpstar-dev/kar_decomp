#include "types.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/grwork.h"
#include "game/gryaku.h"
#include "game/gryakueffect.h"
#include "game/gryakuaudio.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/graudio.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtxtypes.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/hitcoll.h"
#include "game/gryakubreakfan.h"
#include "game/rider.h"
#include "game/machine.h"

void grYakuBreakFan_Create(HSD_GObj* ground, s32 data_kind)
{
    grYakuBreakFan_Init(grYakuCreate(0x1E, data_kind), ground);
}

void grYakuBreakFan_Init(HSD_GObj* gobj, HSD_GObj* ground)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakFanParam* desc = data->data->param.breakFan;
    data->lc.breakFan.remove_effect_id[0] = 0;
    data->lc.breakFan.remove_effect_id[1] = 0;
    data->lc.breakFan.remove_effect_id[2] = 0;
    if (data->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, desc->fgm_joint, 0);
    }
    grYakuBreakFanIdle_Enter(gobj);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuBreakFan_StateTable[] = {
    { { grYakuBreakFanIdle_Anim, NULL, NULL, NULL } },
    { { grYakuBreakFanBroken_Anim, NULL, NULL, NULL } },
};

/* kind 30 */
GroundYakuFuncs grYakuBreakFan_Funcs = { grYakuBreakFan_StateTable, NULL, NULL, NULL, NULL };

void grYakuBreakFanIdle_Enter(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakFanParam* desc = data->data->param.breakFan;
    Gr_StateChange(data, 0, desc->idle_motion, desc->break_part, 0, 0.0f, 1.0f, 0.0f);
    data->hurtbox_detect_cb = grYakuBreakFan_HurtboxDetectCb;
}

void grYakuBreakFanIdle_Anim(HSD_GObj* gobj)
{
    GroundYakuData* p = ((GroundYaku*)gobj->user_data)->data;
    GroundYakuBreakFanParam* desc = p->param.breakFan;
    if (p->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, desc->fgm_joint, 0);
    }
}

void grYakuBreakFanBroken_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakFanParam* desc = data->data->param.breakFan;
    s32 i;
    for (i = 0; i < desc->efBreakNum; i++) {
        if (data->lc.breakFan.remove_effect_id[i] != 0 && gryakueffect_IsEffectKeyActive(data->lc.breakFan.remove_effect_id[i]) == 0) {
            data->lc.breakFan.remove_effect_id[i] = 0;
        }
    }
    for (i = 0; i < desc->efBreakNum; i++) {
        if (data->lc.breakFan.remove_effect_id[i] != 0) {
            break;
        }
    }
    if (i == desc->efBreakNum) {
        if (data->fgm.idData != NULL && data->fgm.idData->queued) {
            graudio_StopActiveFgmSlot(&data->fgm);
        }
        HSD_GObjFree(gobj);
    }
}

#define doBreak doBreak_80107370

static inline void doBreak(HSD_GObj* gobj, Vec3* pos)
{
    GrGlobal* g = grGlobalP;
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakFanParam* param = data->data->param.breakFan;
    s32 i;
    if (param->hide_on_break != 0) {
        HSD_JObjSetFlagsAll(g->partsAll.parts[param->break_part].jobj, 0x10);
    }
    HurtData_BeginIntangibility(data->hit_coll);
    if (param->efBreakNum > GrYakuBreakFan_RemoveEffectIdNumMax) {
        __assert("gryakubreakfan.c", 0xA1, "param->efBreakNum <= GrYakuBreakFan_RemoveEffectIdNumMax");
    }
    for (i = 0; i < param->efBreakNum; i++) {
        data->lc.breakFan.remove_effect_id[i] = gryakueffect_RequestByEntryMode(gobj, &param->efBreak[i], param->fgm_joint, 0, 0, pos, 0);
    }
    if (data->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&data->fgm, 0);
    }
    Gr_StateChange((struct GroundYaku*)data, 1, param->break_motion, param->break_part, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuBreakFan_HurtboxDetectCb(HSD_GObj* gobj, HSD_GObj** owner)
{
    Vec3 pos;
    HSD_GObj* hit = *owner;
    s32 k = HSD_GObjGetId(hit);
    if (k == 0x10 || k == 0x11) {
        switch (k) {
        case 0x10:
            MachineGObj_GetPosDelta(hit, &pos);
            break;
        case 0x11:
            RiderGObj_GetMachinePosDelta(hit, &pos);
            break;
        }
        doBreak(gobj, &pos);
    }
}
