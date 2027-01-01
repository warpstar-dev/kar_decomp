#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"

void vcWheelUpdateSkidBump(VcWork* p) {
    if (p->wheel.skid_level) {
        p->bump_height += p->attr->wheel.bump_heights[p->wheel.bump_step];
        vcSetBumpOffset(p, p->bump_height, &p->base_up);
        p->wheel.bump_step++;
        if (p->wheel.bump_step >= 6) {
            p->wheel.bump_step = 0;
        }
    }
}
