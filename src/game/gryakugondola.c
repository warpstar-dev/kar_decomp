#include "types.h"
#include "game/gryaku.h"
#include "game/gryakugondola.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/graudio.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbvector.h"
#include "game/grlib.h"
#include "game/emwork.h"
#include "dolphin/mtx.h"
#include "game/machine.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/gryakuaudio.h"
#include "game/ground.h"
#include "game/vecinline.h"
#include "msl/float.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuGondola_StateTable[] = {
    { { grYakuGondolaIdle_Anim, NULL, NULL, NULL } },
    { { grYakuGondolaRide_Anim, NULL, grYakuGondolaRide_Coll, NULL } },
};

/* kind 46 */
GroundYakuFuncs grYakuGondola_Funcs = { grYakuGondola_StateTable, NULL, NULL, NULL, NULL };

GroundYakuStateFuncs var_grYakuGondolaCtrl_StateTable[] = {
    { { grYakuGondolaCtrl_UpdateFgm, NULL, NULL, NULL } },
};

/* kind 47 */
GroundYakuFuncs var_grYakuGondolaCtrl_Funcs = { var_grYakuGondolaCtrl_StateTable, NULL, NULL, NULL, NULL };

void grYakuGondola_Create(struct HSD_GObj* ground, s32 data_kind) {
    grYakuGondola_Init(grYakuCreate(0x2E, data_kind), ground);
}

void grYakuGondola_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = ground->user_data;
    grcoll_FindZone(&grGlobalP->coll, o->partsAll.parts[u->data->param.gondola->release_joint].jobj, &u->lc.gondola.release_zone);
    u->lc.gondola.userGObj = NULL;
    u->lc.gondola.userDist = FLT_MAX;
    u->lc.gondola.userInZone = 0;
    grYakuGondolaIdle_Enter(gobj);
}

void grYakuGondolaIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    u->lc.gondola.userGObj = 0;
    if (u->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&u->fgm);
    }
    Gr_StateChange(u, 0, -1, -1, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuGondolaIdle_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    u->lc.gondola.userGObj = 0;
    u->lc.gondola.userDist = FLT_MAX;
}

void grYakuGondolaRide_Anim(HSD_GObj* gobj)
{
    Vec3 v;
    GroundYaku* gyp;
    GrGlobal* g;
    GroundYakuGondolaParam* d;
    gyp = gobj->user_data;
    g = grGlobalP;
    d = gyp->data->param.gondola;
    if (gyp->lc.gondola.userInZone) {
        if (d->launch_dir != NULL) {
            lbvector_NormalizeWithAxisFallback(d->launch_dir, &v);
        } else {
            grGetPartsAxisZ(d->joint, &v);
            lbvector_NormalizeWithAxisFallback(&v, &v);
        }
        vecScaleBy(&v, d->launch_speed);
        if (gyp->lc.gondola.userGObj == NULL) {
            __assert("gryakugondola.c", 0xB8, "gyp->lc.gondola.userGObj");
        }
        if (Machine_IsMachineGObj(gyp->lc.gondola.userGObj)) {
            if (d->launch_target != -1) {
                MachineGObj_EnterSuperJump(gyp->lc.gondola.userGObj, (*g->data->sub_anim_data->gondola)[d->launch_target]);
            } else {
                MachineGObj_ReleaseFromYaku(gyp->lc.gondola.userGObj, &v);
            }
        } else if (HSD_GObjGetId(gyp->lc.gondola.userGObj) == 0x15) {
            Enemy_ReleaseFromYaku(gyp->lc.gondola.userGObj, &v);
        }
        grYakuGondolaIdle_Enter(gyp->gobj);
        gyp->lc.gondola.userInZone = 0;
    }
}

void grYakuGondolaRide_Coll(HSD_GObj* gobj)
{
    Vec3 v;
    GroundYaku* u = gobj->user_data;
    grGetPartsTranslate(u->data->param.gondola->joint, &v);
    if (grIsPointInZone(u->lc.gondola.release_zone, &v)) {
        u->lc.gondola.userInZone = 1;
    }
}

s32 gryakugondola_IsInZone(HSD_GObj* gobj, s32 idx)
{
    Vec3 v;
    GroundYaku* u = gobj->user_data;
    if (u->state == 1) {
        return 0;
    }
    grGetPartsTranslate(u->data->param.gondola->joint, &v);
    return grIsPointInZone(idx, &v);
}

void gryakugondola_RecordNearestCatchCandidate(HSD_GObj* gobj, struct HSD_GObj* userGObj)
{
    Vec3 a;
    Vec3 b;
    f32 dist;
    GroundYaku* u = gobj->user_data;
    GroundYakuGondolaParam* d = u->data->param.gondola;
    MachineGObj_GetPos(userGObj, &a);
    grGetPartsTranslate(d->joint, &b);
    dist = PSVECDistance(&a, &b);
    if (u->lc.gondola.userGObj != NULL) {
        if (dist < u->lc.gondola.userDist) {
            u->lc.gondola.userGObj = userGObj;
            u->lc.gondola.userDist = dist;
        }
    } else {
        u->lc.gondola.userGObj = userGObj;
        u->lc.gondola.userDist = dist;
    }
}

s32 gryakugondola_StartRide(HSD_GObj* gobj, HSD_GObj* p)
{
    GroundYaku* u = gobj->user_data;
    if (u->lc.gondola.userGObj == p) {
        Gr_StateChange(u->gobj->user_data, 1, -1, -1, 0, 0.0f, 1.0f, 0.0f);
        return 1;
    }
    return 0;
}

void gryakugondola_GetReferencePositionAndVectors(HSD_GObj* gobj, Vec3* a, Vec3* b, Vec3* c)
{
    GroundYakuGondolaParam* d = ((GroundYaku*) gobj->user_data)->data->param.gondola;
    grGetPartsTranslate(d->joint, a);
    grGetPartsAxisZ(d->joint, b);
    grGetPartsAxisY(d->joint, c);
}

void gryakugondola_ReplaceCurrentUserGobj(HSD_GObj* gobj, HSD_GObj* oldAppGObj, HSD_GObj* userGObj)
{
    GroundYaku* gyp = gobj->user_data;
    if (gyp->lc.gondola.userGObj != oldAppGObj) {
        __assert("gryakugondola.c", 0x164, "gyp->lc.gondola.userGObj == oldAppGObj");
    }
    gyp->lc.gondola.userGObj = userGObj;
}

void grYakuGondolaCtrl_Create(void* ground, s32 data_kind) {
    grYakuGondolaCtrl_Init(grYakuCreate(0x2F, data_kind), ground);
}

void grYakuGondolaCtrl_Init(HSD_GObj* gobj, void* ground) {
    GroundYaku* u = gobj->user_data;
    GroundYakuGondolaKind47Param* d = u->data->param.gondolaKind47;
    s32 i;
    for (i = 0; i < d->gondolaNum; i++) {
        u->lc.gondolaKind47.gondolas[i] = grGetYakuGObj(d->gondolas[i]);
    }
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, -1, 0);
    }
    grYakuGondolaCtrl_Enter(gobj);
}

void grYakuGondolaCtrl_Enter(HSD_GObj* gobj) {
    Gr_StateChange(gobj->user_data, 0, -1, -1, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuGondolaCtrl_UpdateFgm(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuGondolaKind47Param* d = u->data->param.gondolaKind47;
    s32 i;
    for (i = 0; i < d->gondolaNum; i++) {
        if (((GroundYaku*)u->lc.gondolaKind47.gondolas[i]->user_data)->state == 1) {
            if (graudio_IsFgmPlaying(&u->fgm) == 0) {
                graudio_PlayFgmEntryId(&u->fgm, 0);
            }
            break;
        }
    }
    if (i == d->gondolaNum) {
        graudio_StopActiveFgmSlot(&u->fgm);
    }
}
