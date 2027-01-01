#include "types.h"
#include "game/ent.h"
#include "game/pltrick.h"
#include "game/machine.h"
#include "game/rider.h"
#include "game/lbdvd.h"

void PreloadEntry_SetRiderKind(Ent* p, s32 i, s32 rider_kind) {
    p[i].rider_kind = rider_kind;
}

void PreloadEntry_SetVcKind(Ent* p, s32 i, s32 v) {
    ((s32*)&p[i])[1] = v;
}

void PreloadEntry_SetMachineKind(Ent* p, s32 i, s32 v) {
    ((u8*)&p[i])[8] = v;
}

void PreloadEntry_SetWalkMotion(Ent* p, s32 i, s32 walk_motion) {
    p[i].walk_motion = walk_motion;
}

void PreloadEntry_InitAll(Ent* p) {
    int i;
    for (i = 0; i < 5; i++) {
        p[i].rider_kind = -1;
        p[i].vc_kind = -1;
        p[i].machine_kind = 0x13;
        p[i].walk_motion = 0;
        p[i].demo_motion = 0;
    }
}

EntSet var_preloadEntries;

void Preload_ClearEntries(void) {
    Ent* p = var_preloadEntries.e; PreloadEntry_InitAll(p);
}

void Preload_LoadEntries(void) {
    Ent* p;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (var_preloadEntries.e[i].rider_kind != -1) {
            rdPreloadKindData(var_preloadEntries.e[i].rider_kind, var_preloadEntries.e[i].demo_motion, var_preloadEntries.e[i].walk_motion);
        }
        if (var_preloadEntries.e[i].vc_kind != -1) {
            vcPreloadMachineFiles(var_preloadEntries.e[i].vc_kind, var_preloadEntries.e[i].machine_kind);
        }
    }
}

static inline s32 entDiff(Ent* a, Ent* b) {
    if (a->rider_kind != b->rider_kind) {
        return 1;
    }
    if (a->vc_kind != b->vc_kind) {
        return 1;
    }
    if (a->machine_kind != b->machine_kind) {
        return 1;
    }
    if (a->walk_motion != b->walk_motion) {
        return 1;
    }
    if (a->demo_motion != b->demo_motion) {
        return 1;
    }
    return 0;
}

static inline s32 setDiff(EntSet* a, EntSet* b) {
    Ent* pb = b->e; Ent* pa = a->e;
    int i;
    for (i = 0; i < 5; i++) {
        if (entDiff(pa, pb)) {
            return 1;
        }
        pa++; pb++;
    }
    return 0;
}

void Preload_CommitEntries(EntSet* src) {
    EntSet* g = &var_preloadEntries; if (setDiff(g, src)) {
        var_preloadEntries = *src;
        lbDvd_InvalidatePreload();
    }
}
