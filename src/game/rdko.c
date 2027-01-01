#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/gmglobal.h"

void Rider_UpdateKoTimer(RdWork* p) {
    if (p->ko && gmIsDestructionDerby() != 0) {
        if (p->mv.co.ko_timer < 0) {
            p->ko_no_hit_coll = 1;
        } else {
            p->mv.co.ko_timer -= 1;
        }
    }
}
