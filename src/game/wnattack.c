#include "types.h"
#include "game/wnwork.h"
#include "game/wnlib.h"
#include "game/pltrick.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"

static inline void clearInfo(HitAtkInfo* s) {
    s->enemy_defeat_num = 0;
    s->rivals.mask = 0;
    s->rivals.flag = 0;
}

void wnClearAtkRec(WnWork* p) {
    p->atk_rec.last_attacker.w = 0;
    p->atk_rec.id.w = 0;
    clearInfo(&p->atk_rec.info);
    clearInfo(&p->atk_rec.last_info);
    p->atk_rec.last_serial = 0;
    p->atk_rec.serial = 0;
    p->atk_rec.port = 5;
}

void wnSetAttackId(WnWork* p, s32 id) {
    u8 b = ((u8*)&id)[3];
    if (b == 0 || b != p->atk_rec.id.b.kind) {
        p->atk_rec.serial = plIncrementAttackSerial();
    }
    p->atk_rec.id.w = id;
    clearInfo(&p->atk_rec.info);
}

void WeaponGObj_NewAttackSerial(HSD_GObj* gobj) {
    WnWork* p = gobj->user_data;
    p->atk_rec.serial = plIncrementAttackSerial();
}
