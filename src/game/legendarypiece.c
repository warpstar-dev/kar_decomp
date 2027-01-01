#include "types.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/gmglobal.h"
#include "game/legendarymachine.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbaudio.h"

HSD_ObjAllocData LegendaryPiece_HitstopAllocData; 

void LegendaryPiece_InitHitstopAlloc(void) {
    if (gmIsDamageEnabled()) {
        HSD_ObjAllocInit(&LegendaryPiece_HitstopAllocData, 0x18, 4);
    }
}

void LegendaryPiece_FreeHitstopState(void* s)
{
    HSD_ObjFree(&LegendaryPiece_HitstopAllocData, s);
}

void LegendaryPiece_CreateHitstop(LegendaryPieceHitstopArg* arg)
{
    HSD_GObj* g;
    LegendaryPieceHitstopState* d;
    if (gmIsLegendaryHitstopActive() != 0) {
        g = gmGetLegendaryHitstopGObj();
    } else {
        g = (void*)GObj_Create(0x21, 0x1F, 0);
        GObj_InitUserData(g, 0x21, LegendaryPiece_FreeHitstopState, HSD_ObjAlloc(&LegendaryPiece_HitstopAllocData));
        HSD_GObj_SetupProc(g, LegendaryPiece_HitstopThink, 1);
    }
    d = g->user_data;
    d->gobj = g;
    d->phase = 0;
    d->timer = d->freeze_frames = arg->freeze_frames;
    d->slow_frames = arg->slow_frames;
    d->slow_period_scale = arg->slow_period_scale;
    gmStepFreezeAndHideUi(0);
    gmSetLegendaryHitstopGObj(g);
}

void LegendaryPiece_DestroyHitstop(LegendaryPieceHitstopState* s)
{
    if (s->phase != 1) {
        gmStepFreezeAndHideUi(2);
    }
    gmSetLegendaryHitstopGObj(0);
    fn_gmRestoreGameTempo();
    HSD_GObjFree(s->gobj);
}

void LegendaryPiece_HitstopThink(HSD_GObj* g) {
    LegendaryPieceHitstopState* d = g->user_data;
    if (d->timer != 0) {
        d->timer--;
    }
    if (d->timer <= 0) {
        if (d->phase == 1) {
            LegendaryPiece_DestroyHitstop(d);
        } else {
            gmStepFreezeAndHideUi(2);
            d->phase = 1;
            d->timer = d->slow_frames;
            PadAlarm_SetReqPeriod((u64)((f32)(s64)(u64)(0.016666668f * (f32)(*(u32*)0x800000F8 >> 2)) * d->slow_period_scale));
        }
    }
}
