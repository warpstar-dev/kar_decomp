#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grwork.h"
#include "sysdolphin/baselib/random.h"
#include "game/graudio.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/efrequest.h"
#include "dolphin/mtx.h"
#include "game/gryaku.h"
#include "game/gryakuaudio.h"
#include "game/grlib.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/gryakulib.h"
#include <sysdolphin/baselib/jobj.h>
#include "game/mpcoll.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuStationFire_StateTable[] = {
    { { grYakuStationFire_Anim, NULL, NULL, NULL } },
};

/* kind 65 */
GroundYakuFuncs grYakuStationFire_Funcs = { grYakuStationFire_StateTable, NULL, NULL, NULL, NULL };

void grYakuStationFire_Anim(HSD_GObj* gobj)
{
    GroundYakuBreakHpCollKind65Param* desc;
    GroundYaku* data = gobj->user_data;
    data->lc.breakHpCollKind65.fgm_timer--;
    if (data->lc.breakHpCollKind65.fgm_timer <= 0) {
        graudio_PlayFgmEntryId(&data->fgm, 0);
        desc = data->data->param.breakHpCollKind65;
        data->lc.breakHpCollKind65.fgm_timer = desc->fgm_interval_min + HSD_Randi(desc->fgm_interval_max - desc->fgm_interval_min);
    }
}

static inline void resetTimer(GroundYaku* data)
{
    GroundYakuBreakHpCollKind65Param* desc;
    desc = data->data->param.breakHpCollKind65;
    data->lc.breakHpCollKind65.fgm_timer = desc->fgm_interval_min + HSD_Randi(desc->fgm_interval_max - desc->fgm_interval_min);
}

static inline void create(s32 data_kind, s32 loc)
{
    Vec3 c;
    Vec3 b;
    Vec3 a;
    f32 f;
    f32 mtx[3][4];
    HSD_GObj* gobj;
    GroundYaku* data;
    HSD_JObj* jobj;
    GroundYakuBreakHpCollKind65Param* desc;
    grGetEventpos(loc, &a, &b, &c);
    gobj = grYakuCreate(0x41, data_kind);
    data = gobj->user_data;
    jobj = gobj->hsd_obj;
    desc = data->data->param.breakHpCollKind65;
    mpBuildBasisMtx(&a, &b, &c, mtx);
    HSD_JObjCopyMtx(jobj, mtx);
    f = desc->fire_scale;
    efRequest(gobj, EfKind_StationfireStart, data->ef_group, 0x6D, &a, &b, &c, &f);
    {
        f32 z = 0.0f;
        Gr_StateChange(data, 0, 0, -1, 0, z, 1.0f, z);
    }
    gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, 0, 1);
    resetTimer(data);
}

void grStationFire_StartAll(s32 data_kind, s32 base, s32 count)
{
    s32 i;
    for (i = 0; i < count; i++) {
        create(data_kind, base + i);
    }
}

void grStationFire_EndAll(void)
{
    GrGlobal* g = grGlobalP;
    HSD_GObj* gobj = HSD_GObjPLinkHead[8];
    while (gobj != NULL) {
        if (grYakuGetKind(gobj) == 0x41) {
            GroundYaku* data = gobj->user_data;
            HSD_JObj* jobj = gobj->hsd_obj;
            HSD_GObj* cur = gobj;
            GroundYakuBreakHpCollKind65Param* desc = data->data->param.breakHpCollKind65;
            f32 (*mtx)[4];
            Vec3 a;
            Vec3 b;
            Vec3 c;
            f32 f;
            mtx = HSD_JObjGetMtxPtr(jobj);
            c.x = mtx[0][1];
            c.y = mtx[1][1];
            c.z = mtx[2][1];
            b.x = mtx[0][2];
            b.y = mtx[1][2];
            b.z = mtx[2][2];
            a.x = mtx[0][3];
            a.y = mtx[1][3];
            a.z = mtx[2][3];
            f = desc->fire_scale;
            efRequest(g->main, EfKind_StationfireEnd, 4, 0x6D, &a, &b, &c, &f);
            gobj = gobj->next;
            graudio_StopActiveFgmSlot(&data->fgm);
            HSD_GObjFree(cur);
        } else {
            gobj = gobj->next;
        }
    }
}
