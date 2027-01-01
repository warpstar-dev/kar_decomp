#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/lbairride.h"
#include "game/efrequest.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/hitcoll.h"
#include "game/clobject.h"
#include "game/emwork.h"
#include "game/enemy.h"
#include "game/rider.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/machine.h"
#include "game/wnlib.h"
#include "game/gryakulib.h"
#include "game/pltrick.h"
#include "game/plclearchecker.h"

s32 emHitZakoSfxTable[][3] = {
    { -1, -1, -1 },
    { 0x20076, 0x20076, 0x20076 },
    { 0x20077, 0x20077, 0x20077 },
    { 0x20078, 0x20078, 0x20078 },
    { 0x20079, 0x20079, 0x20079 },
    { 0x2007B, 0x2007B, 0x2007B },
    { 0x2007C, 0x2007C, 0x2007C },
    { 0x2007D, 0x2007D, 0x2007D },
    { 0x2007E, 0x2007E, 0x2007E },
    { 0x2007F, 0x2007F, 0x2007F },
};
s32 emGordoHitSfxTable[] = { -1, 0x5000F, 0x5000F, 0x5000F, 0x5000F, 0x5000F, 0x5000F, 0x5000F, 0x5000F, 0x5000F };

void Enemy_CollisionDamageEffectCallback(HSD_GObj* gobj, s32 damaged, HitResult* seg, HitCapsule* src, f32 damage, f32 amount) {
    Vec3 d;
    Vec3 wp;
    f32 tmp;
    HSD_GObj* g;
    s32 h;
    EmWork* q;

    q = gobj->user_data;
    h = q->ef_group[0];

    if (h != -1 && (g = q->gobj, src->init.attack_kind != 5)) {
        JObj_GetWorldPosition(seg->bone, NULL, &wp);
        d.x = seg->coll_pos.x - wp.x;
        d.y = seg->coll_pos.y - wp.y;
        d.z = seg->coll_pos.z - wp.z;
        if (damaged != 0) {
            efRequest(g, EfKind_Hitmark, h, 0xD7, seg->bone, &d);
        } else {
            switch (((EmWork*)g->user_data)->kind) {
            case EMKIND_GORDO:
            case EMKIND_GORDO_ST:
            case EMKIND_GORDO_ST2:
            case EMKIND_YAKU_GORDO:
                tmp = ((EmWork*)g->user_data)->coll_scale;
                efRequest(g, EfKind_P_2_EmyGordoNoDamage, h, 0x67, &seg->coll_pos, &tmp);
                break;
            default:
                efRequest(g, EfKind_HitmarkMuteki, h, 0xD7, seg->bone, &d);
                break;
            }
        }
    }
    if (q->sfx.emitter != -1 && q->sfx.slot[0] != 0) {
        clobject_RequestDamageSFX(q->sfx.slot[0], q->sfx.emitter, damaged, src, emHitZakoSfxTable, emGordoHitSfxTable, amount);
    }
}

/* passes the hit-slot desc on to clobject_UpdateHitSlot (the callers hand it one) */
void Enemy_UpdateHitSlot(EmWork* p, s32 a, s32 b, HitInit* desc) {
    clobject_UpdateHitSlot(p->coll, a, p->joints[b], desc);
}

void Enemy_RefreshCollisionSegments(EmWork* p) {
    EmHurtTable* t;
    s32 i;
    EmHurtDesc* e;
    t = p->data->hurt;
    for (i = 0; i < t->count; i++) {
        e = &t->descs[i];
        clobject_SetSegmentDesc(p->coll, i, p->joints[e->joint], &e->desc);
    }
    p->coll_desc_dirty = 0;
}

void Enemy_InitHurtData(EmWork* p) {
    EmHurtTable* t = p->data->hurt;
    if (p->kind == EMKIND_DYNA) {
        p->coll = clobject_AllocHandle(p->gobj, 3, 8, t->count, 0);
    } else {
        p->coll = clobject_AllocHandle(p->gobj, 3, 2, t->count, 0);
    }
    p->coll->damage_cb = Enemy_CollisionDamageEffectCallback;
    Enemy_RefreshCollisionSegments(p);
}

/* frees the enemy's collision object (Enemy_Create's clobject_ResetHandle) */
void Enemy_FreeCollisionHandle(EmWork* p) {
    clobject_FreeHandle(p->coll);
}

void Enemy_CheckRiderCollision(EmWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[10]; n != NULL; n = n->next) {
        HitColl_CheckCollision(p->coll, RiderGObj_GetHurtData(n));
    }
}

void Enemy_CheckMachineCollision(EmWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[9]; n != NULL; n = n->next) {
        HitColl_CheckCollision(p->coll, MachineGObj_GetHurtData(n));
    }
}

void Enemy_CheckProjectileCollision(EmWork* d) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[14]; n != NULL; n = n->next) {
        HitColl_CheckCollision(d->coll, WeaponGObj_GetHurtData(n));
    }
}

void Enemy_CheckEventActorCollision(EmWork* p) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[12]; n != NULL; n = n->next) {
        if (p->gobj != n) {
            HitColl_CheckCollision(p->coll, EventActorGObj_GetHurtData(n));
        }
    }
}

void Enemy_CheckStageHazardColl(EmWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[8]; n != NULL; n = n->next) {
        HitColl_CheckCollision(p->coll, grYakuGetHitColl(n));
    }
}

static inline void calcDir(EmWork* o) {
    Rider_GetPos(o->rider, &o->rider_ofs);
    o->rider_ofs.x = o->pos.x - o->rider_ofs.x;
    o->rider_ofs.y = o->pos.y - o->rider_ofs.y;
    o->rider_ofs.z = o->pos.z - o->rider_ofs.z;
}

static inline void zeroDir(EmWork* o) {
    o->rider_ofs.x = 0.0f;
    o->rider_ofs.y = 0.0f;
    o->rider_ofs.z = 0.0f;
}

static inline HitObject* getAttacker(HitObject* info) { return coGetDamageLog(info, info->damage.log_index)->attacker; }

void Enemy_ResolveDamage(EmWork* p) {
    HitObject* info = p->coll;
    HitObject* ent;
    HSD_GObj* attacker;
    s32 kind;
    HitAtkRec* flag;
    f32 zero = 0.0f; /* a literal 0.0f here swaps the fcmpu operands */

    if (info->damage.amount == zero) {
        return;
    }
    ent = getAttacker(info);
    attacker = ent->owner;
    p->knockback_source_kind = ent->kind;
    switch (p->knockback_source_kind) {
    case 0:
        kind = RiderGObj_GetPly(attacker);
        flag = RiderGObj_GetAtkRec(attacker);
        break;
    case 1:
        kind = MachineGObj_GetRiderPly(attacker);
        flag = MachineGObj_GetAtkRec(attacker);
        break;
    case 5:
        kind = WeaponGObj_GetOwnerPly(attacker);
        flag = WeaponGObj_GetAtkRec(attacker);
        break;
    default:
        kind = 5;
        flag = NULL;
        break;
    }
    if (flag != NULL) {
        plRecordEnemyDefeat(kind, flag, p->gobj);
    }
    if (kind != 5) {
        Enemy_AddHitIcon(p, kind);
    }
    p->rider = attacker;
    p->rider_kind = p->knockback_source_kind;
    p->attacker_ply = kind;
    switch (p->rider_kind) {
    case 0:
        calcDir(p);
        break;
    case 1:
        p->rider_kind = 0;
        p->rider = MachineGObj_GetRiderGObj(p->rider);
        calcDir(p);
        break;
    case 5:
        switch (WeaponGObj_GetKind(p->rider)) {
        case 12:
        case 13:
            switch (HSD_GObjGetId(WeaponGObj_GetOwner(p->rider))) {
            case 17:
                p->rider_kind = 0;
                p->rider = WeaponGObj_GetOwner(p->rider);
                calcDir(p);
                break;
            case 16:
                p->rider_kind = 0;
                p->rider = MachineGObj_GetRiderGObj(WeaponGObj_GetOwner(p->rider));
                calcDir(p);
                break;
            default:
                zeroDir(p);
                break;
            }
            break;
        default:
            zeroDir(p);
            break;
        }
        break;
    default:
        zeroDir(p);
        break;
    }
    switch (info->damage.kind) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        return;
    case 1:
        switch (p->knockback_source_kind) {
        case 2:
            break;
        case 5:
            if (WeaponGObj_GetKind(attacker) == 4) {
                p->var_avoid_kind = 1;
                p->avoid_enemy = attacker;
            }
            break;
        case 3:
            if (Enemy_GetKind(attacker) == EMKIND_BOMBBONE) {
                p->var_avoid_kind = 1;
                p->avoid_enemy = attacker;
            }
            break;
        case 4:
            break;
        case 6:
            break;
        }
        break;
    case 7:
        switch (p->knockback_source_kind) {
        case -1:
            break;
        case 0:
            p->var_avoid_kind = 2;
            p->avoid_enemy = attacker;
            break;
        case 1:
            return;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            return;
        }
        break;
    }
}

void Enemy_AddHitIcon(EmWork* p, s32 a) {
    if (a != 5 && Enemy_IsCountedKind(p->kind) != 0) {
        fn_plAddHitIcon(a, p->kind);
    }
}

void Enemy_StartAttackerAccelBonus(EmWork* p, s32 a) {
    if (a != 5 && Enemy_IsCountedKind(p->kind) != 0) {
        plStartAccelBonus(a);
    }
}
