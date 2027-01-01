#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"
#include "game/vcdata.h"
#include "game/vccommonstate.h"

void vcBoard_Enter(VcWork* p, s32 a, f32 ready_delay) {
    Machine_ActionStateChange(p, 0, a, 0, ready_delay, 1.0f);
    p->mv.board.ready_delay = ready_delay;
    p->no_hit_coll = 1;
    p->no_trail |= 1;
    p->no_arrow = 1;
    vcSetAirborne(p);
    if (a != 3) {
        vcPlaySFX(p, vcSoundKind[p->kind][(p->machine_kind)].engine_start, 1.0f);
        vcPlaySFX(p, vcSoundKind[p->kind][(p->machine_kind)].surface_start, 1.0f);
    }
}

void vcBoard_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcReady_Enter(p, p->mv.board.ready_delay);
    }
}

void vcBoard_Input(struct VcWork* p)
{
}

void vcBoard_Phys(struct VcWork* p)
{
}

void vcBoard_Coll(struct VcWork* p)
{
}
