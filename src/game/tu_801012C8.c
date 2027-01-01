#include "types.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grwork.h"
#include "game/grglobal.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/hitcoll.h"
#include "game/lbairride.h"
#include "game/gryakupillar.h"
#include "game/gryakueffect.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuIcePillar_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { fn_grYakuIcePillarDrop_Anim, NULL, NULL, NULL } },
    { { fn_grYakuIcePillarGone_Anim, NULL, NULL, NULL } },
    { { fn_grYakuIcePillarReturn_Anim, NULL, NULL, NULL } },
};

/* kind 39 */
GroundYakuFuncs var_grYakuIcePillar_Funcs = { var_grYakuIcePillar_StateTable, NULL, NULL, NULL, NULL };

void fn_grYakuIcePillar_Create(struct HSD_GObj* gobj, s32 data_kind) {
    fn_grYakuIcePillar_Init(grYakuCreate(0x27, data_kind), gobj);
}

void fn_grYakuIcePillar_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = (GrGlobal*)ground->user_data;
    GroundYakuPillarKind39Param* d = u->data->param.pillarKind39;

    u->lc.pillarKind39.coll_joint = grcoll_FindJoint(&grGlobalP->coll, o->partsAll.parts[d->coll_part].jobj);
    u->lc.pillarKind39.coll_joint->param = u->gobj;
    u->lc.pillarKind39.timer = 0;
    if (u->data->fgm_param != NULL) {
        if (d->ef_joint_num > 0) {
            gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->ef_joint[0], 0);
        } else {
            gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
        }
    }
    fn_grYakuIcePillarReturn_Enter(gobj);
}

void fn_grYakuIcePillarReturn_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* g = grGlobalP;
    GroundYakuPillarKind39Param* d = u->data->param.pillarKind39;

    if (d->hide_on_drop != 0) {
        HSD_JObjClearFlagsAll(g->partsAll.parts[d->joint_index].jobj, 0x10);
    }
    grcoll_SetJointColl(u->lc.pillarKind39.coll_joint, 1);
    HurtData_EndIntangibility(u->hit_coll);
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 1);
    }
    Gr_StateChange(u, 3, d->raise_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
    u->damage_cb = fn_grYakuIcePillar_DamageCb;
}

static inline void wait(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuPillarKind39Param* d = u->data->param.pillarKind39;
    u->lc.pillarKind39.timer = 5;
    Gr_StateChange(u, 2, d->raise_motion, d->joint_index, 0, 0.0f, 0.0f, 0.0f);
    u->damage_cb = fn_grYakuIcePillar_DamageCb;
}

void fn_grYakuIcePillarDrop_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    u->lc.pillarKind39.timer--;
    if (u->lc.pillarKind39.timer <= 5) {
        wait(gobj);
    }
}

void fn_grYakuIcePillarGone_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    u->lc.pillarKind39.timer--;
    if (u->lc.pillarKind39.timer <= 0) {
        fn_grYakuIcePillarReturn_Enter(gobj);
    }
}

static inline void stop(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 0, -1, u->data->param.pillarKind39->joint_index, 0, 0.0f, 0.0f, 0.0f);
    u->damage_cb = fn_grYakuIcePillar_DamageCb;
}

void fn_grYakuIcePillarReturn_Anim(HSD_GObj* gobj) {
    GrGlobal* g = grGlobalP;
    GroundYakuData* info = ((GroundYaku*) gobj->user_data)->data;
    GroundYakuPillarKind39Param* d = info->param.pillarKind39;

    if (info->fgm_param != NULL) {
        if (d->ef_joint_num > 0) {
            gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->ef_joint[0], 0);
        } else {
            gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
        }
    }
    if (!JObj_IsAnimPlaying(g->partsAll.parts[d->joint_index].jobj)) {
        stop(gobj);
    }
}

static inline void react(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuPillarKind39Param* d;
    GrGlobal* g;
    s32 i;
    s32 j;

    d = u->data->param.pillarKind39;
    g = grGlobalP;
    if (d->hide_on_drop != 0) {
        HSD_JObjSetFlagsAll(g->partsAll.parts[d->joint_index].jobj, 0x10);
    }
    grcoll_SetJointColl(u->lc.pillarKind39.coll_joint, 0);
    HurtData_BeginIntangibility(u->hit_coll);
    for (i = 0; i < d->ef_joint_num; i++) {
        for (j = 0; j < d->drop_ef_num; j++) {
            gryakueffect_RequestByEntryMode(gobj, &d->drop_ef[j], d->ef_joint[i], 0, 0, 0, 0);
        }
    }
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 0);
    }
    u->lc.pillarKind39.timer = d->drop_delay;
    Gr_StateChange(u, 1, d->drop_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void fn_grYakuIcePillar_DamageCb(HSD_GObj* gobj, HitDamage* hit) {
    GroundYaku* u = gobj->user_data;

    if (hit->taken > u->data->param.pillarKind39->drop_speed) {
        switch (hit->kind) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 6:
        case 7:
            react(gobj);
            break;
        }
    }
}
