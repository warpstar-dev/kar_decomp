#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/pltrick.h"
#include "sysdolphin/baselib/gobjtypes.h"

static inline void clearInfo(HitAtkInfo* s) {
    s->enemy_defeat_num = 0;
    s->rivals.mask = 0;
    s->rivals.flag = 0;
}

void vcClearAtkRec(VcWork* p) {
    p->atk_rec.last_attacker.w = 0;
    p->action_atk_id.w = 0;
    p->state_atk_id.w = 0;
    p->atk_rec.id.w = 0;
    clearInfo(&p->atk_rec.info);
    clearInfo(&p->atk_rec.last_info);
    p->atk_rec.last_serial = 0;
    p->atk_rec.serial = 0;
    p->atk_rec.port = 5;
}

static inline void setId(VcWork* p, s32 id) {
    HitAtkId tmp;
    u8 b;

    tmp.w = id;
    b = tmp.b.kind;
    if (b == 0 || b != p->atk_rec.id.b.kind) {
        p->atk_rec.serial = plIncrementAttackSerial();
    }
    p->atk_rec.id.w = tmp.w;
    clearInfo(&p->atk_rec.info);
}

void vcUpdateAttackId(VcWork* p) {
    HitAtkId t;

    t.w = p->atk_rec.id.w;
    t.b.kind = p->action_atk_id.b.kind ? p->action_atk_id.b.kind : p->state_atk_id.b.kind;
    t.b.lo = p->action_atk_id.b.lo ? p->action_atk_id.b.lo : p->state_atk_id.b.lo;
    t.b.push = p->state_atk_id.b.push | p->action_atk_id.b.push;
    t.b.rail = p->state_atk_id.b.rail | p->action_atk_id.b.rail;
    t.b.b40 = p->state_atk_id.b.b40 | p->action_atk_id.b.b40;
    setId(p, t.w);
}

void vcSetAttackId(VcWork* p, s32 a) {
    p->atk_rec.id.w = a;
    p->atk_rec.serial = plIncrementAttackSerial();
}

HitAtkRec* vcGObjGetAtkRec(HSD_GObj* g) {
    return &((VcWork*)g->user_data)->atk_rec;
}
