#include "types.h"
#include "game/greventgenerator.h"

void grEventDenseFog_Start(void) {
}

void grEventDenseFog_Active(struct EvState* gep)
{
    u32 end;

    end = CityEvent_GetCurrentKeyFrame(gep);
    if (CityEvent_GetStateElapsedFrames(gep) >= end) {
        CityEvent_EnterFinishState(gep);
    }
}

void grEventDenseFog_Update(void) {
}

void grEventDenseFog_End(void) {
}
