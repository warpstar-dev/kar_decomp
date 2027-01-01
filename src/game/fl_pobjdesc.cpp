/* The display-list vertex decoder of the collision builders: the decoded vertex (PObjDescVertex, Vtx), the triangle (Face) and the
 * FaceVector a PObjDesc chain is decoded into. */
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSFastCast.h"
#include "msl/stdlib.h"
#include "msl/float.h"
#include "game/heap.h"
#include "game/kar_cpp.h"
#include "game/kar_vector.h"
#include "game/pobjdesc.h"
#include "game/fl_jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/pobj.h"

static inline s32 getComponentCount(const HSD_VtxDescList* d) { return d->comp_cnt == 0 ? 3 : 4; }
static inline f32* __ir56(f32* v) { return v; }

static inline void __bi1(s32 i, s32 n, f32* dst, s32 idx, const HSD_VtxDescList* d) {
    f32* src;
    src = __ir56((f32*)d->vertex);
            for (i = 0; i < n; i++) {
                dst[i] = src[idx * n + i];
            }
}
PObjDescVertex::PObjDescVertex(const HSD_VtxDescList* d, const u8** pp, VtxMask mask) : flags(0), desc(d), dl_addr(*pp)
{
    s32 i;
    s32 n;
    f32* dst;
    s32 attr;
    s32 idx;
    
    u8* cd;
    u32 bit;
    u32 m;

    OSInitFastCast();
    nrm.x = nrm.y = nrm.z = 0.0f;
    pos.x = pos.y = pos.z = 0.0f;
    for (i = 0; i < 8; i++) {
        tex[i].s = tex[i].t = 0.0f;
    }
    for (i = 0; i < 2; i++) {
        clr[i].c[0] = clr[i].c[1] = clr[i].c[2] = clr[i].c[3] = 0;
    }
    for (; d->attr != 0xFF; d++) {
        if (d->attr_type == 3) {
            const u8* p = *pp;
            idx = (p[0] << 8) | p[1];
            *pp = p + 2;
        } else {
            idx = *(*pp)++;
        }
        attr = d->attr;
        if (attr == 0xB || attr == 0xC) {
            bit = 0xB; if (attr == 0xB) bit = 0xA; bit &= 0xFFF;
            m = mask.bits;
            m &= bit;
            if (!m) {
                continue;
            }
            flags |= bit;
            n = getComponentCount(d);
            cd = clr[d->attr != 0xB].c;
            for (i = 0; i < n; i++) {
                cd[i] = ((u8*)d->vertex)[i];
            }
            continue;
        } else if (attr == 9) {
            if (!(mask.bits & 1)) {
                continue;
            }
            dst = &pos.x;
            n = d->comp_cnt == 0 ? 2 : 3;
        } else if (attr == 0xA) {
            if (!(mask.bits & 2)) {
                continue;
            }
            flags |= 1;
            dst = &nrm.x;
            n = 3;
        } else if (attr >= 0xD && attr <= 0x14) {
            bit = 2 << (attr - 0xD); bit &= 0xFFF;
            m = mask.bits;
            m &= bit;
            if (!m) {
                continue;
            }
            flags |= bit;
            dst = &tex[attr - 0xD].s;
            n = d->comp_cnt == 0 ? 1 : 2;
        }
        if (d->comp_type == 0) {
            FL_ReadVertexByte(dst, n, (s8*)d->vertex, idx, d->frac);
        } else if (d->comp_type == 1) {
            FL_ReadVertexUByte(dst, n, (u8*)d->vertex, idx, d->frac);
        } else if (d->comp_type == 2) {
            FL_ReadVertexUShort(dst, n, (u16*)d->vertex, idx, d->frac);
        } else if (d->comp_type == 3) {
            FL_ReadVertexShort(dst, n, (s16*)d->vertex, idx, d->frac);
        } else if (d->comp_type == 4) {
            __bi1(i, n, dst, idx, d);
        }
    }
}

/* Newell's method, in double precision; a degenerate face (two equal corner positions) gets a zero normal */
static inline f64 sqrt_d(f64 x)
{
    if (x > 0.0) {
        f64 guess = __frsqrte(x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        return x * guess;
    } else if (x == 0.0) {
        return 0.0;
    } else if (x) {
        return NAN;
    }
    return HUGE_VALF;
}

static inline u8 samePos(const Vtx* p, const Vtx* q)
{
    u8 r = 0;
    if (p->pos.x == q->pos.x && p->pos.y == q->pos.y && p->pos.z == q->pos.z) {
        r = 1;
    }
    return r;
}

Face::Face(const Vtx* a, const Vtx* b, const Vtx* c)
{
    u32 i;
    f64 nx, ny, nz;

    v[0] = *a;
    v[1] = *b;
    v[2] = *c;
    if (!samePos(a, b) && !samePos(b, c) && !samePos(c, a)) {
        f64 len, inv;
        nz = ny = nx = 0.0;
        for (i = 0; i < 3; i++) {
            PObjDescVertex* p = &v[i];
            PObjDescVertex* q = &v[(i + 1) % 3];
            f64 px = p->pos.x;
            f64 py = p->pos.y;
            f64 pz = p->pos.z;
            f64 qx = q->pos.x;
            f64 qy = q->pos.y;
            f64 qz = q->pos.z;
            nx += py * qz - pz * qy;
            ny += pz * qx - px * qz;
            nz += px * qy - py * qx;
        }
        len = nx * nx + ny * ny + nz * nz;
        len = sqrt_d(len);
        inv = 1.0 / len;
        if (inv > 0.0) {
            nx *= inv;
            ny *= inv;
            nz *= inv;
            n.x = nx;
            n.y = ny;
            n.z = nz;
        } else {
            n.x = 0.0f;
            n.y = 0.0f;
            n.z = 0.0f;
        }
    } else {
        n.x = 0.0f;
        n.y = 0.0f;
        n.z = 0.0f;
    }
}

static inline u8 vecEq(const Vec3* a, const Vec3* b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* Finds an edge shared by triangles a and b (a's edge ea..ea+1 runs opposite to b's edge eb..eb+1). */
extern "C" u8 Face_FindSharedEdge(Face* a, Face* b, u8* ea, u8* eb)
{
    for (*ea = 0; *ea < 3; (*ea)++) {
        for (*eb = 0; *eb < 3; (*eb)++) {
            if (vecEq(&a->v[*ea].pos, &b->v[(*eb + 1) % 3].pos) != 0 &&
                vecEq(&a->v[(*ea + 1) % 3].pos, &b->v[*eb].pos) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/*
 * decode a chain of GX display lists into faces
 * (triangle strips 0x98, quads 0x80, triangles 0x90), dropping faces whose
 * normal is degenerate.
 */

/* a face whose normal is not degenerate */
static inline bool valid(const Face* f) { return !(PSVECMag(&f->n) <= 0.0f); }

FaceVector::FaceVector(HSD_PObjDesc* pobj)
{
    {
        Vector<Face> faces;
        {
            HeapGuard g;
            for (; pobj != NULL; pobj = pobj->next) {
                const u8* p = pobj->display;
                const HSD_VtxDescList* d = pobj->verts;
                while (*p != 0) {
                    s32 i;
                    kar::auto_ptr<Face> face;
                    kar::auto_ptr<Vtx> a;
                    kar::auto_ptr<Vtx> b;
                    kar::auto_ptr<Vtx> c;
                    s32 op = p[0];
                    s32 n = (p[1] << 8) | p[2];
                    p += 3;
                    if (op == 0x98) {
                        b = kar::auto_ptr<Vtx>(new Vtx(d, &p));
                        c = kar::auto_ptr<Vtx>(new Vtx(d, &p));
                        s32 m = n - 2;
                        for (i = 0; i < m; i++) {
                            if (i % 2) {
                                b = c;
                            } else {
                                a = c;
                            }
                            c = kar::auto_ptr<Vtx>(new Vtx(d, &p));
                            face = kar::auto_ptr<Face>(new Face(a.get(), b.get(), c.get()));
                            if (valid(face.get())) {
                                faces.push_back(*face);
                            }
                        }
                    } else if (op == 0x80) {
                        for (i = 0; i < n / 4; i++) {
                            a = kar::auto_ptr<Vtx>(new Vtx(d, &p));
                            b = kar::auto_ptr<Vtx>(new Vtx(d, &p));
                            c = kar::auto_ptr<Vtx>(new Vtx(d, &p));
                            face = kar::auto_ptr<Face>(new Face(a.get(), c.get(), b.get()));
                            if (valid(face.get())) {
                                faces.push_back(*face);
                            }
                            b = kar::auto_ptr<Vtx>(new Vtx(d, &p));
                            face = kar::auto_ptr<Face>(new Face(a.get(), b.get(), c.get()));
                            if (valid(face.get())) {
                                faces.push_back(*face);
                            }
                        }
                    } else if (op == 0x90) {
                        for (i = 0; i < n / 3; i++) {
                            a = kar::auto_ptr<Vtx>(new Vtx(d, &p));
                            b = kar::auto_ptr<Vtx>(new Vtx(d, &p));
                            c = kar::auto_ptr<Vtx>(new Vtx(d, &p));
                            face = kar::auto_ptr<Face>(new Face(b.get(), a.get(), c.get()));
                            if (valid(face.get())) {
                                faces.push_back(*face);
                            }
                        }
                    } else {
                        OSReport("Unknown primitive type.\n");
                    }
                }
            }
        }
        reserve(faces.size);
        assign(faces.begin(), faces.end());
    }
}

extern "C" void FL_ReadVertexShort(f32* out, s32 n, s16* base, s32 idx, s32 shift)
{
    s32 i;
    s32 j = idx * n;
    for (i = 0; i < n; i++) {
        s16 v = base[j++];
        *out++ = OSs16tof32(&v) / (f32)(1 << shift);
    }
}

extern "C" void FL_ReadVertexUShort(f32* out, s32 n, u16* base, s32 idx, s32 shift)
{
    s32 i;
    s32 j = idx * n;
    for (i = 0; i < n; i++) {
        u16 v = base[j++];
        *out++ = OSu16tof32(&v) / (f32)(1 << shift);
    }
}

extern "C" void FL_ReadVertexUByte(f32* out, s32 n, u8* base, s32 idx, s32 shift)
{
    s32 i;
    u8* src = base + idx * n;
    for (i = 0; i < n; i++) {
        u8 v = *src++;
        *out++ = OSu8tof32(&v) / (f32)(1 << shift);
    }
}

extern "C" void FL_ReadVertexByte(f32* out, s32 n, s8* base, s32 idx, s32 shift)
{
    s32 i;
    s8* src = base + idx * n;
    for (i = 0; i < n; i++) {
        s8 v = *src++;
        *out++ = OSs8tof32(&v) / (f32)(1 << shift);
    }
}
