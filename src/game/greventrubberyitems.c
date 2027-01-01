#include "types.h"
#include "game/greventgenerator.h"
#include "game/itdata.h"

void grEventRubberyItems_Start(struct EvState* gep)
{
    GrEventRubberyItemsParam* param = CityEvent_GetCurrentParam(gep);
    GrEventRubberyItemsData* p = param->data;
    itBeginRubberyItemsEvent(p->gravity, p->max_fall_speed, p->bounce_normal_scale, p->bounce_min_speed, p->bounce_dir_share);
    CityEvent_ModifyItemFallDesc(13);
}

void grEventRubberyItems_Active(struct EvState* gep)
{
    u32 end;

    end = CityEvent_GetCurrentKeyFrame(gep);
    if (CityEvent_GetStateElapsedFrames(gep) >= end) {
        itEndRubberyItemsEvent();
        CityEvent_ResetItemFallDesc(13);
        CityEvent_EnterFinishState(gep);
    }
}
