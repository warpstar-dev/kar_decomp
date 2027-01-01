#include "types.h"
#include "game/greventgenerator.h"
#include "game/gryakulib.h"
#include "game/gryakurecoveryzone.h"

void grEventRestorationArea_Start(struct EvState* gep)
{
    GrEventRestorationAreasParam* src;
    s32 base;
    s32 n;
    s32 i;
    u32 bits;

    src = CityEvent_GetCurrentParam(gep);
    base = CityEvent_GetCurrentEventposStart(gep);
    n = CityEvent_GetCurrentEventposCount(gep);
    bits = gryakulib_RandomChooseKOfNMask(n, src->pick_num);
    for (i = 0; i < n; i++) {
        if (bits & 1) {
            gryakurecoveryzone_CreateEventRecoveryzoneYaku(gep, src->data_kind, base + i, src->scales[i]);
        }
        bits >>= 1;
    }
    CityEvent_EnterFinishState(gep);
}
