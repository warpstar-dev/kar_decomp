#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/granim.h"
#include "game/gryakubreakfan.h"
#include "game/gryakucannon.h"
#include "game/gryakucatchzone.h"
#include "game/gryakulasergate.h"
#include "game/gryakuanimfloor.h"

#define GrMachine2_FgmCounterNum 10

void grMachine2_Init(HSD_GObj* gobj);
void grMachine2_CreateYaku(HSD_GObj* gobj);
void grMachine2_Update(HSD_GObj* gobj);

GrStageFuncs grMachine2_StageFuncs = { grMachine2_Init, grMachine2_CreateYaku, grMachine2_Update };

void grMachine2_Init(HSD_GObj* gobj) {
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
        __assert("grmachine2.c", 0x2B, "indiviParam && indiviParam->loopAnimAll");
    }
    granim_StartLoopAnims(u, indiviParam->loopAnimAll);
    if (indiviParam->indiviFgmAll->indiviFgmNum > GrMachine2_FgmCounterNum) {
        __assert("grmachine2.c", 0x31, "indiviParam->indiviFgmAll->indiviFgmNum <= GrMachine2_FgmCounterNum");
    }
    for (i = 0; i < indiviParam->indiviFgmAll->indiviFgmNum; i++) {
        u->indivi_fgm_frame[i] = indiviParam->indiviFgmAll->params[i].first_wait;
    }
}

void grMachine2_CreateYaku(HSD_GObj* gobj) {
    grYakuCatchZone_Create(gobj, 0);
    grYakuCannon_Create(gobj, 1);
    grYakuSwingFloor_Create(gobj, 2);
    grYakuSwingFloor_Create(gobj, 3);
    grYakuSwingFloor_Create(gobj, 4);
    grYakuTimedGate_Create(gobj, 5);
    grYakuTimedGate_Create(gobj, 6);
    grYakuTimedGate_Create(gobj, 7);
    grYakuTimedGate_Create(gobj, 8);
    grYakuTimedGate_Create(gobj, 9);
    grYakuBreakFan_Create(gobj, 10);
    grYakuBreakFan_Create(gobj, 11);
    grYakuBreakFan_Create(gobj, 12);
    grYakuBreakFan_Create(gobj, 13);
    grYakuBreakFan_Create(gobj, 14);
    grYakuBreakFan_Create(gobj, 15);
    grYakuBreakFan_Create(gobj, 16);
    grYakuBreakFan_Create(gobj, 17);
    grYakuBreakFan_Create(gobj, 18);
    grYakuBreakFan_Create(gobj, 19);
    grYakuBreakFan_Create(gobj, 20);
    grYakuBreakFan_Create(gobj, 21);
    grYakuBreakFan_Create(gobj, 22);
    grYakuBreakFan_Create(gobj, 23);
    grYakuBreakFan_Create(gobj, 24);
    grYakuBreakFan_Create(gobj, 25);
    grYakuBreakFan_Create(gobj, 26);
    grYakuBreakFan_Create(gobj, 27);
}

void grMachine2_Update(HSD_GObj* gobj) {
    GrGlobal* u = gobj->user_data;
    GrData8* d = u->data->indiviParam;
    graudio_ConfigureIndividualFgmEmitters(u, d->indiviFgmAll);
    graudio_UpdateIndividualFgmTimers(u, d->indiviFgmAll, u->indivi_fgm_frame, 10);
}
