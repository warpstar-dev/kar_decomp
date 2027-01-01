#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/random.h"
#include "game/ifwork.h"
#include "game/greventgenerator.h"
#include "game/machine.h"
#include "game/grlib.h"

void grEventFormation_Start(struct EvState* gep)
{
    Vec3 pos;
    GrEventFormationParam* param = CityEvent_GetCurrentParam(gep);
    Vec3* v = &param->data->pos;

    vcGeneratorLaunchFormation(v->x, v->y, v->z);
    if (vcGetFreeFormationMachinePos(&pos)) {
        ifCreateEventMessage(&pos);
    }
}

void grEventFormation_Active(struct EvState* gep)
{
    Vec3 pos;

    if (vcFormationIsEmpty()) {
        CityEvent_EnterFinishState(gep);
        ifDestroyEventMessage();
    } else if (vcGetFreeFormationMachinePos(&pos)) {
        ifSetEventMessagePos(&pos);
    }
}

void grEventFormation_Update(void) {
}

void grEventFormation_End(void) {
}

void grEventFormation_Check(void* gep)
{
    Vec3 a;
    Vec3 a2;
    Vec3 b;
    Vec3 c;
    Vec3 b2;
    Vec3 c2;
    GrEventFormationParam* src;
    s32 base;
    s32 r;
    s32 i;
    s32 id;
    s32 sum;
    u32 j;

    src = CityEvent_GetParamForKind(gep, 11);
    base = CityEvent_GetEventposStartForKind(gep, 11);
    sum = 0;
    for (j = 0; j < 10; j++) {
        sum += src->data->weight[j];
    }
    r = HSD_Randi(sum);
    for (i = 0; i < 10; i++) {
        r -= src->data->weight[i];
        if (r < 0) {
            break;
        }
    }
    id = base + i * 2;
    grGetEventpos(id, &a, &b, &c);
    grGetEventpos(id + 1, &a2, &b2, &c2);
    vcGeneratorVanishSurplus();
    vcGeneratorStartFormation(&a, &a2, &b, &c);
}
