#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/lbarchive.h"
#include "game/rddata.h"
#include "game/lbcolanim.h"
#include "game/stage.h"
#include "game/plwork.h"
#include "game/lbdvd.h"

void rdInitData(void) {
    stc_rdDataLookup[0] = NULL;
    stc_rdDataLookup[1] = NULL;
    stc_rdDataLookup[2] = NULL;
}

HSD_LObj* rdStageLObj;
HSD_LObj* rdInfiniteLObj;
HSD_LObj* rdAmbientLObj;
RdCommonParam* stc_rdCommonParam;
RdCommonData* stc_rdDataCommon;

T_804ADBC0 var_rdKindFiles[3] = {
    { "RdKirby.dat", "rdDataKirby" },
    { "RdDedede.dat", "rdDataDedede" },
    { "RdMetaKnight.dat", "rdDataMetaKnight" },
};

RdKindDesc* rdKindDescTable[3] = {
    &rdKirby_KindDesc,
    &rdDedede_KindDesc,
    &rdMetaKnight_KindDesc,
};

void rdLoadCommon(void) {
    RdCommonData* data;
    lbLoadArchive(0, "RdCommon.dat", &data, "rdDataCommon", 0);
    stc_rdDataCommon = data;
    stc_rdCommonParam = data->param;
}

void rdLoadKindData(s32 idx, s32 a, s32 b) {
    RdData** slot = &stc_rdDataLookup[idx];
    if (*slot == NULL) {
        lbLoadArchive(0, var_rdKindFiles[idx].file, slot,
                         var_rdKindFiles[idx].sym, 0);
        if (rdKindDescTable[idx]->load_motion != NULL) {
            rdKindDescTable[idx]->load_motion(a, b);
        }
    }
}

void Rider_LoadFile(RdDesc* info) {
    s32 flag;
    if (info->is_demo) {
        rdLoadKindData(info->kind, 1, 0);
    } else {
        if (Rider_IsInCity() || stGetWalk(stGetCurrentStageKind())) {
            flag = 1;
        } else {
            flag = 0;
        }
        rdLoadKindData(info->kind, 0, flag);
    }
}

void Rider_PreloadArchive(void* p) {
    lbDvd_CreatePreloadEntry(2, p, 4, 4, 0, 1, 4, 0x20, 0);
}

void Rider_InitDPadStickStep(void) {
    RdCommonParam* d = stc_rdCommonParam;
    f32* o = rdDPadStickStep;
    o[0] = d->stick_max_x / (f32)d->dpad_frames;
    o[1] = d->stick_max_y / (f32)d->dpad_frames;
    o[2] = d->stick_max_x;
    o[3] = d->stick_max_y;
}
