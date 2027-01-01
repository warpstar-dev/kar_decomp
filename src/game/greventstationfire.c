#include "types.h"
#include "game/greventgenerator.h"
#include "game/gryaku.h"

void grEventStationFire_Start(struct EvState* gep)
{
    GrEventStationFireParam* src = CityEvent_GetCurrentParam(gep);
    grStationFire_StartAll(src->data_kind, CityEvent_GetCurrentEventposStart(gep), CityEvent_GetCurrentEventposCount(gep));
}

void grEventStationFire_Active(struct EvState* gep)
{
    u32 end;

    end = CityEvent_GetCurrentKeyFrame(gep);
    if (CityEvent_GetStateElapsedFrames(gep) >= end) {
        grStationFire_EndAll();
        CityEvent_EnterFinishState(gep);
    }
}
