#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryaku.h"
#include "game/gryakuaudio.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/grlib.h"
#include "game/itdata.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbairride.h"
#include "game/graudio.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/gryakulib.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuSecretChamber_StateTable[] = {
    { { grYakuSecretChamber_Anim, NULL, NULL, NULL } },
};

/* kind 66 */
GroundYakuFuncs grYakuSecretChamber_Funcs = { grYakuSecretChamber_StateTable, NULL, NULL, NULL, NULL };

void grYakuSecretChamber_Create(HSD_GObj* ground, s32 data_kind, s32 eventpos_start, s32 eventpos_count)
{
    GrGlobal* gp = ground->user_data;
    HSD_GObj* gobj = grYakuCreate(0x42, data_kind);
    GroundYaku* gyp = gobj->user_data;
    GroundYakuKind66Param* param = gyp->data->param.kind66;
    gyp->lc.breakHpCollKind66.jobj = gp->partsAll.parts[param->joint_index].jobj;
    gyp->lc.breakHpCollKind66.coll_joint = grcoll_FindJoint(&gp->coll, gyp->lc.breakHpCollKind66.jobj);
    spawnSecretChamberItems(gyp, eventpos_start, eventpos_count);
    Gr_StateChange(gyp, 0, param->anim_entry, param->joint_index, 0, 0.0f, 1.0f, 0.0f);
    gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, param->joint_index, 0);
    graudio_PlayFgmEntryId(&gyp->fgm, 0);
}

#include "game/mpcoll.h"

void spawnSecretChamberItems(GroundYaku* gyp, s32 loc, s32 arg)
{
    GroundYakuKind66Param* desc = gyp->data->param.kind66;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 out;
    f32 mtx[3][4];
    s32 h;
    s32 i;
    grGetEventpos(loc, &a, &b, &c);
    mpBuildBasisMtx(&a, &b, &c, mtx);
    h = CityItem_GetEventItem(9);
    for (i = 0; i < desc->items->num; i++) {
        PSMTXMultVec(mtx, &desc->items->pos[i], &out);
        if (h != -1) {
            itlib_SpawnItemAtPos(h, 8, 0, &out);
        }
    }
}

void grYakuSecretChamber_Anim(HSD_GObj* gobj)
{
    GroundYaku* gyp = gobj->user_data;
    if (JObj_IsAnimPlaying(gyp->lc.breakHpCollKind66.jobj) == 0) {
        grcoll_SetJointColl(gyp->lc.breakHpCollKind66.coll_joint, 0);
        graudio_StopActiveFgmSlot(&gyp->fgm);
        HSD_GObjFree(gobj);
    }
}

HSD_GObj* grYakuUFO_StartOrCreate(s32 data_kind)
{
    HSD_GObj* gobj;
    for (gobj = HSD_GObjPLinkHead[8]; gobj != NULL; gobj = gobj->next) {
        if (grYakuGetKind(gobj) == 0x43) {
            grYakuUFO_Start(gobj);
            return gobj;
        }
    }
    return grYakuUFO_Create(data_kind);
}
