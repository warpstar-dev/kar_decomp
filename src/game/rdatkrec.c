#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/pltrick.h"

static inline void clearInfo(HitAtkInfo* s) {
    s->enemy_defeat_num = 0;
    s->rivals.mask = 0;
    s->rivals.flag = 0;
}
void Rider_ClearAtkRec(RdWork* p) {
    p->atk_rec.last_attacker.w = 0;
    p->atk_rec.id.w = 0;
    clearInfo(&p->atk_rec.info);
    clearInfo(&p->atk_rec.last_info);
    p->atk_rec.last_serial = 0;
    p->atk_rec.serial = 0;
    p->atk_rec.port = 5;
}

void Rider_SetAttackId(RdWork* p, s32 id) {
    HitAtkId tmp;
    u8 b;

    tmp.w = id;
    b = tmp.b.kind;
    if (b == 0 || b != p->atk_rec.id.b.kind) {
        p->atk_rec.serial = plIncrementAttackSerial();
    }
    p->atk_rec.id.w = id;
    clearInfo(&p->atk_rec.info);
}

void RiderGObj_NewAttackSerial(HSD_GObj* gobj) {
    RdWork* p = gobj->user_data;
    p->atk_rec.serial = plIncrementAttackSerial();
}

HitAtkRec* rdGetAtkRec(HSD_GObj* gobj) {
    return &((RdWork*)gobj->user_data)->atk_rec;
}
