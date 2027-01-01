#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/granim.h"
#include "game/gryakuanimfloor.h"
#include "game/gryakucatchzone.h"
#include "game/gryaku.h"
#include "game/grcommon.h"
#include "game/gryakuwhispywoods.h"
#include "game/grheat2.h"

#define GrHeat2_FgmCounterNum 10

void grHeat2_Init(HSD_GObj* gobj);
void grHeat2_CreateYaku(HSD_GObj* gobj);
void grHeat2_Update(HSD_GObj* gobj);

GrStageFuncs grHeat2_StageFuncs = { grHeat2_Init, grHeat2_CreateYaku, grHeat2_Update };

void grHeat2_Init(HSD_GObj* gobj) {
    GrGlobal* u;
    GrData8* indiviParam;
    s32 ok;
    s32 i;
    u = gobj->user_data;
    indiviParam = u->data->indiviParam;
    ok = 0;
    if (indiviParam != NULL && indiviParam->loopAnimAll != NULL) {
        ok = 1;
    }
    if (!ok) {
        __assert("grheat2.c", 0x2A, "indiviParam && indiviParam->loopAnimAll");
    }
    granim_StartLoopAnims(u, indiviParam->loopAnimAll);
    if (indiviParam->indiviFgmAll->indiviFgmNum > GrHeat2_FgmCounterNum) {
        __assert("grheat2.c", 0x30, "indiviParam->indiviFgmAll->indiviFgmNum <= GrHeat2_FgmCounterNum");
    }
    for (i = 0; i < indiviParam->indiviFgmAll->indiviFgmNum; i++) {
        u->indivi_fgm_frame[i] = indiviParam->indiviFgmAll->params[i].first_wait;
    }
}

void grHeat2_CreateYaku(HSD_GObj* gobj) {
    grYakuContactZone_Create(gobj, 0);
    grYakuAnimFloor_Create(gobj, 1);
    grYakuTimedMotion_Create(gobj, 2);
    grYakuTimedMotion_Create(gobj, 3);
    grYakuTimedMotion_Create(gobj, 4);
}

void grHeat2_Update(HSD_GObj* gobj) {
    GrGlobal* u = gobj->user_data;
    GrData8* d = u->data->indiviParam;
    graudio_ConfigureIndividualFgmEmitters(u, d->indiviFgmAll);
    graudio_UpdateIndividualFgmTimers(u, d->indiviFgmAll, u->indivi_fgm_frame, 10);
}

u8* grHeat2_GetLiftBits(void) {
    return grBuildBitCounter(grGlobalP, grGlobalP->data->indiviParam->var_bitCounterIdAll, 0);
}

u8* grHeat2_GetRailBits(void) {
    return grBuildRailBitCounter(grGlobalP, grGlobalP->data->indiviParam->var_bitCounterIdAll, 1);
}
