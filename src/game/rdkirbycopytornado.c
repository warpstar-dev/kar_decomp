#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/rdstate.h"

void rdKirbyCopyTornado_Init(RdWork* p) {
    p->kv.kirby.cb_ability_tick = rdKirbyCopyTornado_Tick;
    p->ability_on_interrupt = rdKirbyCopyTornado_OnInterrupt;
    p->ability_on_damage = rdKirbyCopyTornado_OnDamage;
    p->ability.tornado.charge_spin = 0;
}

void rdKirbyCopyTornado_Tick(RdWork* p) {
    Rider_TickCopyTimer(p);
    if (p->kv.kirby.copy_timer == 0 && MachineGObj_IsTornadoQuickSpin(p->machine_gobj) == 0) {
        rdKirbyCopyTornado_Remove(p);
        rdKirbySitDown_Enter(p);
    }
}

void rdKirbyCopyTornado_Remove(RdWork* p) {
    rdKirbyCopyTornado_RemoveHat();
    rdKirbyCopy_Remove(p);
}

void rdKirbyCopyTornado_OnDamage(RdWork* p, struct HitDamage* damage) {
}

void rdKirbyCopyTornado_OnInterrupt(RdWork* p) {
    rdKirbyCopyTornado_RemoveHat();
    rdKirbyCopy_Remove(p);
}

s32 rdKirbyTornadoSpinStart_CheckEnterByInput(RdWork* p) {
    s32 dir;
    if (p->copy_kind == COPYKIND_TORNADO && Rider_CheckQuickSpinInput(p, &dir) != 0) {
        rdKirbyTornadoSpinStart_Enter(p, dir);
        return 1;
    }
    return 0;
}

s32 rdKirbyTornadoSpinStart_CheckEnter(RdWork* p) {
    s32 dir;
    if (p->copy_kind == COPYKIND_TORNADO && !(p->button & 0x100) && RiderGObj_GetMachineCharge(p->gobj) >= 1.0f) {
        if (p->nml_stickX < 0.0f) {
            dir = -1;
        } else {
            dir = 1;
        }
        p->ability.tornado.charge_spin = 1;
        rdKirbyTornadoSpinStart_Enter(p, dir);
        return 1;
    }
    return 0;
}

/* the tornado spin motions [spin_right (+4 with charge_spin)][Start / Spin / End]: rdKirbyTornadoSpin_GetMotion for
 * rdKirbyTornadoSpinStart / rdKirbyTornadoSpin / rdKirbyTornadoSpinEnd_Enter (rows 2 / 3, the air spin, are not read here) */
s32 rdKirbyTornadoSpin_MotionTable[6][3] = {
    {RDKIRBYMOTION_TORNADOSPINLSTART, RDKIRBYMOTION_TORNADOSPINL, RDKIRBYMOTION_TORNADOSPINLEND},
    {RDKIRBYMOTION_TORNADOSPINRSTART, RDKIRBYMOTION_TORNADOSPINR, RDKIRBYMOTION_TORNADOSPINREND},
    {RDKIRBYMOTION_TORNADOAIRSPINLSTART, RDKIRBYMOTION_TORNADOAIRSPINL, RDKIRBYMOTION_TORNADOAIRSPINLEND},
    {RDKIRBYMOTION_TORNADOAIRSPINRSTART, RDKIRBYMOTION_TORNADOAIRSPINR, RDKIRBYMOTION_TORNADOAIRSPINREND},
    {RDKIRBYMOTION_TORNADOCHARGESPINLSTART, RDKIRBYMOTION_TORNADOCHARGESPINL, RDKIRBYMOTION_TORNADOCHARGESPINLEND},
    {RDKIRBYMOTION_TORNADOCHARGESPINRSTART, RDKIRBYMOTION_TORNADOCHARGESPINR, RDKIRBYMOTION_TORNADOCHARGESPINREND},
};
s32 rdKirbyTornadoSpin_GetMotion(RdWork* p, s32 a, s32 b) {
    s32 o = 0;
    if (p->ability.tornado.charge_spin) {
        o = 4;
    }
    return rdKirbyTornadoSpin_MotionTable[a + o][b];
}

s32 rdKirbyTornadoSpin_CheckEnter(RdWork* p) {
    if (MachineGObj_ConsumeTornadoQuickSpinStart(p->machine_gobj) != 0) {
        rdKirbyTornadoSpin_Enter(p, 0.0f);
        return 1;
    }
    return 0;
}

s32 rdKirbyTornadoSpin_CheckResume(RdWork* p) {
    if (p->copy_kind == COPYKIND_TORNADO && MachineGObj_IsTornadoQuickSpin(p->machine_gobj) != 0) {
        if (MachineGObj_GetQuickSpinDir(p->machine_gobj) > 0) {
            p->ability.tornado.spin_right = 1;
        } else {
            p->ability.tornado.spin_right = 0;
        }
        rdKirbyTornadoSpin_Enter(p, MachineGObj_GetQuickSpinFrame(p->machine_gobj));
        return 1;
    }
    return 0;
}
