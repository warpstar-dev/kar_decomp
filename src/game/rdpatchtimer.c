#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

void Rider_UpdatePatchTimers(RdWork* p) {
    if (p->plus_patch_timer < 20) {
        (p->plus_patch_timer)++;
    }
    if (p->minus_patch_timer < 20) {
        (p->minus_patch_timer)++;
    }
}
