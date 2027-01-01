#include "types.h"
#include "game/machine.h"
#include "game/rdwork.h"
#include "game/cpdata.h"

CpMachineProfile cpMachineProfileStar[19] = {
    { 0, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 1, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 2, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 3, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 4, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 5, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 6, 0.86f, 0.75f, 0.34906584f, 1.39626336f },
    { 7, 0.86f, 0.75f, 0.7853982f, 0.6981317f },
    { 8, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 9, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 10, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 11, 0.9f, 0.65f, 0.5235988f, 1.39626336f },
    { 12, 0.9f, 0.65f, 0.7853982f, 0.5235988f },
    { 13, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 14, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 15, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 16, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 17, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 18, 0.9f, 0.65f, 0.7853982f, 1.134464f },
};

CpMachineProfile cpMachineProfileWheel[7] = {
    { 0, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 1, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 2, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 3, 0.86f, 0.65f, 0.7853982f, 1.134464f },
    { 4, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 5, 0.9f, 0.65f, 0.7853982f, 1.134464f },
    { 6, 0.9f, 0.65f, 0.7853982f, 1.134464f },
};

static inline CpMachineProfile* getEntry(void* q) {
    s32 kind;
    u8 idx;
    if (q != NULL) {
        vcSplitKind(vcGetKind(q), &kind, &idx);
        if (kind == 0) {
            return &cpMachineProfileStar[idx];
        } else if (kind == 0) {
            return &cpMachineProfileWheel[idx];
        }
    }
    return cpMachineProfileStar;
}

f32 cpGetCurrentProfileStrCos(RdWork* p) {
    return getEntry(p->machine_gobj)->str_cos;
}

f32 cpGetCurrentProfileSlCos(RdWork* p) {
    return getEntry(p->machine_gobj)->sl_cos;
}

f32 cpGetCurrentProfilePushDriftAngle(RdWork* p) {
    return getEntry(p->machine_gobj)->pushdrift_angle;
}

f32 cpGetCurrentProfileTurnAngle(RdWork* p) {
    return getEntry(p->machine_gobj)->turn_angle;
}

