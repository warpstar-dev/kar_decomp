#include "types.h"
#include "game/gryaku.h"
#include "game/gryakulighttunnel.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grwork.h"
#include "game/grswitch.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/grairglider.h"

void grYakuLightTunnel_Create(struct HSD_GObj* gobj, s32 data_kind) {
    grYakuLightTunnel_Init(grYakuCreate(0x33, data_kind), gobj);
}

void grYakuLightTunnel_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = ground->user_data;
    GroundYakuLightTunnelParam* d = u->data->param.lightTunnel;
    s32 i;

    u->lc.lightTunnel.close_delay = 0;
    for (i = 0; i < d->switchZoneNum; i++) {
        grSetSwitchZoneGObj(o, gobj, d->switchZone[i]);
    }
    grYakuLightTunnelIdle_Enter(gobj);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuLightTunnel_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { grYakuLightTunnelOpen_Anim, NULL, NULL, NULL } },
    { { grYakuLightTunnelWait_Anim, NULL, NULL, NULL } },
    { { grYakuLightTunnelClose_Anim, NULL, NULL, NULL } },
};

/* kind 51 */
GroundYakuFuncs grYakuLightTunnel_Funcs = { grYakuLightTunnel_StateTable, NULL, NULL, NULL, NULL };

/* the tunnel's light zones at v of the way from unlit to lit */
static inline void setLightZones(GroundYakuLightTunnelParam* param, f32 v)
{
    s32 i;
    for (i = 0; i < param->light_zone_num; i++) {
        GroundYakuLightTunnelZone* zone = param->zone;

        grAreaLight_LerpZone(&grGlobalP->coll, param->light_zones[i], zone->light_unlit, zone->light_lit, v);
    }
}

void grYakuLightTunnelIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* r29 = gobj->user_data;
    GroundYakuLightTunnelParam* r28 = r29->data->param.lightTunnel;
    setLightZones(r28, 0.0f);
    Gr_StateChange(r29, 0, r28->motions, r28->joint_index, 0,
                  0.0f, 0.0f,
                  0.0f);
}

/* Plain static: compiled here, so its "aobj" takes the first .sdata slot ahead of HSD_AObjGetEndFrame's "aobj.h";
   auto-inlined into grYakuLightTunnel_Trigger, the out-of-line copy is stripped. */
static void doKill(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* g;
    struct HSD_AObj* aobj;
    GroundYakuLightTunnelParam* d;
    f32 f;

    d = u->data->param.lightTunnel;
    g = grGlobalP;
    if (u->state == 0) {
        f = 0.0f;
    } else {
        aobj = g->partsAll.parts[d->joint_index].jobj->aobj;
        if (aobj == NULL) {
            __assert("gryakulighttunnel.c", 0x8B, "aobj");
        }
        f = aobj->end_frame - aobj->curr_frame;
        f = (f < 0.0f) ? 0.0f : f;
    }
    Gr_StateChange(u, 1, d->motions, d->joint_index, 0, f, 1.0f, 0.0f);
}

/* fully lit (grYakuLightTunnelOpen_Anim): zones at 1, close_delay from the zone's data, state 2 */
static inline void finishLit(HSD_GObj* gobj)
{
    GroundYaku* r29 = gobj->user_data;
    GroundYakuLightTunnelParam* r28 = r29->data->param.lightTunnel;
    setLightZones(r28, 1.0f);
    r29->lc.lightTunnel.close_delay = r28->zone->close_delay;
    Gr_StateChange(r29, 2, r28->var_wait_motion, r28->joint_index, 0,
                  0.0f, 1.0f,
                  0.0f);
}

static inline HSD_JObj* getJObj(GroundYakuLightTunnelParam* d)
{
    return grGlobalP->partsAll.parts[d->joint_index].jobj;
}

void grYakuLightTunnelOpen_Anim(HSD_GObj* gobj)
{
    GroundYakuLightTunnelParam* d = ((GroundYaku*)gobj->user_data)->data->param.lightTunnel;
    HSD_JObj* e = getJObj(d);
    HSD_AObj* a = e->aobj;
    f32 end = HSD_AObjGetEndFrame(a);
    setLightZones(d, HSD_AObjGetCurrFrame(a) / end);
    if (JObj_IsAnimPlaying(e) == 0 && JObj_IsMatAnimPlaying(e) == 0) {
        finishLit(gobj);
    }
}

void grYakuLightTunnelWait_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    u->lc.lightTunnel.close_delay--;
    if (u->lc.lightTunnel.close_delay <= 0) {
        GroundYaku* u2 = gobj->user_data;
        GroundYakuLightTunnelParam* d = u2->data->param.lightTunnel;
        Gr_StateChange(u2, 3, d->close_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
    }
}

void grYakuLightTunnelClose_Anim(HSD_GObj* gobj)
{
    GroundYakuLightTunnelParam* d = ((GroundYaku*)gobj->user_data)->data->param.lightTunnel;
    HSD_JObj* e = getJObj(d);
    HSD_AObj* a = e->aobj;
    f32 end = HSD_AObjGetEndFrame(a);
    setLightZones(d, 1.0f - HSD_AObjGetCurrFrame(a) / end);
    if (JObj_IsAnimPlaying(e) == 0 && JObj_IsMatAnimPlaying(e) == 0) {
        grYakuLightTunnelIdle_Enter(gobj);
    }
}

void grYakuLightTunnel_Trigger(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuLightTunnelParam* d = u->data->param.lightTunnel;

    switch (u->state) {
    case 2:
        u->lc.lightTunnel.close_delay = d->zone->close_delay;
        break;
    case 0:
    case 3:
        doKill(gobj);
        break;
    }
}
