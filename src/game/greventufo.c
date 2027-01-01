#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/greventgenerator.h"
#include "game/gryaku.h"

static HSD_GObj* grEventUFOGObj;

void grEventUFO_Start(struct EvState* gep)
{
    GrEventUFOParam* param = CityEvent_GetCurrentParam(gep);

    grEventUFOGObj = grYakuUFO_StartOrCreate(param->data_kind);
    CityEvent_ModifyItemFallDesc(12);
}

void grEventUFO_Active(void) {
}

void grEventUFO_EnterFinishState(void)
{
    EvState* ev = CityEvent_GetGObj()->user_data;
    grEventUFOGObj = NULL;
    CityEvent_EnterFinishState(ev);
    CityEvent_ResetItemFallDesc(12);
}

struct HSD_GObj* grEventUFO_GetGObj(void)
{
    if (CityEvent_GetActiveKind() == 12) {
        return grEventUFOGObj;
    }
    return NULL;
}
