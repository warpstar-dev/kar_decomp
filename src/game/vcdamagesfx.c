#include "types.h"
#include "game/vcwork.h"
#include "game/hitcoll.h"
#include "game/clobject.h"
#include "game/machine.h"

void vcRequestDamageSFX(VcWork* p, s32 damaged, HitCapsule* src, f32 amount) {
    clobject_RequestDamageSFX(p->track, p->emitter, damaged, src, rdHitMySfxTable, rdMHitMySfxTable, amount);
}
