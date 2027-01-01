#include "types.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/plstats.h"
#include "game/gmglobal.h"
#include "game/vcwork.h"

void vcAddStat(f32* stats, s32 idx, s32 amount) {
    Stat_AddClamped(stats, idx, amount);
}

void vcAddAllStats(f32* stats, s32 amount) {
    Stat_AddClampedAll(stats, amount);
}

void vcCopyClampedStats(PlBlk24* out, PlBlk24* in) {
    Stat_CopyClampedAll(out, in);
}

void vcDropPatches(VcWork* p, HitDamage* damage, f32* stats, s32 n) {
    Vec3 v;
    Vec3 m;
    if (gmIsInCity() && p->rider_gobj != NULL) {
        fn_vcCalcItemDropDir(damage, &p->forward, &v);
        RiderGObj_GetCenter(p->rider_gobj, &m);
        RiderGObj_DropPatchesByDamage(p->rider_gobj, &m, &v, stats, n);
    }
}

void fn_vcCalcItemDropDir(struct HitDamage* damage, struct Vec3* a, struct Vec3* out) {
    rdCalcItemDropDir(damage, a, out);
}
