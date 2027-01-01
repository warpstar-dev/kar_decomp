#include "types.h"
#include "game/sfxid.h"
#include "game/vcwork.h"
#include "game/gmglobal.h"
#include "game/vcdata.h"
#include "game/legendarymachine.h"
#include "game/machine.h"

s32 vcCheckKO(VcWork* p) {
    if (gmIsDamageEnabled() != 0 && !p->ko && !p->hp) {
        vcOnKO(p);
        return 1;
    }
    return 0;
}

void vcOnKO(VcWork* p) {
    LegendaryPieceHitstopArg s;
    VcCommonParam* d;
    p->mv.breakdown.ko_ply = vcGetRiderPly(p);
    if (vcBreakDownWait_CheckEnter(p) == 0) {
        if (vcKindDescTable[p->kind]->breakdown_enter != NULL) {
            vcKindDescTable[p->kind]->breakdown_enter(p);
        }
    }
    p->ko = 1;
    vcDisableColl(p);
    vcClearLastRider(p);
    p->no_trail |= 1;
    vcRequestQuakeEffect(p, 2);
    vcPlaySFX(p, SFX_vehicle_dead, 1.0f);
    d = stc_vcCommonParam;
    s.freeze_frames = d->ko_hitstop_frames;
    s.slow_frames = d->ko_hitstop_slow_frames;
    s.slow_period_scale = d->ko_hitstop_slow_scale;
    fn_LegendaryPiece_StartHitstop(&s);
}
