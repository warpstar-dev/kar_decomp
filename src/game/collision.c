#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "msl/string.h"
#include "msl/math_ppc.h"
#include "game/hitcoll.h"
#include "game/lbairride.h"
#include "game/lbvector.h"
#include "game/vecinline.h"

/* Plain static: compiled here, so its 1e-05f, -1e-05f, 0.0f, 1.0f open the .sdata2 pool; auto-inlined into
   collision_ComputeSweptContactNormal, the out-of-line copy is stripped. */
static void segPoint(Vec3* out, Vec3* s, Vec3* e, Vec3* o)
{
    Vec3 d;
    d.x = s->x - e->x;
    d.y = s->y - e->y;
    d.z = s->z - e->z;
    if (PSVECMag(&d) > 1e-05f) {
        f32 dz;
        f32 dy;
        f32 dx;
        f32 l2;
        f32 t;
        s32 tiny;
        dx = s->x - e->x;
        dy = s->y - e->y;
        dz = s->z - e->z;
        l2 = dx * dx + dy * dy + dz * dz;
        if (l2 < 1e-05f && l2 > -1e-05f) {
            tiny = 1;
        } else {
            tiny = 0;
        }
        if (tiny) {
            t = 0.0f;
        } else {
            f32 v = -(dx * (e->x - o->x) + dy * (e->y - o->y) + dz * (e->z - o->z)) / l2;
            t = v > 1.0f ? 1.0f : (v < 0.0f ? 0.0f : v);
        }
        out->x = d.x * t + e->x;
        out->y = d.y * t + e->y;
        out->z = d.z * t + e->z;
    } else {
        *out = *e;
    }
}

static inline s32 seg_hit(Vec3* a, Vec3* b, Vec3* p, f32 r) {
    Vec3 d;
    Vec3 e;
    Vec3 c;
    f32 len2;
    f32 t;

    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    len2 = d.x * d.x + d.y * d.y + d.z * d.z;
    if (len2 < 1e-05f) {
        e.x = a->x - p->x;
        e.y = a->y - p->y;
        e.z = a->z - p->z;
    } else {
        t = -(d.x * (a->x - p->x) + d.y * (a->y - p->y) + d.z * (a->z - p->z)) / len2;
        if (t >= 1.0f) {
            c = *b;
        } else if (t <= 0.0f) {
            c = *a;
        } else {
            c.x = d.x * t + a->x;
            c.y = d.y * t + a->y;
            c.z = d.z * t + a->z;
        }
        e.x = c.x - p->x;
        e.y = c.y - p->y;
        e.z = c.z - p->z;
    }
    if (e.x * e.x + e.y * e.y + e.z * e.z <= r * r) {
        return 1;
    }
    return 0;
}

s32 collision_TestPointVsSweptSphere(HitCapsule* cap, Vec3* p, f32 scale) {
    return seg_hit(&cap->prev_pos, &cap->pos, p, cap->init.ignore_scale ? cap->init.scale : cap->init.scale * scale);
}

static inline f32 __irA(f32 v) { return v; }
static inline f32 vecLenSq(Vec3* a) { return a->x * a->x + a->y * a->y + a->z * a->z; }
static inline f32 sumOfSquares(f32 dx, f32 dy, f32 dz) { return dx * dx + dy * dy + dz * dz; }
s32 collision_SolveSweptSphereVsSegment(Vec3* a0, Vec3* a1, Vec3* b0, Vec3* b1, Vec3* out, Vec3* out2, f32 ra, f32 rb) {
    f32 A;
    f32 r;
    f32 ww;
    f32 r2;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 len;
    f32 t;
    f32 B2;
    f32 c;
    f32 den;
    f32 s;
    f32 B;
    f32 disc;
    f32 k;
    Vec3 w;
    Vec3 da;
    Vec3 db;
    Vec3 p;
    Vec3 q;
    volatile f32 y;

    r = ra + rb;
    if (a0->x > a1->x) {
        if (a0->x + r < b0->x && a0->x + r < b1->x) return 0;
        if (a1->x - r > b0->x && a1->x - r > b1->x) return 0;
    } else {
        if (a0->x - r > b0->x && a0->x - r > b1->x) return 0;
        if (a1->x + r < b0->x && a1->x + r < b1->x) return 0;
    }
    if (a0->y > a1->y) {
        if (a0->y + r < b0->y && a0->y + r < b1->y) return 0;
        if (a1->y - r > b0->y && a1->y - r > b1->y) return 0;
    } else {
        if (a0->y - r > b0->y && a0->y - r > b1->y) return 0;
        if (a1->y + r < b0->y && a1->y + r < b1->y) return 0;
    }
    if (a0->z > a1->z) {
        if (a0->z + r < b0->z && a0->z + r < b1->z) return 0;
        if (a1->z - r > b0->z && a1->z - r > b1->z) return 0;
    } else {
        if (a0->z - r > b0->z && a0->z - r > b1->z) return 0;
        if (a1->z + r < b0->z && a1->z + r < b1->z) return 0;
    }

    w.x = a0->x - b0->x;
    w.y = a0->y - b0->y;
    w.z = a0->z - b0->z;
    da.x = a1->x - a0->x;
    da.y = a1->y - a0->y;
    da.z = a1->z - a0->z;
    db.x = b1->x - b0->x;
    db.y = b1->y - b0->y;
    db.z = b1->z - b0->z;
    ww = w.x * w.x + w.y * w.y + w.z * w.z;
    A = __irA(da.x * da.x + da.y * da.y + da.z * da.z);
    r2 = r * r;

    if (A < 1e-05f) {
        dx = a0->x - b0->x;
        dy = a0->y - b0->y;
        dz = a0->z - b0->z;
        p = *a0;
    } else {
        t = da.x * w.x + da.y * w.y + da.z * w.z;
        t = -t / A;
        if (t > 1.0f) {
            t = 1.0f;
        } else if (t < 0.0f) {
            t = 0.0f;
        }
        p.x = da.x * t + a0->x;
        p.y = da.y * t + a0->y;
        p.z = da.z * t + a0->z;
        dx = p.x - b0->x;
        dy = p.y - b0->y;
        dz = p.z - b0->z;
    }
    dist = sumOfSquares(dx, dy, dz);

    if (dist < r2) {
        len = PSVECMag(&db);
        if (dist > 0.0f) {
            f64 guess = __frsqrte((f64)dist);
            guess = 0.5 * guess * (3.0 - guess * guess * dist);
            guess = 0.5 * guess * (3.0 - guess * guess * dist);
            guess = 0.5 * guess * (3.0 - guess * guess * dist);
            y = (f32)(dist * guess);
            dist = y;
        }
        if (len < 1e-05f) {
            if (dist < 1e-05f) {
                *out = *b0;
            } else if (rb <= ra) {
                t = rb / dist;
                out->x = dx * t + b0->x;
                out->y = dy * t + b0->y;
                out->z = dz * t + b0->z;
            } else {
                t = -ra / dist;
                out->x = dx * t + p.x;
                out->y = dy * t + p.y;
                out->z = dz * t + p.z;
            }
        } else if (dist + rb <= ra) {
            t = rb / len;
            out->x = db.x * t + b0->x;
            out->y = db.y * t + b0->y;
            out->z = db.z * t + b0->z;
        } else if (dist + ra <= rb) {
            t = -ra / len;
            out->x = db.x * t + p.x;
            out->y = db.y * t + p.y;
            out->z = db.z * t + p.z;
        } else {
            f32 h = 0.5f;
            out->x = dx * h + b0->x;
            out->y = dy * h + b0->y;
            out->z = dz * h + b0->z;
        }
        *out2 = *out;
        return 1;
    }

    {
        f32 ex = da.x - db.x;
        f32 ey = da.y - db.y;
        f32 ez = da.z - db.z;
        if (ex * ex + ey * ey + ez * ez < 1e-05f) return 0;
    }
    B2 = vecLenSq(&db);
    if (A < 1e-05f) {
        q = *a0;
    } else {
        c = da.x * db.x + da.y * db.y + da.z * db.z;
        den = A * B2 - c * c;
        if (den < 1e-05f) return 0;
        s = w.x * da.x + w.y * da.y + w.z * da.z;
        s = -s;
        s = (B2 * s + c * (w.x * db.x + w.y * db.y + w.z * db.z)) / den;
        if (s <= 0.0f) {
            q = *a0;
        } else {
            if (s >= 1.0f) {
                q = *a1;
            } else {
                q.x = da.x * s + a0->x;
                q.y = da.y * s + a0->y;
                q.z = da.z * s + a0->z;
            }
            w.x = q.x - b0->x;
            w.y = q.y - b0->y;
            w.z = q.z - b0->z;
            ww = w.x * w.x + w.y * w.y + w.z * w.z;
        }
    }
    B = w.x * db.x + w.y * db.y + w.z * db.z;
    B = -B;
    disc = B * B - B2 * (ww - r2);
    if (disc < 0.0f) return 0;
    s = sqrtf(disc);
    t = (-B - s) / B2;
    if (t < 0.0f || t > 1.0f) return 0;
    k = ra / r;
    dx = (db.x * t + b0->x) - q.x;
    dy = (db.y * t + b0->y) - q.y;
    dz = (db.z * t + b0->z) - q.z;
    out->x = dx * k + q.x;
    out->y = dy * k + q.y;
    out->z = dz * k + q.z;
    *out2 = *out;
    return 1;
}

static s32 collision_SolveSegmentVsSegmentSweptSphere(Vec3* a0, Vec3* a1, Vec3* b0, Vec3* b1, Vec3* out, Vec3* out2, f32 ra, f32 rb) {
    f32 r;
    f32 A;
    f32 r2;
    Vec3 da;
    Vec3 db;
    f32 dist; f32 dx; f32 dy; f32 dz; 
    f32 t;
    f32 len;
    f32 B;
    f32 disc;
    f32 s;
    f32 k;
    f32 wx; f32 wy; f32 wz; 
    Vec3 d;
    volatile f32 y;

    r = ra + rb;
    if (a0->x > a1->x) {
        if (a0->x + r < b0->x && a0->x + r < b1->x) return 0;
        if (a1->x - r > b0->x && a1->x - r > b1->x) return 0;
    } else {
        if (a0->x - r > b0->x && a0->x - r > b1->x) return 0;
        if (a1->x + r < b0->x && a1->x + r < b1->x) return 0;
    }
    if (a0->y > a1->y) {
        if (a0->y + r < b0->y && a0->y + r < b1->y) return 0;
        if (a1->y - r > b0->y && a1->y - r > b1->y) return 0;
    } else {
        if (a0->y - r > b0->y && a0->y - r > b1->y) return 0;
        if (a1->y + r < b0->y && a1->y + r < b1->y) return 0;
    }
    if (a0->z > a1->z) {
        if (a0->z + r < b0->z && a0->z + r < b1->z) return 0;
        if (a1->z - r > b0->z && a1->z - r > b1->z) return 0;
    } else {
        if (a0->z - r > b0->z && a0->z - r > b1->z) return 0;
        if (a1->z + r < b0->z && a1->z + r < b1->z) return 0;
    }

    dx = a0->x - b0->x;
    dy = a0->y - b0->y;
    dz = a0->z - b0->z;
    da.x = a1->x - a0->x;
    da.y = a1->y - a0->y;
    da.z = a1->z - a0->z;
    db.x = b1->x - b0->x;
    db.y = b1->y - b0->y;
    db.z = b1->z - b0->z;
    r2 = r * r;
    dist = dx * dx + dy * dy + dz * dz;

    if (dist <= r2) {
        if (dist > 0.0f) {
            f64 guess = __frsqrte((f64)dist);
            guess = 0.5 * guess * (3.0 - guess * guess * dist);
            guess = 0.5 * guess * (3.0 - guess * guess * dist);
            guess = 0.5 * guess * (3.0 - guess * guess * dist);
            y = ( f32 ) ( dist * guess ) ;
            dist = y;
        }
        if (dist + rb <= ra) {
            Vec3 v;
            v.x = da.x - db.x;
            v.y = da.y - db.y;
            v.z = da.z - db.z;
            len = PSVECMag(&v);
            if (len < 1e-05f) {
                if (dist < 1e-05f) {
                    *out = *a0;
                } else {
                    t = rb / dist;
                    out->x = dx * t + b0->x;
                    out->y = dy * t + b0->y;
                    out->z = dz * t + b0->z;
                }
            } else {
                t = -rb / len;
                out->x = v.x * t + b0->x;
                out->y = v.y * t + b0->y;
                out->z = v.z * t + b0->z;
            }
        } else if (dist + ra <= rb) {
            Vec3 v;
            v.x = db.x - da.x;
            v.y = db.y - da.y;
            v.z = db.z - da.z;
            len = PSVECMag(&v);
            if (len < 1e-05f) {
                if (dist < 1e-05f) {
                    *out = *a0;
                } else {
                    t = -ra / dist;
                    out->x = dx * t + a0->x;
                    out->y = dy * t + a0->y;
                    out->z = dz * t + a0->z;
                }
            } else {
                t = -ra / len;
                out->x = v.x * t + a0->x;
                out->y = v.y * t + a0->y;
                out->z = v.z * t + a0->z;
            }
        } else if (dist <= ra && dist <= rb) {
            f32 h = 0.5f;
            out->x = dx * h + a0->x;
            out->y = dy * h + a0->y;
            out->z = dz * h + a0->z;
        } else if (ra > rb) {
            t = rb / dist;
            out->x = dx * t + b0->x;
            out->y = dy * t + b0->y;
            out->z = dz * t + b0->z;
        } else {
            t = -ra / dist;
            out->x = dx * t + a0->x;
            out->y = dy * t + a0->y;
            out->z = dz * t + a0->z;
        }
        *out2 = *out;
        return 1;
    }

    wx = da.x - db.x;
    wy = da.y - db.y;
    wz = da.z - db.z;
    A = sumOfSquares(wx, wy, wz);
    if (A < 1e-05f) return 0;
    B = dx * wx + dy * wy + dz * wz;
    disc = B * B - A * (dist - r2);
    if (disc < 0.0f) return 0;
    s = sqrtf(disc);
    t = (-B - s) / A;
    if (t < 0.0f || t > 1.0f) return 0;
    k = ra / r;
    d.x = (db.x * t + b0->x) - (da.x * t + a0->x);
    d.y = (db.y * t + b0->y) - (da.y * t + a0->y);
    d.z = (db.z * t + b0->z) - (da.z * t + a0->z);
    out->x = d.x * k + a0->x;
    out->y = d.y * k + a0->y;
    out->z = d.z * k + a0->z;
    *out2 = *out;
    return 1;
}

s32 collision_ResolveTwoObjectSegments(HitCapsule* a, HitCapsule* b, f32 x, f32 y) {
    HitCapsule* tmp;
    f32 r;
    if (a->init.ignore_scale) {
        r = a->init.scale;
    } else {
        r = a->init.scale * x;
    }
    a->radius = r;
    if (b->init.ignore_scale) {
        r = b->init.scale;
    } else {
        r = b->init.scale * y;
    }
    b->radius = r;
    if (a->init.bone_capsule || b->init.bone_capsule) {
        if (a->init.bone_capsule) {
            tmp = a;
            a = b;
            b = tmp;
        }
        return collision_SolveSweptSphereVsSegment(&b->prev_pos, &b->pos, &a->prev_pos, &a->pos, &b->coll_pos, &a->coll_pos, b->radius, a->radius);
    } else {
        return collision_SolveSegmentVsSegmentSweptSphere(&b->prev_pos, &b->pos, &a->prev_pos, &a->pos, &b->coll_pos, &a->coll_pos, b->radius, a->radius);
    }
}

static inline s32 check(HitCapsule* a, HitResult* b) {
    Vec3 v1;
    Vec3 v2;
    Vec3 d;
    f32 m;

    if (-1.0f != a->init.min_rel_speed && !a->init.bone_capsule) {
        collision_GetObjectSweepDelta(a, 0, &v1);
        collision_GetSegmentEntrySweepDelta(b, 0, &v2);
        d.x = v1.x - v2.x;
        d.y = v1.y - v2.y;
        d.z = v1.z - v2.z;
        if (PSVECMag(&d) < a->init.min_rel_speed) {
            return 0;
        }
        m = PSVECMag(&v1);
        if (PSVECMag(&v2) > m &&
            v1.x * v2.x + v1.y * v2.y + v1.z * v2.z > 0.0f)
        {
            return 0;
        }
    }
    return 1;
}

s32 collision_ResolveObjectVsEntry(HitCapsule* a, HitResult* b, s32 flag) {
    s32 ret;

    if (b->state != 2) {
        if (flag) {
            f32 h = 0.5f;
            f32 x = b->prev_pos.x + b->pos.x;
            f32 y = b->prev_pos.y + b->pos.y;
            f32 z = b->prev_pos.z + b->pos.z;
            a->coll_pos.x = x * h;
            a->coll_pos.y = y * h;
            a->coll_pos.z = z * h;
            b->coll_pos = a->coll_pos;
            ret = 1;
        } else if (!check(a, b) || (a->init.bone_capsule && b->desc.bone_capsule)) {
            ret = 0;
        } else if (a->init.bone_capsule) {
            ret = collision_SolveSweptSphereVsSegment(&a->prev_pos, &a->pos, &b->prev_pos, &b->pos, &a->coll_pos, &b->coll_pos, a->radius, b->radius);
        } else if (b->desc.bone_capsule) {
            ret = collision_SolveSweptSphereVsSegment(&b->prev_pos, &b->pos, &a->prev_pos, &a->pos, &b->coll_pos, &a->coll_pos, b->radius, a->radius);
        } else {
            ret = collision_SolveSegmentVsSegmentSweptSphere(&a->prev_pos, &a->pos, &b->prev_pos, &b->pos, &a->coll_pos, &b->coll_pos, a->radius, b->radius);
        }
    } else {
        ret = 0;
    }
    return ret;
}

s32 collision_ResolveObjectVsSegmentEntry(HitCapsule* a, HitResult* b) {
    if (!a->init.bone_capsule || !b->desc.bone_capsule) {
        if (a->init.bone_capsule) {
            return collision_SolveSweptSphereVsSegment(&a->prev_pos, &a->pos, &b->prev_pos, &b->pos, &a->coll_pos, &b->coll_pos, a->radius, b->radius);
        } else if (b->desc.bone_capsule) {
            return collision_SolveSweptSphereVsSegment(&b->prev_pos, &b->pos, &a->prev_pos, &a->pos, &b->coll_pos, &a->coll_pos, b->radius, a->radius);
        } else {
            return collision_SolveSegmentVsSegmentSweptSphere(&a->prev_pos, &a->pos, &b->prev_pos, &b->pos, &a->coll_pos, &b->coll_pos, a->radius, b->radius);
        }
    }
    return 0;
}

void collision_UpdateSegmentEntryEndpoints(HitResult* r) {
    JObj_GetWorldPosition(r->bone, &r->desc.offset, &r->pos);
    if (r->desc.bone_capsule) {
        JObj_GetWorldPosition(r->bone, NULL, &r->prev_pos);
    } else {
        r->prev_pos = r->pos;
    }
}

void collision_InitSegmentEntryFromDesc(HitResult* r, HitDesc* desc, HSD_JObj* bone) {
    r->bone = bone;
    r->desc = *desc;
}

void collision_SetSegmentEntryState(HitResult* r, s32 state) {
    r->state = state;
    collision_UpdateSegmentEntryEndpoints(r);
}

void collision_UpdateSegmentEntryRadiusAndPoints(HitResult* r, f32 scale) {
    if (r->desc.bone_capsule) {
        JObj_GetWorldPosition(r->bone, NULL, &r->prev_pos);
    } else {
        r->prev_pos = r->pos;
    }
    JObj_GetWorldPosition(r->bone, &r->desc.offset, &r->pos);
    r->radius = r->desc.size * scale;
}

void Hit_SetInactive(HitCapsule* hit) {
    hit->state = 0;
}

void Hit_SetActive(HitCapsule* hit) {
    hit->state = 1;
}

void collision_ClearContactSlots(HitCapsule* hit) {
    u32 i;
    for (i = 0; i < 12; i++) {
        hit->victims[i].victim = NULL;
    }
    hit->next_slot = 0;
}

void collision_CopyContactSlots(HitCapsule* src, HitCapsule* dst) {
    HitVictim* sv = src->victims;
    HitVictim* dv = dst->victims;
    u32 i;
    for (i = 0; i < 12; i++) {
        dv[i] = sv[i];
    }
    dst->next_slot = src->next_slot;
}

s32 collision_ContactSlotsTouchObject(HitCapsule* c, s32 type, void* victim) {
    u32 i;
    s32 idx;
    for (i = 0; i < 12; i++) {
        if (c->victims[i].victim == victim) {
            c->victims[i].timer = c->init.rehit_frames;
            return 0;
        }
    }
    for (i = 0; i < 12; i++) {
        if (c->victims[i].victim == NULL) {
            break;
        }
    }
    if (i == 12) {
        idx = c->next_slot;
    } else {
        idx = i;
    }
    c->victims[idx].victim = victim;
    c->victims[idx].timer = c->init.rehit_frames;
    if (i == 12) {
        c->next_slot += 1;
        if (c->next_slot >= 12) {
            c->next_slot = 0;
        }
    }
    return 1;
}

void collision_ContactSlotsRemoveObject(HitCapsule* hit, void* victim) {
    s32 i;
    for (i = 0; i < 12; i++) {
        if (hit->victims[i].victim == victim) {
            hit->victims[i].victim = NULL;
        }
    }
}

void collision_ContactSlotsTickLifetimes(HitCapsule* hit) {
    s32 i;
    if (hit->state == 0) {
        return;
    }
    for (i = 0; i < 12; i++) {
        if (hit->victims[i].victim != NULL && hit->victims[i].timer != 0) {
            hit->victims[i].timer--;
            if (hit->victims[i].timer == 0) {
                hit->victims[i].victim = NULL;
            }
        }
    }
}

void Trigger_ClearParameterStruct(HitInit* init) {
    memset(init, 0, sizeof(HitInit));
}

void collision_ActivateMotionDesc(HitCapsule* hit, HitInit* init, HSD_JObj* jobj) {
    hit->state = 1;
    if (init != NULL) {
        collision_InitMotionDesc(hit, init, jobj);
    }
}

void collision_InitMotionDesc(HitCapsule* hit, HitInit* init, HSD_JObj* jobj) {
    hit->jobj = jobj;
    hit->init = *init;
}

static inline void getOffset(HitCapsule* hit, Vec3* ofs, f32 scale) {
    if (hit->init.ignore_scale) {
        vecScale(ofs, &hit->init.offset, 1.0f / scale);
    } else {
        *ofs = hit->init.offset;
    }
}

void collision_UpdateMotionDescFromModel(HitCapsule* hit, f32 scale) {
    Vec3 ofs;

    if (hit->state == 0) {
        return;
    }
    hit->radius = hit->init.ignore_scale ? hit->init.scale : hit->init.scale * scale;
    switch (hit->state) {
    case 1:
        getOffset(hit, &ofs, scale);
        JObj_GetWorldPosition(hit->jobj, &ofs, &hit->pos);
        if (hit->init.bone_capsule) {
            JObj_GetWorldPosition(hit->jobj, NULL, &hit->prev_pos);
        } else {
            hit->prev_pos = hit->pos;
        }
        hit->state = 2;
        break;
    case 2:
        hit->state = 3;
    case 3:
        getOffset(hit, &ofs, scale);
        if (hit->init.bone_capsule) {
            JObj_GetWorldPosition(hit->jobj, NULL, &hit->prev_pos);
        } else {
            hit->prev_pos = hit->pos;
        }
        JObj_GetWorldPosition(hit->jobj, &ofs, &hit->pos);
        break;
    }
}

void collision_UpdateMotionDescFromPoint(HitCapsule* hit, Vec3* pos, f32 scale) {
    if (hit->state == 0) {
        return;
    }
    hit->radius = hit->init.scale * scale;
    switch (hit->state) {
    case 1:
        hit->pos = *pos;
        hit->prev_pos = hit->pos;
        hit->state = 2;
        break;
    case 2:
        hit->state = 3;
    case 3:
        hit->prev_pos = hit->pos;
        hit->pos = *pos;
        break;
    }
}

BOOL collision_HasContactSlotObject(void* victim, HitCapsule* hit) {
    u32 i;
    HitVictim* v = hit->victims;
    for (i = 0; i < 12; i++) {
        if (v[i].victim == victim) {
            break;
        }
    }
    if (i == 12) {
        return FALSE;
    }
    return TRUE;
}

void collision_GetObjectSweepDelta(HitCapsule* hit, HitSweep* sweep, Vec3* out) {
    if (hit->init.bone_capsule) {
        out->z = 0.0f;
        out->y = 0.0f;
        out->x = 0.0f;
        return;
    }
    if (sweep != NULL) {
        out->x = sweep->cur.x - sweep->prev.x;
        out->y = sweep->cur.y - sweep->prev.y;
        out->z = sweep->cur.z - sweep->prev.z;
        return;
    }
    out->x = hit->pos.x - hit->prev_pos.x;
    out->y = hit->pos.y - hit->prev_pos.y;
    out->z = hit->pos.z - hit->prev_pos.z;
}

void collision_GetSegmentEntrySweepDelta(HitResult* hurt, HitSweep* sweep, Vec3* out) {
    if (hurt->desc.bone_capsule) {
        out->z = 0.0f;
        out->y = 0.0f;
        out->x = 0.0f;
        return;
    }
    if (sweep != NULL) {
        out->x = sweep->cur.x - sweep->prev.x;
        out->y = sweep->cur.y - sweep->prev.y;
        out->z = sweep->cur.z - sweep->prev.z;
        return;
    }
    out->x = hurt->pos.x - hurt->prev_pos.x;
    out->y = hurt->pos.y - hurt->prev_pos.y;
    out->z = hurt->pos.z - hurt->prev_pos.z;
}

s32 collision_ComputeSweptContactNormal(HitCapsule* p, HitSweep* pa, HitResult* q, HitSweep* qa, Vec3* out) {
    Vec3 v44;
    Vec3 v38;
    Vec3 a2c;
    Vec3 a20;
    f32 m1;
    f32 m2;
    f32 az;

    az = 0.0f;
    if (p->init.push_out != az) {
        f32 ay;
        f32 ax;
        f32 bx;
        f32 by;
        f32 bz;
        if (p->init.bone_capsule) {
            ax = ay = az;
        } else if (pa != NULL) {
            ax = pa->cur.x - pa->prev.x;
            ay = pa->cur.y - pa->prev.y;
            az = pa->cur.z - pa->prev.z;
        } else {
            ax = p->pos.x - p->prev_pos.x;
            ay = p->pos.y - p->prev_pos.y;
            az = p->pos.z - p->prev_pos.z;
        }
        if (q->desc.bone_capsule) {
            bx = by = bz = 0.0f;
        } else if (qa != NULL) {
            bx = qa->cur.x - qa->prev.x;
            by = qa->cur.y - qa->prev.y;
            bz = qa->cur.z - qa->prev.z;
        } else {
            bx = q->pos.x - q->prev_pos.x;
            by = q->pos.y - q->prev_pos.y;
            bz = q->pos.z - q->prev_pos.z;
        }
        v44.x = ax - bx;
        v44.y = ay - by;
        v44.z = az - bz;
        m1 = PSVECMag(&v44);
        if (m1 > 1e-05f) {
            f32 k = 1.0f / m1;
            v44.x *= k;
            v44.y *= k;
            v44.z *= k;
        } else {
            m1 = 0.0f;
        }
    } else {
        m1 = 0.0f;
    }
    if (p->init.bone_capsule) {
        segPoint(&a2c, &p->pos, &p->prev_pos, &q->prev_pos);
    } else {
        a2c = p->prev_pos;
    }
    if (q->desc.bone_capsule) {
        segPoint(&a20, &q->pos, &q->prev_pos, &p->prev_pos);
    } else {
        a20 = q->prev_pos;
    }
    v38.x = a20.x - a2c.x;
    v38.y = a20.y - a2c.y;
    v38.z = a20.z - a2c.z;
    m2 = PSVECMag(&v38);
    if (m2 > 1e-05f) {
        f32 k = 1.0f / m2;
        v38.x *= k;
        v38.y *= k;
        v38.z *= k;
    } else {
        m2 = 0.0f;
    }
    if (m1) {
        if (!m2 || p->init.push_out >= 1.0f) {
            *out = v44;
        } else {
            lbvector_Slerp(&v38, &v44, p->init.push_out, out);
        }
    } else if (m2) {
        *out = v38;
    } else {
        return 0;
    }
    return 1;
}

void collision_BlendContactNormalsByWeight(HitCapsule* p, Vec3* a, Vec3* b, Vec3* out) {
    f32 t = p->init.weight;
    if (t) {
        if (t < 1.0f) {
            lbvector_Slerp(a, b, t, out);
        } else {
            *out = *b;
        }
    } else {
        *out = *a;
    }
}

f32 collision_CalcDamageAmount(HitCapsule* a, HitSweep* as, HitResult* d, HitSweep* ds) {
    f32 result = a->init.amount;

    if (a->init.amount_scale) {
        Vec3 dv;
        Vec3 g;
        Vec3 v;

        collision_GetObjectSweepDelta(a, as, &dv);

        collision_GetSegmentEntrySweepDelta(d, ds, &g);

        v.x = dv.x - g.x;
        v.y = dv.y - g.y;
        v.z = dv.z - g.z;
        result += a->init.amount_scale * PSVECMag(&v);
    }
    return result;
}

f32 getDamageDealt(HitCapsule* a, HitSweep* as, HitResult* d, HitSweep* ds) {
    f32 dmg;
    Vec3 va;
    Vec3 vd;
    Vec3 v;

    dmg = a->init.damage;
    if (a->init.damage_scale) {
        collision_GetObjectSweepDelta(a, as, &va);
        collision_GetSegmentEntrySweepDelta(d, ds, &vd);
        v.x = va.x - vd.x;
        v.y = va.y - vd.y;
        v.z = va.z - vd.z;
        dmg += a->init.damage_scale * PSVECMag(&v);
        if (dmg < 1.0f) {
            dmg = 1.0f;
        }
    }
    return dmg;
}

f32 collision_CalcClashDamage(HitCapsule* a, HitSweep* as, HitCapsule* d, HitSweep* ds) {
    f32 dmg;
    Vec3 va;
    Vec3 vd;
    Vec3 v;

    dmg = a->init.damage;
    if (a->init.damage_scale) {
        collision_GetObjectSweepDelta(a, as, &va);
        collision_GetObjectSweepDelta(d, ds, &vd);
        v.x = va.x - vd.x;
        v.y = va.y - vd.y;
        v.z = va.z - vd.z;
        dmg += a->init.damage_scale * PSVECMag(&v);
        if (dmg < 1.0f) {
            dmg = 1.0f;
        }
    }
    return dmg;
}
