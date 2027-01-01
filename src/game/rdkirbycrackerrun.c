#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/lbaudio.h"
#include "game/rdstate.h"
#include "game/efrequest.h"
#include "game/lbairride.h"
#include "game/lbvector.h"
#include "game/machine.h"

void rdKirbyCracker_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyCracker_OnInterrupt(p);
}

void rdKirbyCracker_OnInterrupt(RdWork* p) {
    rdKirbyCracker_RemoveModel(p);
    Rider_ClearPowerup(p);
    lbaudio_StopTrack(p->act.firecracker.track, 1);
    lbaudio_ReleaseTrack(p->act.firecracker.track);
}

void rdKirbyCrackerRun_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_CRACKERRUN, -1, 0, p->act.firecracker.timer * p->act.firecracker.anim_rate, p->act.firecracker.anim_rate, 0.0f);
    p->trigger_cb = rdKirbyCrackerRun_Trigger;
    p->state_on_interrupt = rdKirbyCracker_OnInterrupt;
    p->state_on_damage = rdKirbyCracker_OnDamage;
}

void rdKirbyCrackerRun_Anim(RdWork* p)
{
}

void rdKirbyCrackerRun_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyCrackerRun_Phys(RdWork* p) {
    rdKirbyRun_Phys(p);
}

void rdKirbyCrackerRun_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyCrackerRun_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

s32 rdKirbyCracker_UpdateFire(RdWork* p) {
    Vec3 pos; Vec3 b; Vec3 c; HSD_JObj* jobj;
    p->act.firecracker.timer += 1.0f;
    if (p->act.firecracker.timer == p->attr.kirby->cracker_fire_frame) {
        jobj = p->model2_joints[3];
        JObj_GetWorldPosition(jobj, &p->attr.kirby->cracker_muzzle, &pos);
        if (p->machine_gobj != NULL) {
            MachineGObj_GetUp(p->machine_gobj, &b);
            c = p->forward;
            lbvector_ProjectOntoPlane(&p->gravity_dir, (Vec3*)&c, (Vec3*)&c);
        } else {
            b = p->up;
            c = p->forward;
        }
        Rider_CreateCracker(p, &pos, &b, &c);
        efRequest(((void*)p->gobj), EfKind_P_1_WpnCrackerFireAll, p->ef_group[1], 0xCD, jobj);
        p->act.firecracker.shots_left = p->act.firecracker.shots_left - 1;
        Rider_PlaySFXOnTrack(p, p->act.firecracker.track, SFX_city_item_hanabi_shot, 1.0f);
    } else if (p->act.firecracker.timer >= p->attr.kirby->cracker_cycle) {
        p->act.firecracker.timer = 0.0f;
        if (p->act.firecracker.shots_left <= 0) {
            lbaudio_StopTrack(p->act.firecracker.track, 1);
            lbaudio_ReleaseTrack(p->act.firecracker.track);
            rdKirbyCracker_RemoveModel(p);
            Rider_ClearPowerup(p);
            rdKirbySitDown_Enter(p);
            return 1;
        }
    }
    return 0;
}

void rdKirbyCrackerRun_Trigger(RdWork* p) {
    if (rdKirbyCracker_UpdateFire(p) == 0 && p->act.firecracker.shots_left != 0) {
        if (rdKirbyCrackerPushStart_CheckEnter(p) != 0) {
            return;
        }
    }
}

void rdKirbyCrackerRun_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}
