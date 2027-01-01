#include "types.h"
#include "game/machine.h"
#include "game/vcdata.h"
#include "game/vcwork.h"

void vcReady_Enter(VcWork* o, s32 push_delay) {
    VcWorkFn f = vcKindDescTable[o->kind]->ready_enter;
    if (f != NULL) {
        f(o);
    }
    o->mv.ready.push_delay = push_delay;
}

static inline s32 canDo(VcWork* p) {
    s32 r = 0;
    if (p->charge_display_value && !p->charge_applied && !p->damaged) {
        r = 1;
    }
    return r;
}

void vcReady_Phys(VcWork* p) {
    if (canDo(p)) {
        if (!p->boosting) {
            if (p->charge_value > stc_vcCommonParam->boost_rumble_charge) {
                vcStartRumble(p, 4, 0);
            }
            p->boosting = 1;
        }
        vcDepleteCharge(p, p->param.charge_deplete_rate);
    }
}

void vcReady_Anim(VcWork* p) {
    if (p->mv.ready.push_delay != 0) {
        p->mv.ready.push_delay = p->mv.ready.push_delay - 1;
    }
}

void vcRaceStart(VcWork* o) {
    VcWorkFn f = vcKindDescTable[o->kind]->race_start;
    if (f != NULL) {
        f(o);
    }
}
