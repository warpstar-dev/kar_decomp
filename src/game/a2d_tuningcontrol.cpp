#include "types.h"
#include "game/a2d_controlpolicy.h"

TuningControl::TuningControl(Kirby* kirby, u32 level)
    : ControlPolicy(kirby), player(0, kirby), cpu(kirby, level), useCpu(0) {}
