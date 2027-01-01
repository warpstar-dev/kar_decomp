#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"

void vcWheelInitChargeSFX(VcWork* p) {
    vcInitSFXHandle(&p->wheel.charge_sfx);
}

void vcWheelStartChargeSFX(VcWork* p) {
    if (p->wheel.charge_sfx == -1) {
        p->wheel.charge_sfx = vcPlaySFX(p, p->sound.wheel->machine_sfx[p->machine_kind].charge_loop, 1.0f);
    }
}

void vcWheelUpdateChargeSFX(VcWork* p) {
    if (p->charging) {
        vcSetRumbleLoopLevel(p, 0.0f);
        fn_vcUpdateSkidLoop(p, (s32*)(&p->wheel.charge_sfx), &p->sound.wheel->charge_loop, vcWheelStartChargeSFX);
    } else {
        vcStopSFX((s32*)(&p->wheel.charge_sfx));
        vcSetRumbleLoopLevel(p, p->wheel.skid_level + p->skid_level);
    }
}

void vcWheelPlayLandingSFX(VcWork* p) {
    vcPlaySFX(p, p->sound.wheel->machine_sfx[p->machine_kind].landing, 1.0f);
}
