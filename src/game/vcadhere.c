#include "types.h"
#include "game/sfxid.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/random.h"
#include "game/vcwork.h"
#include "dolphin/mtx.h"
#include "game/gmglobal.h"
#include "game/plclearcheckerlib.h"
#include "game/machine.h"
#include "game/grcoll.h"
#include "game/vcdata.h"
#include "msl/math.h"
#include "game/efrequest.h"
#include "game/plclearchecker.h"
#include "game/cpdata.h"
#include "game/grlib.h"

static inline s32 isStuck(VcWork* p, s32 id) {
    Vec3 dir;
    Vec3 vel;
    f32 dot;

    if (p->wall_stuck_timer == 0 && gmIsInCity() && Machine_GetRiderKind(p) == 0 &&
        p->machine_kind != 8 && p->machine_kind != 4 && p->machine_kind != 0x11 &&
        fn_vcIsAirWallFace(p, id) == 0 && fn_vcIsNoStuckFace(p, id) == 0 &&
        PSVECMag(&p->pos_delta) > 0.00001f) {
        grGetFaceNormal(id, &dir);
        dir.x *= (-1.0f);
        dir.y *= (-1.0f);
        dir.z *= (-1.0f);
        lbvector_NormalizeWithAxisFallback(&dir, &dir);
        lbvector_NormalizeWithAxisFallback(&p->pos_delta, &vel);
        dot = vel.x * dir.x + vel.y * dir.y + vel.z * dir.z;
        if (dot > (f32)cos(0.017453292f * stc_vcCommonParam->wall_stuck_angle) &&
            dot * PSVECMag(&p->pos_delta) > stc_vcCommonParam->wall_stuck_speed &&
            HSD_Randi(stc_vcCommonParam->wall_stuck_chance) == 0) {
            return 1;
        }
    }
    return 0;
}

s32 vcCheckWallStuck(VcWork* p) {
    s32 result = 0;
    s32 id;
    Vec3 pos;

    if (p->wall_stuck_timer != 0) {
        p->wall_stuck_timer--;
    }
    if (vcGetWallContactNum(p) != 0) {
        id = vcGetWallContactFaceId(p);
        if (vcIsAdhereFace(p, id) != 0) {
            result = 1;
        } else {
            result = isStuck(p, id);
        }
        if (result == 1) {
            vcGetWallContactPos(p, &pos);
            vcStartAdhere(p, id, &pos);
            if (p->rider_gobj != NULL) {
                plSetGotWallStuck(vcGetRiderPly(p));
            }
        }
    }
    return result;
}

s32 vcCheckAdhere(VcWork* p) {
    if (p->ground_contact) {
        if (vcIsAdhereFace(p, p->cur_ground_tri) != 0) {
            vcStartAdhere(p, p->cur_ground_tri, &p->ground_pos);
            return 1;
        }
    }
    return 0;
}

void vcStartAdhere(VcWork* p, s32 adhere_face, Vec3* b) {
    s32 snd;
    s32 k;
    s32 r;
    s8 mode;
    VcKindFuncs* f;

    p->adhere_face = adhere_face;
    snd = SFX_star_stick;
    if (gmIsInStadium()) {
        mode = gmGetCurrentStadiumKind();
        k = vcGetRiderPly(p);
        if (k != 5) {
            switch (mode) {
            case 4:
                plSetAirGliderDist(k, grGetAirGliderDistance(b));
                break;
            case 5:
                r = grGetFacePoint(adhere_face, b);
                snd = r;
                plSetPointStrikeScore(k, snd);
                if (snd != 0) {
                    snd = SFX_std_ps_get;
                    if (r == 100) {
                        cpCheerPointStrikeMax(k);
                    } else {
                        cpCheerPointStrikeGet(k);
                    }
                } else {
                    snd = SFX_std_ps_fail;
                    cpCheerPointStrikeFail(k);
                }
                break;
            case 6:
                fn_plSetHighJumpScore(k, fn_grGetHighJumpScore(adhere_face));
                break;
            }
        }
        grCallAdhereUpdateFunc(adhere_face, (s32)b);
    }
    vcPlaySFX(p, snd, 1.0f);
    f = vcKindDescTable[p->kind];
    if (f->adhere_enter != NULL) {
        f->adhere_enter(p);
    }
    p->adhered = 1;
    vcClearAllVel(p);
    vcResetCharge(p);
    vcSetHurtState(p, 2);
    p->no_bump_push = 1;
    p->no_trail |= 1;
    vcSetGrounded(p);
    efRequest(p->gobj, EfKind_P_stadium_TargetBreakAll, p->ef_group[0], 0xCD,
                p->joints[stc_vcDataKind[p->kind]->param->center_joint].jobj);
    k = vcGetRiderPly(p);
    efRequest(p->gobj, EfKind_QuakeL, p->ef_group[0], 0x1FA, k, 0, &p->pos);
}
