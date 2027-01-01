#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/efrequest.h"
#include "game/vcdata.h"
#include "game/machine.h"
#include "game/vcwork.h"
#include "game/lbvector.h"

void vcTakeoff(VcWork* p, s32 arg) {
    Vec3 v;
    f32 tmp;
    f32 sp;
    f32 s;
    s32 n;
    if (arg != 0 && !p->no_takeoff) {
        sp = vcGetGroundSpeedRatio(p);
        sp = sp * p->param.takeoff_speed_gain + p->param.takeoff_speed;
        lbvector_SlerpUnclamped(&p->forward, &p->base_forward,
                    p->pitch < 0.0f ? p->param.var_takeoff_align_down : p->param.var_takeoff_align_up, &v);
        p->takeoff_frames = stc_vcDataKind[p->kind]->param->takeoff_frames;
        if (p->takeoff_frames == 0) {
            p->takeoff_frames = 1;
        }
        s = sp / (f32)p->takeoff_frames;
        p->takeoff_accel.x = v.x * s;
        p->takeoff_accel.y = v.y * s;
        p->takeoff_accel.z = v.z * s;
        p->vel.x = p->vel.x + p->takeoff_accel.x;
        p->vel.y = p->vel.y + p->takeoff_accel.y;
        p->vel.z = p->vel.z + p->takeoff_accel.z;
    }
    vcSetAirborne(p);
    p->wall_stuck_timer = stc_vcCommonParam->wall_stuck_frames;
    tmp = p->param.ef_scale;
    efRequest(p->gobj, EfKind_P_1_KirbyFootSmoke, p->ef_group[0], 0xD0, p->joints[0].jobj, &tmp);
    n = PSVECMag(&p->vel) / stc_vcCommonParam->takeoff_rumble_speed_per_frame;
    if (n > stc_vcCommonParam->takeoff_rumble_frames_max) {
        n = stc_vcCommonParam->takeoff_rumble_frames_max;
    }
    vcStartRumble(p, 0, n);
    vcApplyStateColAnim(p, 0x17, 0);
}
