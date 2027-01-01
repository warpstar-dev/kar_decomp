#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/debug.h"
#include "game/gryakulib.h"
#include "game/ifwork.h"
#include "game/grlib.h"
#include "game/greventgenerator.h"
#include "game/greventlighthouse.h"
#include "game/gryakuwhispywoods.h"

static HSD_GObj* lighthouseGObj;

void grEventLighthouse_Start(struct EvState* gep)
{
    Vec3 pos;
    GrEventLighthouseParam* src;

    src = CityEvent_GetCurrentParam(gep);
    for (lighthouseGObj = plinklow_gobjs[8]; lighthouseGObj != NULL;
         lighthouseGObj = lighthouseGObj->prev)
    {
        if (grYakuGetKind(lighthouseGObj) == 0x44) {
            break;
        }
    }
    if (lighthouseGObj == NULL) {
        __assert("greventlighthouse.c", 49, "lighthouseGObj");
    }
    CityLighthouse_Begin(lighthouseGObj, gep);
    grGetPartsTranslate(src->part_index, &pos);
    ifCreateEventMessage(&pos);
}

void grEventLighthouse_Active(struct EvState* gep)
{
    u32 end;

    CityEvent_GetCurrentParam(gep);
    end = CityEvent_GetCurrentKeyFrame(gep);
    if (end - CityEvent_GetStateElapsedFrames(gep) == 0) {
        Lighthouse_RequestEnd(lighthouseGObj);
    }
}

void grEventLighthouse_EnterFinishState(struct EvState* gep)
{
    lighthouseGObj = NULL;
    ifDestroyEventMessage();
    CityEvent_EnterFinishState(gep);
}
