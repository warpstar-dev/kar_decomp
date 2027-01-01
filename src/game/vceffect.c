#include "types.h"
#include "game/vcwork.h"
#include "game/efdata.h"
#include "game/machine.h"
#include "game/vcdata.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "game/grlib.h"
#include "game/efrequest.h"
#include "game/vecinline.h"
#include "msl/math_inline.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/random.h"
#include "game/lbairride.h"
#include "msl/math.h"
#include "game/rider.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/efglobal.h"
#include "sysdolphin/baselib/gobj.h"

void vcAllocEfGroups(VcWork* p) {
    p->ef_group[0] = efAllocGroup();
    p->ef_group[1] = efAllocGroup();
    p->ef_group[2] = efAllocGroup();
    p->view_ef_group = -1;
}

void vcFreeEfGroups(VcWork* p) {
    efKillGroup(p->ef_group[0]);
    efKillGroup(p->ef_group[1]);
    efKillGroup(p->ef_group[2]);
    efFreeGroup(p->ef_group[0]);
    efFreeGroup(p->ef_group[1]);
    efFreeGroup(p->ef_group[2]);
    vcFreeViewEffectGroup(p);
}

void vcFreeViewEffectGroup(VcWork* p) {
    if (p->view_ef_group != -1) {
        efKillGroup(p->view_ef_group);
        efFreeGroup(p->view_ef_group);
        p->view_ef_group = -1;
    }
}

void vcDestroyStateEfGroup(VcWork* p) {
    efDestroyGroup(p->ef_group[1]);
}

void vcDestroyActionEfGroup(VcWork* p) {
    efDestroyGroup(p->ef_group[2]);
}

void vcInitSurfaceEffect(VcWork* p) {
    p->surface_ef_dist = stc_vcCommonParam->surface_ef_dist;
}

static inline f32 fabs_(f32 x)
{
    if (x < 0.0f) {
        return -x;
    }
    return x;
}

s32 vcSurfaceEffectTable[][24] = {
    {
        0x5A56C, 0x5A56D, 0x5A56E, 0x5A568, 0x5A56B, 0x5A56F, 0x5A56F, 0x5A570, 0x5A569, 0x5A56A, 0x5A56A, 0x5A575, 0x5A571,
        0x5A572, 0x5A573, 0x5A574, 0x5A573, 0x5A576, 0x5A570, 0x5A56B, 0x5A56B, 0x5A574, 0x5A573, -1,
    },
    {
        0x5A56C, 0x5A56D, 0x5A56E, 0x5A568, 0x5A578, 0x5A56F, 0x5A56F, 0x5A570, 0x5A569, 0x5A578, 0x5A578, 0x5A575, 0x5A571,
        0x5A572, 0x5A578, 0x5A574, 0x5A578, 0x5A576, 0x5A570, 0x5A578, 0x5A578, 0x5A574, 0x5A578, -1,
    },
};

void vcUpdateSurfaceEffect(VcWork* p)
{
    Vec3 v;
    Vec3 a;
    Vec3 dir;
    Vec3 c1;
    Vec3 c2;
    Vec3 out;
    struct HSD_JObj* jobj;
    s32 t;
    f32 len;
    f32 s;

    if (p->surface_ef_dist <= 0.0f) {
        jobj = p->joints->jobj;
        len = PSVECMag(&p->move_delta);
        a = p->surface_ef_normal;
        s = -vcGetEnvSphereRadius(p);
        v.x = a.x * s;
        v.y = a.y * s;
        v.z = a.z * s;
        vcGetEnvSpherePos(p, &out);
        out.x += v.x;
        out.y += v.y;
        out.z += v.z;
        v.x = out.x - p->pos.x;
        v.y = out.y - p->pos.y;
        v.z = out.z - p->pos.z;
        if (len > 1e-05f) {
            dir.x = p->move_delta.x * (s = 1.0f / len);
            dir.y = p->move_delta.y * s;
            dir.z = p->move_delta.z * s;
        } else {
            dir = p->forward;
        }
        if (1.0f - fabs_(vlInner(&a, &dir)) < 1e-05f) {
            lbvector_GetNonParallel(&a, &dir);
        }
        lbvector_CrossNormalize(&a, &dir, &c1);
        lbvector_CrossNormalize(&dir, &c1, &c2);
        t = vcSurfaceEffectTable[p->kind][grGetMaterialEffectColumn(p->surface_ef_material)];
        if (t >= 0) {
            efRequest(p->gobj, t, p->ef_group[0], 0xD9, jobj, &v, &dir, &c2);
        }
        p->surface_ef_dist = stc_vcCommonParam->surface_ef_interval;
    }
}

/* Stand-in for a function of this file that the linker strips: its int->float conversion puts the
 * conversion magic at 0x805E1B20, after vcUpdateSurfaceEffect's 0 / 1e-5 / 1 and before vcRequestScriptEffect's 2 / 0.5, where
 * the target has it. vcUpdateEffects, the only converter left, would pool it after vcRequestLandingEffect's doubles. */
static f32 truncf_(f32 x) { return (f32)(s32)x; }

void vcAddSurfaceEffectDist(VcWork* p, s32 surface_ef_material, Vec3* v, f32 f) {
    f32 len = PSVECMag(&p->move_delta);
    if (len >= stc_vcCommonParam->surface_ef_dist) {
        p->surface_ef_dist -= len * f;
        p->surface_ef_material = surface_ef_material;
        p->surface_ef_normal = *v;
    }
}

void vcUpdateGroundSurfaceEffectScaled(VcWork* p, f32 f) {
    if (p->ground_contact) {
        switch (p->ground_material) {
        case 0x14:
            p->over_oil = 1;
        case 0x1D:
            p->over_water = 1;
        }
        vcAddSurfaceEffectDist(p, p->ground_material, &p->ground_normal, f);
    } else {
        if (p->surface_ef_dist > stc_vcCommonParam->surface_ef_dist) {
            p->surface_ef_dist = stc_vcCommonParam->surface_ef_dist;
        }
        if (p->probe_tri != -1 && grGetCollisionFaceMaterialId(p->probe_tri) == 0x1D) {
            p->over_water = 1;
        }
    }
}

void vcUpdateGroundSurfaceEffect(VcWork* p) {
    if (p->ground_contact) {
        switch (p->ground_material) {
        case 0x14:
            p->over_oil = 1;
        case 0x1D:
            p->over_water = 1;
        }
        vcAddSurfaceEffectDist(p, p->ground_material, &p->ground_normal, 1.0f);
    } else {
        if (p->surface_ef_dist > stc_vcCommonParam->surface_ef_dist) {
            p->surface_ef_dist = stc_vcCommonParam->surface_ef_dist;
        }
        if (p->probe_tri != -1 && grGetCollisionFaceMaterialId(p->probe_tri) == 0x1D) {
            p->over_water = 1;
        }
    }
}

void vcRequestQuakeEffect(VcWork* p, s32 a) {
    s32 k = vcGetRiderPly(p);
    if (k != 5) {
        efRequest(*(void**)p, a + EfKind_QuakeS, p->ef_group[0], 0x1FA, k, 0, 0);
    }
}

void vcRequestScriptEffect(VcWork* p, s32 id, s32 part, s32 attach, s32 which, s32 useAlt, Vec3* pos, Vec3* range, f32 f) {
    Vec3 v;
    Vec3 w;
    f32 one;
    HSD_JObj* jobj;
    s32 snd;
    s32 k;
    f32 r;

    if (*(void**)(&p->rider_gobj) != NULL && useAlt != 0) {
        jobj = p->joints[p->param.rider_sit_bone_idx].jobj;
    } else {
        jobj = p->joints[part].jobj;
    }
    switch (which) {
    case 0:
        snd = p->ef_group[0];
        break;
    case 1:
        snd = p->ef_group[1];
        break;
    case 2:
        snd = p->ef_group[2];
        break;
    }
    if (id < 240000) {
        v = *pos;
        r = HSD_Randf();
        v.x += 2.0f * range->x * (r - 0.5f);
        r = HSD_Randf();
        v.y += 2.0f * range->y * (r - 0.5f);
        r = HSD_Randf();
        v.z += 2.0f * range->z * (r - 0.5f);
        if (attach != 0) {
            if (v.x || v.y || v.z) {
                efRequest(*(void**)p, id, snd, 0xD2, jobj, &v);
            } else {
                efRequest(*(void**)p, id, snd, 0xCB, jobj);
            }
        } else {
            JObj_GetWorldPosition(jobj, &v, &w);
            efRequest(NULL, id, 0, 0x64, &w);
        }
    } else {
        k = vcGetRiderPly(p);
        switch (id) {
        case EfKind_DamageFire:
        case EfKind_DamageFireSmoke:
        case EfKind_DamageThunder:
            one = 1.0f;
            efRequest(*(void**)p, id, snd, 0xD5, jobj, &one);
            break;
        case EfKind_QuakeS:
        case EfKind_QuakeM:
        case EfKind_QuakeL:
            efRequest(*(void**)p, id, snd, 0x1FA, k, 0, &p->pos);
            break;
        case EfKind_QuakeFrame:
            efRequest(*(void**)p, id, snd, 0x1FB, k, 0, &p->pos, (s32)f);
            break;
        case EfKind_QuakeSAll:
        case EfKind_QuakeMAll:
        case EfKind_QuakeLAll:
            efRequest(*(void**)p, id, snd, 0x1FE, 0, &p->pos);
            break;
        case EfKind_QuakeFrameAll:
            efRequest(*(void**)p, id, snd, 0x1FF, 0, &p->pos, 0);
            break;
        }
    }
}

void vcRequestLandingEffect(VcWork* p, s32 kind) {
    Vec3 up;
    Vec3 dir;
    Vec3 side;
    f32 s14;
    f32 s10;
    f32 sC;
    f32 s8;

    if (p->perfect_landing) {
        s14 = 1.0f;
        efRequest(p->gobj, EfKind_Nicelanding, p->ef_group[0], 0xD5, p->joints[0].jobj, &s14);
    } else {
        dir = p->ground_normal;
        if (1.0 - fabs(vlInner(&p->forward, &dir)) < 9.999999747378752e-06) {
            lbvector_GetNonParallel(&p->forward, &up);
        } else {
            lbvector_CrossNormalize(&dir, &p->forward, &side);
            lbvector_CrossNormalize(&side, &dir, &up);
        }
        if (p->bad_landing) {
            s10 = 1.0f;
            efRequest(p->gobj, EfKind_Badlanding, p->ef_group[0], 0xDC, p->joints[0].jobj, &up, &dir, &s10);
        } else {
            sC = 1.0f;
            efRequest(p->gobj, EfKind_Normallanding, p->ef_group[0], 0xDC, p->joints[0].jobj, &up, &dir, &sC);
        }
    }
    if (kind == 0x15 || kind == 0xF) {
        s8 = p->param.ef_scale;
        efRequest(p->gobj, EfKind_P_2_KibySplashAll, p->ef_group[0], 0xD0, p->joints[0].jobj, &s8);
    }
}

void vcExtendBoostFrames(VcWork* p, s32 boost_frames) {
    if (p->boost_frames < boost_frames) {
        p->boost_frames = boost_frames;
    }
}

void vcTickEffectTimers(VcWork* p) {
    if (p->boost_flash_frames != 0) {
        p->boost_flash_frames--;
    }
    if (p->charge_ef_timer != 0) {
        p->charge_ef_timer--;
    }
    {
        p->charge_rising = 0;
    }
    if (p->water_ef_timer != 0) {
        p->water_ef_timer--;
    }
    {
        p->over_water = 0;
        p->over_oil = 0;
    }
}

#define PART(p) ((p)->joints[stc_vcDataKind[(p)->kind]->param->center_joint].jobj)

static inline Vec3 getPos(VcWork* p) {
    Vec3 v;
    if (p->ground_contact) {
        v = p->ground_pos;
    } else {
        v = p->probe_pos;
    }
    return v;
}

void vcUpdateEffects(VcWork* p) {
    s32 kind;
    void* jobj;
    Vec3 pos;
    Vec3 out;
    f32 k;
    s32 id;

    kind = vcMakeKind(p->kind, p->machine_kind);
    if ((kind == 4 || kind == 5) && (p->boost_applied || p->dash_applied) && p->boost_flash_frames == 0) {
        p->boost_flash_frames = stc_vcCommonParam->boost_min_frames;
        vcApplyColAnim(p, 0x1E, 0);
        if (p->boost_frames < stc_vcCommonParam->boost_min_frames) {
            p->boost_frames = stc_vcCommonParam->boost_min_frames;
        }
    }
    if (p->boost_frames != 0) {
        if (PSVECMag(&p->move_delta) > stc_vcCommonParam->stopped_speed) {
            efRequest(p->gobj, EfKind_P_1_DashSlip, p->ef_group[0], 0xCD, p->joints[0].jobj);
        }
        p->boost_frames--;
    }
    p->trail_ef_accum += p->trail_force;
    if (p->trail_ef_accum >= stc_vcCommonParam->trail_ef_step) {
        efRequest(p->gobj, p->param.trail_effect, p->ef_group[0], 0xD7, PART(p), &p->forward);
        p->trail_ef_accum -= stc_vcCommonParam->trail_ef_step * (f32)(s32)(p->trail_ef_accum / stc_vcCommonParam->trail_ef_step);
    }
    if (p->charge_applied && p->charge_rising) {
        jobj = PART(p);
        if (p->view_ef_group == -1 && p->rider_gobj != NULL) {
            p->view_ef_group = efAllocGroupWithLink();
            efSetGroupOnlyCObj(p->view_ef_group, RiderGObj_GetCObj(p->rider_gobj));
        }
        efRequest(p->gobj, EfKind_P_1_PushChrageA, p->view_ef_group, 0xCB, jobj);
        if (p->charge_ef_timer == 0) {
            efRequest(p->gobj, EfKind_P_1_PushChrageB, p->view_ef_group, 0xCB, jobj);
            p->charge_ef_timer = stc_vcCommonParam->charge_ef_interval;
        }
    }
    if (p->over_water && p->water_ef_timer == 0) {
        pos = getPos(p);
        if (!p->over_oil) {
            k = 1.0f;
            id = EfKind_Waterripple;
        } else {
            k = 0.05f;
            id = EfKind_Oilripple;
        }
        out.x = p->gravity_up.x * k + pos.x;
        out.y = p->gravity_up.y * k + pos.y;
        out.z = p->gravity_up.z * k + pos.z;
        efRequest(p->gobj, id, p->ef_group[0], 0x69, &out, &p->forward, &p->up);
        p->water_ef_timer = stc_vcCommonParam->water_ef_interval;
    }
}

void fn_vcFinishEffect_Think(HSD_GObj* gobj) {
    EfUser* d = gobj->user_data;
    EfObj* ep = d->ep;
    VcWork* r;
    HSD_JObj* jobj;
    f32 len;
    Vec3 v;

    if (d->timer == 0) {
        efDestroyByKey(ep->id);
        return;
    }
    jobj = gobj->hsd_obj;
    r = ep->owner->user_data;
    len = PSVECMag(&r->move_delta);
    if (len > 1e-05f) {
        vecScale(&v, &r->move_delta, 1.0f / len);
    } else {
        v = r->forward;
    }
    if (1.0f - fabs_(vlInner(&r->gravity_up, &v)) < 1e-05f) {
        lbvector_GetNonParallel(&r->gravity_up, &v);
    }
    JObj_SetOrientationMtx(jobj, &v, &r->gravity_up, &r->center, 1.0f);
    d->timer--;
}

void fn_vcFinishEffect_OnCreate(EfObj* ep) {
    ((EfUser*)ep->u.gobj->user_data)->timer = 300;
    HSD_GObj_SetupProc(ep->u.gobj, (HSD_GObjEvent)fn_vcFinishEffect_Think, 11);
}

void fn_vcStartFinishEffect(VcWork* p) {
    if (p->view_ef_group == -1 && p->rider_gobj != NULL) {
        p->view_ef_group = efAllocGroupWithLink();
        efSetGroupOnlyCObj(p->view_ef_group, RiderGObj_GetCObj(p->rider_gobj));
    }
    efRequest(p->gobj, 0x5A5B8, p->view_ef_group, 1, fn_vcFinishEffect_OnCreate);
}
