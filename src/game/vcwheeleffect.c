#include "types.h"
#include "game/efrequest.h"
#include "game/vcdata.h"
#include "game/vcwork.h"
#include "game/machine.h"

void vcWheelUpdateGroundSurfaceEffect(VcWork* p) {
    vcUpdateGroundSurfaceEffectScaled(p, p->attr->wheel.surface_ef_dist_scale);
}

void vcWheelUpdateDashEffect(VcWork* p) {
    if (p->boost_applied || p->dash_applied) {
        if (p->wheel.dash_effect == 0) {
            p->wheel.dash_effect = efRequest(p->gobj, EfKind_Wheeldash, p->ef_group[0], 0xC8, p->joints[1].jobj);
        }
    } else if (p->wheel.dash_effect != 0) {
        efDestroyByKey(p->wheel.dash_effect);
        p->wheel.dash_effect = 0;
    }
}

void vcWheelUpdateDriftEffect(VcWork* p) {
    p->skid_ef_accum += p->skid_level;
    if (p->skid_ef_accum >= stc_vcCommonParam->skid_ef_step) {
        efRequest(0, EfKind_P_2_DriftEffectWheel, 0, 0x64, &p->pos);
        p->skid_ef_accum = 0.0f;
    }
}

void vcWheelUpdateSkidEffect(VcWork* p) {
    p->wheel.skid_ef_accum += p->wheel.skid_level;
    if (p->wheel.skid_ef_accum >= p->attr->wheel.skid_ef_interval) {
        efRequest(0, EfKind_P_2_WheelSpinSmoke, p->ef_group[0], 0xCC, p->joints[0].jobj);
        p->wheel.skid_ef_accum = 0.0f;
    }
}
