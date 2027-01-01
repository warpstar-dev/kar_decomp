#include "types.h"
#include "game/greventgenerator.h"
#include "game/itmap.h"

void grEventSameItems_Start(void)
{
    itBeginSameItemsEvent();
    CityEvent_ModifyItemFallDesc(7);
}

void grEventSameItems_Active(struct EvState* gep)
{
    u32 end;

    end = CityEvent_GetCurrentKeyFrame(gep);
    if (CityEvent_GetStateElapsedFrames(gep) >= end) {
        itEndSameItemsEvent();
        CityEvent_ResetItemFallDesc(7);
        CityEvent_EnterFinishState(gep);
    }
}
