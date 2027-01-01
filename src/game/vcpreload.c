#include "types.h"
#include "game/machine.h"
#include "game/vckind.h"
#include "game/stage.h"

extern VcArchive* var_vcKindArchives[2];

void Machine_LoadVehicleArchive(s32 kind, s32 idx) {
    vcLoadVehicleArchive(kind, idx);
}

void vcPreloadMachineFiles(s32 kind, s32 idx) {
    vcPreloadArchive(vcDataKindArchives[kind].filename);
    vcPreloadArchive(var_vcKindArchives[kind][idx].filename);
}

void vcPreloadStageArchives(s32 stage) {
    s32 i;
    s32 kind;
    u8 idx;

    if (fn_stGetAllMachines(stage) != 0) {
        for (i = 0; i < VCKIND_NUM; i++) {
            if (var_vcPreloadFlags[i] != 0) {
                if (i < VCKIND_STAR_NUM) {
                    idx = i;
                    kind = 0;
                } else {
                    idx = i - VCKIND_STAR_NUM;
                    kind = 1;
                }
                vcPreloadArchive(vcDataKindArchives[kind].filename);
                vcPreloadArchive(var_vcKindArchives[kind][idx].filename);
            }
        }
    } else if (stGetVsDededeMachine(stage) != 0) {
        vcPreloadArchive(vcDataKindArchives[1].filename);
        vcPreloadArchive(var_vcKindArchives[1][6].filename);
    }
}
