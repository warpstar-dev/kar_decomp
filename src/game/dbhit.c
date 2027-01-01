#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/lbdebug.h"
#include "game/hitcoll.h"

LbDbgDrawColor var_dbHitColor = { { 255, 0, 0, 128 }, { 128, 0, 0, 128 } };
LbDbgDrawColor var_dbHitColorInert = { { 255, 0, 255, 128 }, { 128, 0, 128, 128 } };
LbDbgDrawColor dbHurtColorNormal = { { 255, 255, 0, 128 }, { 128, 128, 0, 128 } };
LbDbgDrawColor dbHurtColorInvincible = { { 0, 255, 0, 128 }, { 0, 128, 0, 128 } };
LbDbgDrawColor dbHurtColorIntangible = { { 0, 0, 255, 128 }, { 0, 0, 128, 128 } };
LbDbgDrawColor var_dbHitColorDetect = { { 255, 255, 255, 128 }, { 128, 128, 128, 128 } };
LbDbgDrawColor* dbHurtColorTable[3] = { &dbHurtColorNormal, &dbHurtColorInvincible, &dbHurtColorIntangible };

s32 Hit_DrawCapsule(HitCapsule* p, u32 blend, f32 scale) {
    LbDbgDrawColor* c;
    f32 s;
    Vec3 a;
    u32 mode;

    if (p->state != 0 && !p->init.always_hit) {
        switch (p->init.attack_kind) {
        case 8:
            c = &var_dbHitColorInert;
            break;
        case 9:
            c = &var_dbHitColorDetect;
            break;
        default:
            c = &var_dbHitColor;
            break;
        }
        mode = (c->color.a == 0xFF) ? 0 : 2;
        if (mode == blend) {
            if (p->init.ignore_scale) {
                s = p->init.scale;
            } else {
                s = p->init.scale * scale;
            }
            dbDrawCapsule(p->prev_pos, p->pos, &c->color, &c->amb, s);
            return 1;
        }
    }
    return 0;
}

s32 Hurt_DrawHurtboxByState(HitResult* p, u32 blend, f32 scale) {
    LbDbgDrawColor* c = dbHurtColorTable[p->state];
    Vec3 a;
    u32 mode = (c->color.a == 0xFF) ? 0 : 2;

    if (mode == blend) {
        dbDrawCapsule(p->prev_pos, p->pos, &c->color, &c->amb, p->desc.size * scale);
        return 1;
    }
    return 0;
}

s32 Hurt_DrawHurtbox(HitResult* p, s32 kind, u32 blend, f32 scale) {
    LbDbgDrawColor* c;
    Vec3 a;
    u32 mode;

    if (p->state == 2) {
        kind = 2;
    }
    c = dbHurtColorTable[kind];
    mode = (c->color.a == 0xFF) ? 0 : 2;
    if (mode == blend) {
        dbDrawCapsule(p->prev_pos, p->pos, &c->color, &c->amb, p->desc.size * scale);
        return 1;
    }
    return 0;
}

LbDbgDrawColor dbInhaleCollisionColor = { { 255, 255, 255, 128 }, { 128, 128, 128, 128 } };

s32 Hit_DrawInhaleCapsule(HitCapsule* p, u32 blend, f32 scale) {
    f32 s;
    Vec3 a;
    u32 mode;
    LbDbgDrawColor* c;

    if (p->state != 0) {
        mode = (dbInhaleCollisionColor.color.a == 0xFF) ? 0 : 2;
        c = &dbInhaleCollisionColor;
        if (mode == blend) {
        if (p->init.ignore_scale) {
            s = p->init.scale;
        } else {
            s = p->init.scale * scale;
        }
        dbDrawCapsule(p->prev_pos, p->pos, &c->color, &c->amb, s);
            return 1;
        }
    }
    return 0;
}

LbDbgDrawColor Trigger_CollisionColor = { { 255, 255, 255, 128 }, { 128, 128, 128, 160 } };

s32 Trigger_DrawCollision(HitTrigger* p, u32 blend, f32 scale) {
    HitBoxFace segs[6];
    Vec3 d;
    Vec3 a;
    f32 s;
    u32 mode;
    LbDbgDrawColor* c;
    s32 done;
    s32 i;

    if (p->hit.state != 0) {
        mode = (Trigger_CollisionColor.color.a == 0xFF) ? 0 : 2;
        c = &Trigger_CollisionColor;
        if (mode == blend) {
            done = 0;
            switch (p->shape) {
            case 1:
                d.x = p->hit.pos.x - p->hit.prev_pos.x;
                d.y = p->hit.pos.y - p->hit.prev_pos.y;
                d.z = p->hit.pos.z - p->hit.prev_pos.z;
                if (PSVECMag(&d) < 0.00001f) {
                    Trigger_BuildBoxFaces(p, segs);
                    for (i = 0; i < 6; i++) {
                        dbDrawQuad(&segs[i].p[0], &segs[i].n, &c->color, &c->amb);
                    }
                    done = 1;
                }
                break;
            }
            if (done == 0) {
                if (p->hit.init.ignore_scale) {
                    s = p->hit.init.scale;
                } else {
                    s = p->hit.init.scale * scale;
                }
                dbDrawCapsule(p->hit.prev_pos, p->hit.pos, &c->color, &c->amb, s);
            }
            return 1;
        }
    }
    return 0;
}
