#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/sfxid.h"
#include "game/vcdata.h"
#include "game/grlib.h"
#include "game/cpdata.h"

s32 vcCheckLanding(VcWork* p) {
    if (p->floor_contact) {
        if (vcIsLandableSlope(p, p->param.land_slope_scale) != 0) {
            vcLand(p);
            return 1;
        }
    }
    return 0;
}

void vcLand(VcWork* p) {
    s32 t;
    vcResetProbe(p);
    vcAlignToGroundNormal(p);
    if (p->rider_gobj != NULL && p->air_frames >= stc_vcCommonParam->perfect_landing_air_frames) {
        p->perfect_landing = 1;
        t = grGetMaterialEffectColumn(p->ground_material);
        vcRequestLandingEffect(p, t);
        vcPlayGroundLandingSFX(p, p->ground_material);
        vcPlaySFXOnTrack(p, p->landing_track, SFX_tyak_nice, 1.0f);
        cpCheerPerfectLanding(vcGetRiderPly(p));
    }
}
