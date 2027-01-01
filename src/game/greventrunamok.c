#include "types.h"
#include "game/plclearchecker.h"
#include "game/greventgenerator.h"

void grEventRunAmok_Start(struct EvState* gep)
{
    s32 v;
    s32 i;
    s32 kind;

    v = CityEvent_GetCurrentKeyFrame(gep);
    for (i = 0; i < 5; i++) {
        kind = plGetPKind(i);
        if (kind == 0 || kind == 1) {
            plStartRunAmok(i, v);
        }
    }
}

void grEventRunAmok_Active(struct EvState* gep)
{
    u32 end;
    s32 i;
    s32 kind;

    end = CityEvent_GetCurrentKeyFrame(gep);
    if (CityEvent_GetStateElapsedFrames(gep) >= end) {
        for (i = 0; i < 5; i++) {
            kind = plGetPKind(i);
            if (kind == 0 || kind == 1) {
                plEndRunAmok(i);
            }
        }
        CityEvent_EnterFinishState(gep);
    }
}

void grEventRunAmok_Update(void) {
}

void grEventRunAmok_End(void) {
}
