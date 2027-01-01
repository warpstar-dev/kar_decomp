#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/plwork.h"
#include "game/plclearcheckerlib.h"
#include "game/plclearchecker.h"
#include "game/pltrick.h"
#include "game/rider.h"
#include "game/hitcoll.h"
#include "game/machine.h"
#include "game/emwork.h"

u16 plNextAttackSerial;

void plResetAttackSerial(void) {
    plNextAttackSerial = 1;
}

void plClearAttackRecords(s32 idx) {
    PlState* p;
    int i;

    p = plGetState(idx);
    p->attack_use.n = 0;
    for (i = 0; i < 27; i++) {
        p->attack_use.c[i] = 0;
    }
    p->rival_hit.n = 0;
    for (i = 0; i < 27; i++) {
        p->rival_hit.c[i] = 0;
    }
    p->enemy_defeat.n = 0;
    for (i = 0; i < 27; i++) {
        p->enemy_defeat.c[i] = 0;
    }
    { int j; for (j = 0; j < 27; j++) {
        p->enemy_defeat_max[j] = 0;
        p->rival_hit_max[j] = 0;
    } }
    for (i = 0; i < 13; i++) {
        p->attack_use_ext[i] = 0;
    }
    for (i = 0; i < 72; i++) {
        p->enemy_defeat_kind[i] = 0;
    }
    p->pushed = 0;
    p->damaged_rivals = 0;
}

u16 plIncrementAttackSerial(void) {
    u16 old = plNextAttackSerial;
    if (++plNextAttackSerial == 0) {
        plNextAttackSerial = 1;
    }
    return old;
}

HitAtkRec* plTrickGetAtkRec(s32 player) {
    if (player >= 5) {
        __assert("pltrick.c", 0x62, "player < Gm_Player_NumMax");
    }
    return rdGetAtkRec(plGetRiderGObj(player));
}

/* plRecordEnemyDefeat(port, attacker's attack record, victim enemy GObj): an enemy hit by a rider, machine or weapon (Enemy_ResolveDamage)
 * counts the record's kind in the clear checker, as Machine_StoreAttacker does for players. */

void plRecordAttack(struct HSD_GObj* gobj, HitAtkId* b, HitAtkId c) {
    PlState* p;
    s32 k;
    s32 id;

    if (Rider_IsRiderGObj(gobj) != 0) {
        id = RiderGObj_GetPly(gobj);
        p = plGetState(id);
    } else {
        if (Machine_IsNonNullMachineGObj(gobj) != 0) {
            id = MachineGObj_GetRiderPly(gobj);
            p = plGetState(id);
        } else {
            return;
        }
    }
    if (b->b.push) {
        p->pushed = 1;
    }
    k = b->b.kind;
    if (k != 0 && k != c.b.kind) {
        if (k >= 27) {
            p->attack_use_ext[k - 27]++;
        } else {
            p->attack_use.n++;
            p->attack_use.c[k]++;
            if (k == 5 || k == 6 || k == 7) {
                plIncrementSwordSwingNum(id);
            }
        }
    }
}

s32 plCountDamagedRivals(s32 i) {
    PlState* p;
    s32 n;
    int j;

    p = plGetState(i);
    n = 0;
    for (j = 0; j < 5; j++) {
        if (p->damaged_rivals & (1 << j)) {
            n++;
        }
    }
    return n;
}

static inline void updMax(PlState* p, s32 k, HitAtkRec* c) {
    s32 n;
    int j;
    u32 v;

    if (k < 27) {
        n = 0;
        for (j = 0; j < 5; j++) {
            if (c->info.rivals.mask & (1 << j)) {
                n++;
            }
        }
        v = c->info.enemy_defeat_num;
        if (p->rival_hit_max[k] < (u32)n) {
            p->rival_hit_max[k] = n;
        }
        if (p->enemy_defeat_max[k] < v) {
            p->enemy_defeat_max[k] = v;
        }
    }
}

static inline void markCpuRival(PlState* p, s32 b) {
    if (b != 5 && plGetPKind(b) == 1 && plGetMachineGObj(b) != NULL) {
        p->damaged_rivals |= 1 << b;
    }
}

void Machine_StoreAttacker(s32 port, s32 b, HitAtkRec* c, HitAtkRec* d) {
    PlState* p;
    u32 k;
    PlState* p2;
    PlStateCnt* q;
    HitAtkId id;

    if (c->id.w == 0) {
        return;
    }
    if (&c->info != NULL) {
        d->last_info = c->info;
    } else {
        d->last_info.enemy_defeat_num = 0;
        d->last_info.rivals.mask = 0;
        d->last_info.rivals.flag = 0;
    }
    if (b != 5) {
        c->info.rivals.mask |= 1 << b;
    }
    if (c->serial != 0 && d->last_serial == c->serial) {
        return;
    }
    d->last_attacker = c->id;
    d->last_serial = c->serial;
    d->port = port;
    if (port != 5) {
        if (d->last_attacker.b.kind != 0 && d->last_attacker.b.kind < 27) {
            id = c->id;
            k = id.b.kind;
            if (k < 27) {
                p = plGetState(port);
                q = &p->rival_hit;
                q->n++;
                q->c[k]++;
                updMax(p, k, c);
                markCpuRival(p, b);
                plRecordRivalHit(port, b);
            }
        } else if (d->last_attacker.b.head_on) {
            p2 = plGetState(port);
            p2->rival_hit.n++;
            p2->rival_hit.c[22]++;
            markCpuRival(p2, b);
            plRecordRivalHit(port, b);
        }
    }
    c->info.rivals.flag = 1;
}

static inline void countItem(PlState* p, s32 a, struct HSD_GObj* o) {
    s32 t = Enemy_GetKind(o);
    if (t < 72) {
        p->enemy_defeat_kind[t]++;
    }
    if (t == 0x4D) {
        plSetDynaBladeDamaged(a);
    }
}

void plRecordEnemyDefeat(s32 a, HitAtkRec* b, struct HSD_GObj* o) {
    PlState* p;
    u32 k;
    PlState* p2;
    HitAtkId id;

    if (fn_EnemyGObj_IsCountedKind(o) == 0) {
        return;
    }
    if (b->id.w == 0) {
        return;
    }
    b->info.enemy_defeat_num++;
    if (a != 5) {
        if (b->id.b.kind != 0 && b->id.b.kind < 27) {
            id = b->id;
            p = plGetState(a);
            k = id.b.kind;
            p->enemy_defeat.n++;
            p->enemy_defeat.c[k]++;
            updMax(p, k, b);
            countItem(p, a, o);
            if (k == 14) {
                plIncrementTornadoDefeatNum(a);
            }
        } else if (b->id.b.head_on) {
            p2 = plGetState(a);
            p2->enemy_defeat.n++;
            p2->enemy_defeat.c[22]++;
            countItem(p2, a, o);
        }
    }
    b->info.rivals.flag = 1;
}
