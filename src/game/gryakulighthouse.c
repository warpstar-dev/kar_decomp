#include "types.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/gryakuaudio.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/graudio.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "game/grlib.h"
#include "game/grcommon.h"
#include "game/gryakulib.h"
#include "game/greventlighthouse.h"
#include "game/gryakuwhispywoods.h"
#include "msl/float.h"

void Lighthouse_Create(void* ground, s32 data_kind) {
    Lighthouse_Init(grYakuCreate(0x44, data_kind), ground);
}

/* kind 68's init (Lighthouse_Create creates kind 0x44): the light's zones start off */
void Lighthouse_Init(HSD_GObj *gobj, void* ground)
{
  GrGlobal *g;
  GroundYaku *gyp;
  GroundYakuBreakHpCollKind68Param *param;
  s32 i;
  gyp = gobj->user_data;
  g = grGetGlobalP();
  param = gyp->data->param.breakHpCollKind68;
  for (i = 0; i < param->zoneNum; i++)
  {
    g->zone[param->zones[i]].enabled = 0;
  }
  gyp->lc.breakHpCollKind68.event = 0;
  gyp->lc.breakHpCollKind68.var_restart = 0;
  gyp->lc.breakHpCollKind68.var_end_requested = 0;
  if (gyp->data->fgm_param != ((void *) 0))
  {
    gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, param->joint_index, 0);
  }
  LighthouseIdle_Enter(gobj);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs Lighthouse_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { LighthouseReady_Anim, NULL, NULL, NULL } },
    { { LighthouseStart_Anim, NULL, NULL, NULL } },
    { { LighthouseActive_Anim, NULL, NULL, NULL } },
    { { LighthouseStop_Anim, NULL, NULL, NULL } },
};

/* kind 68 */
GroundYakuFuncs Lighthouse_Funcs = { Lighthouse_StateTable, NULL, NULL, NULL, NULL };

void LighthouseIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 0, u->data->param.breakHpCollKind68->idle_motion, u->data->param.breakHpCollKind68->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void LighthouseReady_Anim(HSD_GObj* gobj) {
    if (JObj_IsAnimRewinded(grGlobalP->partsAll.parts[((GroundYaku*) gobj->user_data)->data->param.breakHpCollKind68->joint_index].jobj) != 0) {
        GroundYaku* u = gobj->user_data;
        Gr_StateChange(u, 2, u->data->param.breakHpCollKind68->start_motion, u->data->param.breakHpCollKind68->joint_index, 0, 0.0f, 1.0f, 0.0f);
    }
}

static inline void enterActive(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHpCollKind68Param* d = u->data->param.breakHpCollKind68;
    s32 i;
    GrGlobal* g = grGlobalP;
    for (i = 0; i < d->zoneNum; i++) {
        g->zone[d->zones[i]].enabled = 1;
    }
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 0);
    }
    Gr_StateChange(u, 3, d->light_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void LighthouseStart_Anim(HSD_GObj* gobj) {
    if (JObj_IsAnimPlaying(grGlobalP->partsAll.parts[((GroundYaku*) gobj->user_data)->data->param.breakHpCollKind68->joint_index].jobj) == 0) {
        enterActive(gobj);
    }
}

static inline void enterEnd(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHpCollKind68Param* d = u->data->param.breakHpCollKind68;
    GrGlobal* g = grGlobalP;
    s32 i;
    grEventLighthouse_EnterFinishState(u->lc.breakHpCollKind68.event);
    u->lc.breakHpCollKind68.event = NULL;
    u->lc.breakHpCollKind68.var_end_requested = 0;
    for (i = 0; i < d->zoneNum; i++) {
        g->zone[d->zones[i]].enabled = 0;
    }
    if (u->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&u->fgm);
    }
    Gr_StateChange(u, 4, d->end_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void LighthouseActive_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* g = grGlobalP;
    GroundYakuBreakHpCollKind68Param* d = u->data->param.breakHpCollKind68;
    if (u->lc.breakHpCollKind68.var_end_requested && JObj_IsAnimRewinded(g->partsAll.parts[d->joint_index].jobj) != 0) {
        enterEnd(gobj);
    }
}

void LighthouseStop_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (JObj_IsAnimPlaying(grGlobalP->partsAll.parts[u->data->param.breakHpCollKind68->joint_index].jobj) == 0) {
        if (u->lc.breakHpCollKind68.var_restart) {
            GroundYaku* u2 = gobj->user_data;
            GroundYakuBreakHpCollKind68Param* d = u2->data->param.breakHpCollKind68;
            u2->lc.breakHpCollKind68.var_restart = 0;
            Gr_StateChange(u2, 1, d->idle_motion, d->joint_index, 4, 0.0f, 0.0f, 0.0f);
        } else {
            GroundYaku* u3 = gobj->user_data;
            Gr_StateChange(u3, 0, u3->data->param.breakHpCollKind68->idle_motion, u3->data->param.breakHpCollKind68->joint_index, 0, 0.0f, 1.0f, 0.0f);
        }
    }
}

void CityLighthouse_Begin(HSD_GObj* gobj, struct EvState* event) {
    GroundYaku* u = gobj->user_data;
    u->lc.breakHpCollKind68.event = event;
    switch (grYakuGetState(gobj)) {
    case 0: {
        GroundYaku* u2 = gobj->user_data;
        GroundYakuBreakHpCollKind68Param* d = u2->data->param.breakHpCollKind68;
        u2->lc.breakHpCollKind68.var_restart = 0;
        Gr_StateChange(u2, 1, d->idle_motion, d->joint_index, 4, 0.0f, 0.0f, 0.0f);
        break;
    }
    case 4:
        u->lc.breakHpCollKind68.var_restart = 1;
        break;
    default:
        u->lc.breakHpCollKind68.event = NULL;
        break;
    }
}

void Lighthouse_RequestEnd(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    u->lc.breakHpCollKind68.var_end_requested = 1;
}

s32 Lighthouse_GetHealAtPos(Vec3* pos, f32* out, f32 val) {
    HSD_GObj* gobj;
    GroundYakuBreakHpCollKind68Param* d;
    s32 i;
    f32 s;
    Vec3 p;
    Vec3 dir;

    *out = 0.0f;
    for (gobj = plinklow_gobjs[8]; gobj != NULL; gobj = gobj->prev) {
        if (grYakuGetKind(gobj) == 0x44) {
            break;
        }
    }
    if (gobj != NULL) {
        d = ((GroundYaku*) gobj->user_data)->data->param.breakHpCollKind68;
        if (grYakuGetState(gobj) == 3) {
            for (i = 0; i < d->segment_count; i++) {
                grGetPartsTranslate(d->segments[i], &p);
                grGetPartsAxisY(d->segments[i], &dir);
                lbvector_NormalizeWithAxisFallback(&dir, &dir);
                s = -d->light_length;
                dir.x *= s;
                dir.y *= s;
                dir.z *= s;
                dir.x += p.x;
                dir.y += p.y;
                dir.z += p.z;
                if (grIsPointInSegmentCone(pos, &p, &dir, d->light_radius_growth, d->light_radius) != 0) {
                    if (val > 0.0f) {
                        *out = val < *d->var_light_heal_max ? val : *d->var_light_heal_max;
                    }
                    return 1;
                }
            }
        }
    }
    return 0;
}

s32 grIsPointInSegmentCone(Vec3* pos, Vec3* a, Vec3* b, f32 scale, f32 offset) {
    Vec3 v;
    f32 t = grProjectPointOnLine(a, b, pos, &v);
    if (t >= 0.0f && t <= 1.0f && PSVECMag(&v) < scale * t + offset) {
        return 1;
    }
    return 0;
}

s32 Lighthouse_FindNearestLightPos(Vec3* pos, Vec3* out) {
    HSD_GObj* gobj;
    GroundYakuBreakHpCollKind68Param* d;
    s32 i;
    f32 s;
    f32 best;
    f32 dist;
    Vec3 p;
    Vec3 dir;
    Vec3 hit;

    for (gobj = plinklow_gobjs[8]; gobj != NULL; gobj = gobj->prev) {
        if (grYakuGetKind(gobj) == 0x44) {
            break;
        }
    }
    if (gobj != NULL) {
        d = ((GroundYaku*) gobj->user_data)->data->param.breakHpCollKind68;
        if (grYakuGetState(gobj) == 3) {
            best = FLT_MAX;
            for (i = 0; i < d->segment_count; i++) {
                grGetPartsTranslate(d->segments[i], &p);
                grGetPartsAxisY(d->segments[i], &dir);
                lbvector_NormalizeWithAxisFallback(&dir, &dir);
                s = -d->light_length;
                dir.x *= s;
                dir.y *= s;
                dir.z *= s;
                dir.x += p.x;
                dir.y += p.y;
                dir.z += p.z;
                if (grIsFaceIdInvalid(EnvColl_RaycastAny(&p, &dir, &hit)) == 0) {
                    dist = PSVECDistance(pos, &hit);
                    if (dist < best) {
                        best = dist;
                        *out = hit;
                    }
                }
            }
return best < FLT_MAX ? TRUE : FALSE;
        }
    }
    return 0;
}
