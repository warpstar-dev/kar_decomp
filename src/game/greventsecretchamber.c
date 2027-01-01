#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/ifwork.h"
#include "game/grlib.h"
#include "game/greventgenerator.h"
#include "game/grglobal.h"
#include "game/gryaku.h"

void grEventSecretChamber_Start(struct EvState* gep)
{
    Vec3 a;
    Vec3 b;
    Vec3 c;
    GrGlobal* gr = grGlobalP;
    GrEventSecretChamberParam* src = CityEvent_GetCurrentParam(gep);

    grYakuSecretChamber_Create(gr->main, src->data_kind, CityEvent_GetCurrentEventposStart(gep), CityEvent_GetCurrentEventposCount(gep));
    grGetEventpos(CityEvent_GetCurrentEventposStart(gep), &a, &b, &c);
    ifCreateEventMessage(&a);
}

void grEventSecretChamber_Active(struct EvState* gep)
{
    u32 end;

    end = CityEvent_GetCurrentKeyFrame(gep);
    if (CityEvent_GetStateElapsedFrames(gep) >= end) {
        CityEvent_EnterFinishState(gep);
        ifDestroyEventMessage();
    }
}
