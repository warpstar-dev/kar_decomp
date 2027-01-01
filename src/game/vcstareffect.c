#include "types.h"
#include "game/efrequest.h"
#include "dolphin/mtxtypes.h"
#include "game/vcwork.h"
#include "game/vcdata.h"
#include "game/lbairride.h"
#include "game/machine.h"
#include "game/grlib.h"

void vcStarUpdateDriftEffect(VcWork* p) {
    Vec3 b;
    Vec3 a;
    if (!p->star.no_charge_skid_effect && p->charging) {
        p->skid_ef_accum = p->skid_ef_accum + p->skid_level;
        if (p->skid_ef_accum >= stc_vcCommonParam->skid_ef_step) {
            a.x = a.y = 0.0f;
            a.z = p->attr->star.skid_ef_z;
            JObj_GetWorldPosition(p->joints[stc_vcDataKind[p->kind]->param->center_joint].jobj, &a, &b);
            efRequest(0, EfKind_P_2_DriftEffect, 0, 100, &b);
            p->skid_ef_accum = 0.0f;
        }
    }
}

void vcStarAddRailEffect(VcWork* p) {
    Vec3 a;
    Vec3 c;
    Vec3 b;
    s32 x = grGetRailGroundType(p->mv.rail.rail_id, p->mv.rail.param);
    if (grGetMaterialEffectColumn(x) == 0x15) {
        grGetRailPoint(p->mv.rail.rail_id, p->mv.rail.param, &a, &b, &c);
        vcAddSurfaceEffectDist(p, x, &c, 1.0f);
    }
}

