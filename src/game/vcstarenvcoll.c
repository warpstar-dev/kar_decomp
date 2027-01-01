#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "dolphin/mtxtypes.h"
#include "game/mpcoll.h"
#include "dolphin/mtx.h"
#include "game/grcoll.h"
#include "game/grlib.h"
#include "game/mplib.h"
#include "game/vecinline.h"

void vcStarGroundEnvColl(VcWork* p) {
    vcGroundEnvColl(p);
}

void vcStarPushEnvColl(VcWork* p) {
    vcGroundEnvColl(p);
    if (p->ground_contact) {
        p->lift_accum = 0.0f;
    }
}

s32 vcStarCheckCeiling(VcWork* p) {
    if (vcBounceOffCeiling(p)) {
        p->star.ceiling_hit = 1;
        return 1;
    }
    return 0;
}

void vcStarAirEnvColl(VcWork* p) {
    vcAirEnvColl(p);
}

void vcStarRailEnvColl(VcWork* p) {
    vcRailEnvColl(p);
    if (!p->lift_accum) {
        vcSetRailGroundContact(p);
        p->floor_contact = 1;
    } else {
        vcClearGroundContact(p);
    }
}

s32 vcStarAdjustRideHeight(VcWork* p, s32 a, s32 b, f32 x, f32 y) {
    Vec3 v;
    Vec3 pos;
    Vec3 t;
    Vec3 c0;
    Vec3 c1;
    Vec3 diff;
    s32 ret;
    f32 f;
    f32 r;
    f32 r2;
    f32 m;
    f32 k;
    Vec3 d;
    Vec3 e;
    s32 flag;
    MpColl* map;

    if (!p->no_takeoff) {
        ret = vcProbeRideHeight(p, &pos, &f, &v);
        if (a == 0 && ret != 0) {
            if (f > x) {
                k = x;
            } else {
                k = f * (f / x);
            }
            d.x = v.x * k;
            d.y = v.y * k;
            d.z = v.z * k;
            if (b != 0) {
                p->vel.x = p->vel.x + d.x;
                p->vel.y = p->vel.y + d.y;
                p->vel.z = p->vel.z + d.z;
            }
            p->pos.x = p->pos.x + d.x;
            p->pos.y = p->pos.y + d.y;
            p->pos.z = p->pos.z + d.z;
            return 1;
        }
        if (y) {
            map = p->env_sphere2;
            r = mpCollGetRadius(map);
            pos.x = p->up.x * r + pos.x;
            pos.y = p->up.y * r + pos.y;
            pos.z = p->up.z * r + pos.z;
            r2 = -p->attr->star.probe_dist;
            t.x = p->up.x * r2 + pos.x;
            t.y = p->up.y * r2 + pos.y;
            t.z = p->up.z * r2 + pos.z;
            if (grIsFaceIdInvalid(grCastSphereGround(&pos, &t, &c0, &c1, r)) != 0) {
                return 0;
            }
            diff.x = pos.x - c1.x;
            diff.y = pos.y - c1.y;
            diff.z = pos.z - c1.z;
            m = PSVECMag(&diff);
            if (!p->lift_accum) {
                if (m < y) {
                    k = -m;
                    flag = 1;
                } else {
                    k = -y;
                    flag = 0;
                }
            } else if (m > 0.0f) {
                if (m > y) {
                    k = -y;
                } else {
                    k = -(m * (m / y));
                }
                flag = 0;
            } else {
                return 0;
            }
            vecScale(&e, (Vec3*)(&p->up), k);
            if (b != 0) {
                p->vel.x = p->vel.x + e.x;
                p->vel.y = p->vel.y + e.y;
                p->vel.z = p->vel.z + e.z;
            }
            if (flag) {
                vecScale(&e, (Vec3*)(&p->up), k - 0.05f);
            }
            p->pos.x = p->pos.x + e.x;
            p->pos.y = p->pos.y + e.y;
            p->pos.z = p->pos.z + e.z;
        }
    }
    return 0;
}

void vcStarKeepRideHeight(VcWork* p) {
    vcStarAdjustRideHeight(p, 0, 1, p->attr->star.push_out_step, p->attr->star.snap_down_step);
}

void vcStarSnapDownRideHeight(VcWork* p) {
    vcStarAdjustRideHeight(p, 1, 1, 0.0f, p->attr->star.snap_down_step);
}

void vcStarSettleRideHeight(VcWork* p) {
    vcStarAdjustRideHeight(p, 0, 0, p->attr->star.push_out_step, p->attr->star.snap_down_step);
}
