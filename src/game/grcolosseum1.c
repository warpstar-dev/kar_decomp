#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/stage.h"
#include "game/grglobal.h"
#include "game/granim.h"
#include "game/gryakubreakhouse.h"

void grColosseum1_Init(HSD_GObj* gobj);
void grColosseum1_CreateYaku(HSD_GObj* gobj);

GrStageFuncs grColosseum1_StageFuncs = { grColosseum1_Init, grColosseum1_CreateYaku, NULL };

static inline void hideJoints(GrGlobal* u, GrColosseum1IndiviParam* d) {
    s32 i;

    switch (stGetCurrentStageKind()) {
    case 0x13:
        for (i = 0; i < d->death1_parts.num; i++) {
            grHidePart(u, d->death1_parts.ids[i]);
        }
        break;
    case 0x21:
        for (i = 0; i < d->dedede1_parts.num; i++) {
            grHidePart(u, d->dedede1_parts.ids[i]);
        }
        break;
    default:
        __assert("grcolosseum1.c", 0x43, "0");
        break;
    }
}

void grColosseum1_Init(HSD_GObj* gobj) {
    GrGlobal* u = gobj->user_data;
    hideJoints(u, (GrColosseum1IndiviParam*)u->data->indiviParam);
}

void grColosseum1_CreateYaku(HSD_GObj* gobj) {
    if (stGetCurrentStageKind() == 0x13) {
        fn_grYakuBreakHouse_CreateColosseum(gobj, 0);
        fn_grYakuBreakHouse_CreateColosseum(gobj, 1);
    }
}
