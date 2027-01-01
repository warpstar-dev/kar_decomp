#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/clobject.h"
#include "game/hitcoll.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/rider.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/gmglobal.h"
#include "game/wnlib.h"
#include "game/emwork.h"
#include "game/itdata.h"
#include "game/gryakulib.h"
#include "game/plclearcheckerlib.h"
#include "game/pltrick.h"
#include "game/cpdata.h"
#include "game/vcdata.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/plclearchecker.h"

extern const f32 vcDamageMultiplier;

void vcGiveIntangibility(VcWork* p, s32 frames) {
    HurtData_UpdateIntangibility(p->coll, frames);
    vcApplyColAnim(p, 2, 0);
}

void vcBeginInvincibility(VcWork* p, s32 a1) {
    HurtData_BeginInvincibility(p->coll);
    vcApplyColAnim(p, 6, 0);
}

void vcSetHurtState(VcWork* p, s32 a) {
    p->coll->base_state = a;
    switch (a) {
    case 0:
        a = 1;
        break;
    case 1:
        a = 3;
        break;
    case 2:
        a = 2;
        break;
    }
    vcApplyColAnim(p, a, 0);
}

void vcCollisionDamageEffectCallback(HSD_GObj* gobj, s32 damaged, HitResult* seg, HitCapsule* src, f32 damage, f32 amount) {
    VcWork* q = gobj->user_data;
    clobject_RequestDamageEffect(q->gobj, q->ef_group[0], damaged, seg, src, amount);
    vcRequestDamageSFX(q, damaged, src, amount);
}

/* passes the hit-slot desc on to clobject_UpdateHitSlot (the callers hand it one) */
void vcUpdateHitSlot(VcWork* p, s32 a, s32 b, HitInit* desc) {
    clobject_UpdateHitSlot(p->coll, a, p->joints[b].jobj, desc);
}

void vcRefreshCollisionSegments(VcWork* p) {
    VcHurtTable* t;
    s32 i;
    VcHurtDesc* e;
    t = p->data->hurt;
    for (i = 0; i < t->count; i++) {
        e = &t->descs[i];
        clobject_SetSegmentDesc(p->coll, i, p->joints[e->joint].jobj, &e->desc);
    }
    p->coll_desc_dirty = 0;
}

void vcInitHurtData(VcWork* p) {
    p->coll = clobject_AllocHandle(p->gobj, 2, 4, p->data->hurt->count, 1);
    p->coll->damage_cb = vcCollisionDamageEffectCallback;
    p->coll->defense = p->param.defense;
    vcRefreshCollisionSegments(p);
}

void vcResetCollisionHandle(VcWork* p) {
    clobject_ResetHandle(p->coll, &p->center, p->model_scale, p->ground_or_air, &p->gravity_up);
    vcApplyOffenseDefense(p);
}

void vcFreeCollisionHandle(VcWork* p) {
    clobject_FreeHandle(p->coll);
}

void vcCheckRiderCollision(VcWork* p) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[10]; n != NULL; n = n->next) {
        if (HitColl_CheckIfSamePlayer(((void*)p->gobj), n) == 0) {
            if (gmGetTeamBattle() == 0 || gmGetTeamAttack() != 0 || HitColl_CheckIfSameTeam(((void*)p->gobj), n) == 0) {
                HitColl_CheckCollision(p->coll, RiderGObj_GetHurtData(n));
            }
        }
    }
}

void vcCheckMachineCollision(VcWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[9]; n != NULL; n = n->next) {
        VcWork* o;
        if (n == p->gobj) {
            HitColl_SetDamageLogEnabled(1);
            continue;
        }
        o = n->user_data;
        if (gmGetTeamBattle() == 0 || gmGetTeamAttack() != 0 || HitColl_CheckIfSameTeam(p->gobj, n) == 0) {
            HitColl_CheckCollision(p->coll, o->coll);
        }
    }
}

void vcCheckProjectileCollision(VcWork* p) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[14]; n != NULL; n = n->next) {
        HSD_GObj* g = WeaponGObj_GetOwner(n);
        if (HitColl_CheckIfSamePlayer(((void*)p->gobj), g) == 0 || WeaponGObj_CanOwnerHit(n) != 0) {
            if (gmGetTeamBattle() == 0 || gmGetTeamAttack() != 0 || WeaponGObj_CanTeamHit(n) != 0 || HitColl_CheckIfSameTeam(((void*)p->gobj), g) == 0) {
                HitColl_CheckCollision(p->coll, WeaponGObj_GetHurtData(n));
            }
        }
    }
}

void vcCheckEventCollision(VcWork* d) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[12]; n != NULL; n = n->next) {
        HitColl_CheckCollision(d->coll, EventActorGObj_GetHurtData(n));
    }
}

void vcCheckItemCollision(VcWork* d) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[13]; n != NULL; n = n->next) {
        HitColl_CheckCollision(d->coll, ItemGObj_GetHurtData(n));
    }
}

void vcCheckStageCollision(VcWork* p) {
    HSD_GObj* n;
    HitColl_SetDamageLogEnabled(0);
    for (n = HSD_GObjPLinkHead[8]; n != NULL; n = n->next) {
        HitColl_CheckCollision(p->coll, grYakuGetHitColl(n));
    }
}

void vcActOnHitCollision(VcWork* p) {
    CoDamageLog* res;
    HitObject* ent;
    HSD_GObj* obj;
    HitAtkRec* mtx;
    s32 type;
    s32 port;
    HitObject* o = p->coll;
    s32 t;
    if (o->damage.amount) {
        res = coGetDamageLog(o, o->damage.log_index);
        ent = res->attacker;
        obj = ent->owner;
        port = vcGetRiderPly(p);
        switch (ent->kind) {
        case 0:
            type = RiderGObj_GetPly(obj);
            mtx = RiderGObj_GetAtkRec(obj);
            break;
        case 1:
            type = MachineGObj_GetRiderPly(obj);
            mtx = MachineGObj_GetAtkRec(obj);
            break;
        case 5:
            type = WeaponGObj_GetOwnerPly(obj);
            mtx = WeaponGObj_GetAtkRec(obj);
            if (type != 5) {
                cpCheerMachineWeaponHit(p, obj->user_data);
            }
            break;
        case 6:
            type = 5;
            mtx = NULL;
            t = grYakuGetKind(obj);
            if (t == 0x3D) {
                plSetDragonBumped(port);
            } else if (t == 0x41) {
                cpCheerStationFireHit(port);
            }
            break;
        case 3:
            type = 5;
            mtx = NULL;
            if (Enemy_GetKind(obj) == 0x4D) {
                t = clobject_GetSlotIndex(ent, res->hit);
                if ((t == 1 || t == 2) && EnemyGObj_IsDynaLanding(obj) != 0) {
                    plSetDynaBladeTrampled(port);
                }
            }
            break;
        default:
            type = 5;
            mtx = NULL;
            break;
        }
        if (mtx != NULL) {
            Machine_StoreAttacker(type, port, mtx, &p->atk_rec);
        }
        if (type != 5) {
            vcCreateHitRiderIcon(p, type);
        }
        vcLeaveFormationToWait(p);
    }
}

void vcInitHeadOnHitColl(VcWork* p) {
    HitInit d;
    if (gmGetBodyattack() != 0) {
        p->coll->mask |= 8;
        d = *stc_vcDataCommon->headon_hit;
        d.scale = p->param.headon_scale;
        d.offset.z = p->param.headon_offset;
        d.min_rel_speed = stc_vcCommonParam->headon_min_speed;
        d.damage_scale = 24.685715f * p->param.headon_damage_scale;
        d.amount_scale = 24.685715f * p->param.headon_amount_scale;
        clobject_UpdateHitSlot(p->coll, 3,
                    p->joints[stc_vcDataKind[p->kind]->param->center_joint].jobj, &d);
    } else {
        clobject_DisableHitSlot(p->coll, 3);
    }
}

void vcUpdateHeadOnHitColl(VcWork* p) {
    f32 len;
    f32 t;
    HitCapsule* h;
    Vec3 v;
    if (gmGetBodyattack() != 0) {
        vcSetAttackId(p, p->atk_rec.id.w | 0x8000);
        if (vcUpdateCandyHitColl(p) == 0 && vcUpdateBoostHitColl(p) == 0) {
            if (p->rider_gobj != NULL && p->no_body_attack == 0) {
                len = PSVECMag(&p->pos_delta);
                if (len >= stc_vcCommonParam->headon_min_speed) {
                    h = &p->coll->slots[3];
                    if (h->state == 0) {
                        Hit_SetActive(h);
                        collision_ClearContactSlots(h);
                    }
                    t = p->param.weight;
                    h->init.damage = t * p->param.headon_damage;
                    h->init.amount = t * p->param.headon_amount;
                    if (len < 1e-05f) {
                        t = h->init.offset.z;
                        v.x = p->forward.x * t + p->center.x;
                        v.y = p->forward.y * t + p->center.y;
                        v.z = p->forward.z * t + p->center.z;
                    } else if (len < 1e-05f) {
                        t = h->init.offset.z;
                        v.x = p->forward.x * t + p->center.x;
                        v.y = p->forward.y * t + p->center.y;
                        v.z = p->forward.z * t + p->center.z;
                    } else {
                        t = h->init.offset.z / len;
                        v.x = p->pos_delta.x * t + p->center.x;
                        v.y = p->pos_delta.y * t + p->center.y;
                        v.z = p->pos_delta.z * t + p->center.z;
                    }
                    collision_UpdateMotionDescFromPoint(h, &v, 1.0f);
                    collision_ContactSlotsTickLifetimes(h);
                    return;
                }
            } else {
                vcSetAttackId(p, p->atk_rec.id.w & ~0x8000);
            }
        }
        clobject_DisableHitSlot(p->coll, 3);
    }
}

void vcResetHeadOnHitColl(VcWork* p) {
    HitCapsule* s = &p->coll->slots[3];
    if (s->state != 0) {
        Hit_SetActive(s);
        collision_ClearContactSlots(s);
        collision_UpdateMotionDescFromModel(s, p->model_scale);
    }
}

void vcInitCandyHitColl(VcWork* p) {
    HitInit d;
    if (gmGetBodyattack() != 0) {
        p->coll->mask |= 4;
        d = *stc_vcDataCommon->candy_hit;
        d.scale = p->param.candy_scale;
        d.damage_scale = 24.685715f * p->param.candy_damage_scale;
        d.amount_scale = 24.685715f * p->param.candy_amount_scale;
        clobject_UpdateHitSlot(p->coll, 2,
                    p->joints[stc_vcDataKind[p->kind]->param->center_joint].jobj, &d);
    } else {
        clobject_DisableHitSlot(p->coll, 2);
    }
}

s32 vcUpdateCandyHitColl(VcWork* p) {
    f32 scale;
    HitCapsule* h;
    if (gmGetBodyattack() != 0) {
        if (p->rider_gobj != NULL && p->candy) {
            scale = p->param.weight;
            h = &p->coll->slots[2];
            if (h->state == 0) {
                Hit_SetActive(h);
                collision_ClearContactSlots(h);
            }
            h->init.damage = scale * p->param.candy_damage;
            h->init.amount = scale * p->param.candy_amount;
            collision_UpdateMotionDescFromPoint(h, &p->center, 1.0f);
            collision_ContactSlotsTickLifetimes(h);
            return 1;
        }
        clobject_DisableHitSlot(p->coll, 2);
    }
    return 0;
}

void vcResetCandyHitColl(VcWork* p) {
    HitCapsule* s = &p->coll->slots[2];
    if (s->state != 0) {
        Hit_SetActive(s);
        collision_UpdateMotionDescFromModel(s, p->model_scale);
        collision_ClearContactSlots(s);
    }
}

void vcInitBoostHitColl(VcWork* p) {
    HitInit d;
    if (gmGetBodyattack() != 0) {
        p->coll->mask |= 2;
        d = *stc_vcDataCommon->boost_hit;
        d.scale = p->param.boost_hit_scale;
        d.offset.z = p->param.boost_hit_offset;
        d.damage_scale = 24.685715f * p->param.boost_hit_damage_scale;
        d.amount_scale = 24.685715f * p->param.boost_hit_amount_scale;
        clobject_UpdateHitSlot(p->coll, 1,
                    p->joints[stc_vcDataKind[p->kind]->param->center_joint].jobj, &d);
    } else {
        clobject_DisableHitSlot(p->coll, 1);
    }
}

s32 vcUpdateBoostHitColl(VcWork* p) {
    f32 t;
    HitCapsule* h;
    Vec3 v;
    if (gmGetBodyattack() != 0) {
        if (p->boost_applied) {
            if (!p->boost_hit_started) {
                p->boost_hit_started = 1;
                p->boost_hit_frames = stc_vcCommonParam->boost_hit_frames;
            }
        } else {
            p->boost_hit_started = 0;
        }
        if (p->boost_hit_frames != 0) {
            (p->boost_hit_frames)--;
            if (p->rider_gobj != NULL && p->no_body_attack == 0) {
                PSVECMag(&p->pos_delta);
                h = &p->coll->slots[1];
                if (h->state == 0) {
                    Hit_SetActive(h);
                    collision_ClearContactSlots(h);
                }
                t = p->param.weight;
                h->init.damage = t * p->param.boost_hit_damage;
                h->init.amount = t * p->param.boost_hit_amount;
                t = h->init.offset.z;
                v.x = p->forward.x * t + p->center.x;
                v.y = p->forward.y * t + p->center.y;
                v.z = p->forward.z * t + p->center.z;
                collision_UpdateMotionDescFromPoint(h, &v, 1.0f);
                collision_ContactSlotsTickLifetimes(h);
                return 1;
            }
        }
        clobject_DisableHitSlot(p->coll, 1);
    }
    return 0;
}

void vcResetBoostHitColl(VcWork* p) {
    HitCapsule* s = &p->coll->slots[1];
    if (s->state != 0) {
        Hit_SetActive(s);
        collision_UpdateMotionDescFromModel(s, p->model_scale);
        collision_ClearContactSlots(s);
    }
}

void vcCreateHitRiderIcon(VcWork* p, s32 type) {
    if (p->rider_gobj != NULL) {
        fn_plCreateHitRiderIcon(type, Machine_GetRiderKind(p), Machine_GetRiderColor(p));
    }
}

f32 vcGetOffense(VcWork* p) {
    return vcDamageMultiplier * p->param.offense;
}

void vcApplyOffenseDefense(VcWork* p) {
    p->coll->offense = vcDamageMultiplier * p->param.offense;
    p->coll->defense = p->param.defense;
}
