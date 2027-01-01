#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/granim.h"
#include "game/gryakubreakcoral.h"
#include "game/gryakudownforcezone.h"
#include "game/grcommon.h"
#include "game/gryakuwhispywoods.h"
#include "game/grvalley2.h"

#define GrValley2_FgmCounterNum 10

void grValley2_Init(HSD_GObj* gobj);
void grValley2_CreateYaku(HSD_GObj* gobj);
void grValley2_Update(HSD_GObj* gobj);

GrStageFuncs grValley2_StageFuncs = { grValley2_Init, grValley2_CreateYaku, grValley2_Update };

void grValley2_Init(HSD_GObj* gobj) {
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
        __assert("grvalley2.c", 0x29, "indiviParam && indiviParam->loopAnimAll");
    }
    granim_StartLoopAnims(u, indiviParam->loopAnimAll);
    if (indiviParam->indiviFgmAll->indiviFgmNum > GrValley2_FgmCounterNum) {
        __assert("grvalley2.c", 0x2F, "indiviParam->indiviFgmAll->indiviFgmNum <= GrValley2_FgmCounterNum");
    }
    for (i = 0; i < indiviParam->indiviFgmAll->indiviFgmNum; i++) {
        u->indivi_fgm_frame[i] = indiviParam->indiviFgmAll->params[i].first_wait;
    }
}

void grValley2_CreateYaku(HSD_GObj* gobj) {
    grYakuDownForceZone_Create(gobj, 0);
    grYakuDownForceZone_Create(gobj, 1);
    grYakuBreakCoralGate_Create(gobj, 2);
    grYakuBreakCoralGate_Create(gobj, 3);
}

void grValley2_Update(HSD_GObj* gobj) {
    GrGlobal* u = gobj->user_data;
    GrData8* d = u->data->indiviParam;
    graudio_ConfigureIndividualFgmEmitters(u, d->indiviFgmAll);
    graudio_UpdateIndividualFgmTimers(u, d->indiviFgmAll, u->indivi_fgm_frame, 10);
}

u8* grValley2_GetRailBits(void) {
    return grBuildRailBitCounter(grGlobalP, grGlobalP->data->indiviParam->var_bitCounterIdAll, 0);
}
