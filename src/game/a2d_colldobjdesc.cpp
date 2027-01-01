/*
 * The collision triangles: the debug triangle draw, the CollDObjDesc builder, the segment query (T_80385FA0's ctor), the
 * SharedCollDObjDesc handles, then the compiler's instances of vector<Tri>, list<Reference>, list<Edge> and list<Vert*>
 * (msl/vector_t.h, msl/list_t.h) and the static init of the handles' list.
 * inline_depth: allocator<Reference>::construct is a call in list<Reference>::insert, the one of the smaller elements is
 * inlined.
 */
#pragma inline_depth(6)
#define VECTOR_DIRECT_DTOR
#include "types.h"
#include "game/heap.h"
#include "game/kar_vec.h"
#include "dolphin/gx.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/pobj.h"
#include "game/kar_vector.h"
#include "game/kar_cpp.h"
#include "game/pobjdesc.h"
#include "game/colldobjdesc.h"

/* the zeroing corner type of game/collbox.h's Box and Vert */

Vert::Vert() {}

inline Vec operator*(Vec a, const f32& s) { PSVECScale(&a, &a, s); return a; }
inline Vec operator*(const f32& s, Vec a) { PSVECScale(&a, &a, s); return a; }
inline Vec operator+(Vec a, const Vec3& b) { PSVECAdd(&a, &b, &a); return a; }
inline Vec operator-(Vec a, const Vec3& b) { PSVECSubtract(&a, &b, &a); return a; }
inline Vec Cross(Vec a, const Vec3& b) { PSVECCrossProduct(&a, &b, &a); return a; }
inline f32 Dot(const Vec3& a, const Vec3& b) { return PSVECDotProduct(&a, &b); }

static inline Vec3& operator+=(Vec3& a, const Vec3& b) { PSVECAdd(&a, &b, &a); return a; }
static inline Vec Scaled(Vec v, f32 s) {
    PSVECScale(&v, &v, s);
    return v;
}
static inline bool operator==(const Vec3& a, const Vec3& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
static inline Vec operator^(Vec a, const Vec3& b) { PSVECCrossProduct(&a, &b, &a); return a; }
static inline f32 dot(Vec a, const Vec3& b) { return PSVECDotProduct(&a, &b); }

/* vertex i from a face corner: its position, the corner's descriptor words, both edge flags clear */
inline void setVert(Tri* t, int i, const PObjDescVertex* sp)
{
    f32 z;
    f32 y;
    const u8* b;
    const HSD_VtxDescList* a;
    Vert* d;
    d = &t->v[i];
    y = sp->pos.y;
    z = sp->pos.z;
    a = sp->desc;
    b = sp->dl_addr;
    d->p.x = sp->pos.x;
    d->p.y = y;
    d->p.z = z;
    d->desc = a;
    d->dl_addr = b;
    d->edge = d->corner = 0;
}
inline Tri::Tri(const Face& face) : n(face.n)
{
    int i;

    for (i = 0; i < 3; i++) {
        setVert(this, i, &face.v[i]);
        Box_AddPoint(&box, &v[i].p);
    }
}

#define GXWGFifo (*(volatile f32*)0xCC008000)

static inline void setColor(u8 r, u8 g, u8 b, u8 a) {
    GXColor c;
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;
    GXSetTevColor(1, c);
}

/* the outline of one triangle, the corners pushed out along the normal */
void Tri::DrawTri() const {
    GXColor color;
    u32 i;

    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xFF, 0x100, 0xFF);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetTevColorIn(0, 0xF, 0xF, 0xC, 2);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 7, 7, 7, 1);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    setColor(0xFF, 0xFF, 0, 0xFF);
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetLineWidth(8, 0);
    GXBegin(0xB0, 0, 4);
    f32 cz;
    f32 cy;
    f32 cx;
    cx = n.x;
    cy = n.y;
    cz = n.z;
    for (i = 0; i < 4; i++) {
        Vec p(v[i % 3].p);
        p += Scaled(Vec(cx, cy, cz), 0.0f);
        GXWGFifo = p.x;
        GXWGFifo = p.y;
        GXWGFifo = p.z;
    }
}

typedef std::list<Edge> EdgeList;
typedef std::list<Vert*> VertList;

/* the same edge, run the other way */
static inline bool twin(const Edge& e, const Edge& c) { return e.a->p == c.b->p && e.b->p == c.a->p; }

/* the two faces of an edge fold (a convex edge) */
static inline bool isFold(const Edge& e, Edge c)
{
    Vec d = e.b->p - e.a->p;
    return dot((d ^ *c.n) ^ (d ^ *e.n), d) < 0.0f;
}

/* the triangles of a DObj's faces with their bounds; then the outline: every open or folded edge marks its first vertex, and
 * the first vertex at each such position is a corner the segment query tests on its own */
CollDObjDesc::CollDObjDesc(HSD_DObjDesc* s) : src(s)
{
    FaceVector* m;
    u32 i;
    Tri* t;
    u32 k;
    {
        HeapGuard g;
        m = new (operator new(sizeof(FaceVector))) FaceVector(s->pobjdesc);
    }
    tris.reserve(m->size);
    tris.assign(m->begin(), m->end());
    delete m;
    for (i = 0; i < tris.size; i++) {
        Box_Merge(&box, &tris.data[i].box);
    }
    {
        HeapGuard g;
        EdgeList open;
        VertList border;
        const VertList& corners = border;
        EdgeList::iterator openEnd = open.end();
        for (i = 0; i < tris.size; i++) {
            t = &tris[i];
            for (k = 0; k < 3; k++) {
                Edge cur(&t->v[k], &t->v[(k + 1) % 3], &t->n);
                EdgeList::iterator it = open.begin();
                while (it != openEnd && !twin(*it, cur)) {
                    ++it;
                }
                if (it != openEnd) {
                    if (isFold(*it, cur)) {
                        cur.a->edge = 1;
                        Vert* va = cur.a;
                        std::__list_node_base* n = corners.begin().ptr_;
                        while (n != border.end().ptr_ && !((*VertList::iterator(n))->p == va->p)) {
                            n = n->next_;
                        }
                        if (n == border.end().ptr_) {
                            va->corner = 1;
                            border.push_back(va);
                        }
                    }
                    open.erase(it);
                } else {
                    open.push_back(cur);
                }
            }
        }
        for (EdgeList::iterator e = open.begin(); e != openEnd; ++e) {
            e->a->edge = 1;
            Vert* vb = e->a;
            std::__list_node_base* n = corners.begin().ptr_;
            while (n != border.end().ptr_ && !((*VertList::iterator(n))->p == vb->p)) {
                n = n->next_;
            }
            if (n == border.end().ptr_) {
                vb->corner = 1;
                border.push_back(vb);
            }
        }
    }
}

/* CollDObjDesc's debug draw: every triangle's outline */
extern "C" void CollDObjDesc_DrawTris(const CollDObjDesc& desc)
{
    kar::for_each(desc.tris.data, desc.tris.data + desc.tris.size, kar::mem_fun_ref(&Tri::DrawTri));
}

inline f32 Sqrt(f32 x) {
    if (x > 0.0f) {
        f64 g = __frsqrte(x);
        g = 0.5 * g * (3.0 - x * (g * g));
        g = 0.5 * g * (3.0 - x * (g * g));
        g = 0.5 * g * (3.0 - x * (g * g));
        volatile f32 y = x * g;
        return y;
    }
    return x;
}

T_80385FA0::T_80385FA0(const CollDObjDesc& mesh, const Vec& start, const Vec& end, f32 r)
    : tri(0)
{
    Vec dir;
    pos = end;
    dir = pos - start;
    f32 a;
    f32 tt;
    f32 zero;
    f32 rr;
    f32 len;
    f32 m = PSVECMag(&dir);
    if (0.0f == (len = m)) {
        return;
    }
    PSVECScale(&dir, &dir, 1.0f / m);
    Box box;
    Box_AddPoint(Box_AddPoint(&box, &start), &pos);
    Box_Expand(&box, r);
    if (!Box_Overlaps(&mesh.box, &box)) {
        return;
    }
    rr = r * r;
    const Vector<Tri>& tris = mesh.tris;
    for (u32 i = 0; i < tris.size; i++) {
        const Tri* t = &tris[i];
        if (!Box_Overlaps(&t->box, &box)) continue;
        const Vec3* n = &t->n;
        const Vec3* v[3];
        Vec hit;
        v[0] = &t->v[0].p;
        v[1] = &t->v[1].p;
        v[2] = &t->v[2].p;
        f32 d0 = Dot(*n, start);
        f32 d1 = Dot(*n, pos);
        f32 pl = r + Dot(*n, *v[0]);
        if (d0 < d1) continue;
        if (d0 >= pl - 0.1f && pl >= d1) {
            if (d0 > pl) {
                hit = start + dir * len * ((d0 - pl) / (d0 - d1));
            } else {
                hit = *n * (pl - d0) + start;
            }
            if (Dot(hit - *v[0], Cross(*n, *v[1] - *v[0])) >= 0.0f &&
                Dot(hit - *v[1], Cross(*n, *v[2] - *v[1])) >= 0.0f &&
                Dot(hit - *v[2], Cross(*n, *v[0] - *v[2])) >= 0.0f) {
                tri = t;
                pos = hit;
                nrm.x = n->x;
                nrm.y = n->y;
                nrm.z = n->z;
                kind = 0;
                len = PSVECMag(&(pos - start));
                continue;
            }
        }
        zero = 0.0f;
        if (r <= zero) continue;
        u32 j;
        for (j = 0; j < 3; j++) {
            u32 nx = (j + 1) % 3;
            Vec e = *v[nx] - *v[j];
            PSVECNormalize(&e, &e);
            Vec c = Cross(e, dir);
            if (PSVECSquareMag(&c) > zero) {
                PSVECNormalize(&c, &c);
                Vec w = *v[j] - start;
                f32 f = Dot(w, c);
                f32 ff = f * f;
                if (ff < rr) {
                    PSVECCrossProduct(&c, &e, &c);
                    a = Dot(w, c);
                    f32 b = Dot(dir, c);
                    f32 s = rr - ff;
                    if (s > 0.0f) {
                        f64 g = __frsqrte(s);
                        g = 0.5 * g * (3.0 - s * (g * g));
                        g = 0.5 * g * (3.0 - s * (g * g));
                        g = 0.5 * g * (3.0 - s * (g * g));
                        volatile f32 y = s * g;
                        s = y;
                    }
                    tt = (a - s) / b;
                    if (0.0f <= tt && tt <= len) {
                        hit = dir * tt + start;
                        f32 he = Dot(hit, e);
                        if (Dot(*v[j], e) <= he && he <= Dot(*v[nx], e)) {
                            tri = t;
                            pos = hit;
                            c = pos - *v[j];
                            nrm = c - Dot(c, e) * e;
                            PSVECNormalize(&nrm, &nrm);
                            len = tt;
                            kind = j + 1;
                        }
                    }
                }
            }
        }
        if (j == 3) {
            for (u32 k = 0; k < 3; k++) {
                if (t->v[k].corner) {
                    Vec w = *v[k] - start;
                    f32 q = rr - PSVECSquareMag(&(Dot(w, dir) * dir - w));
                    if (q > 0.0f) {
                        f32 tt = Dot(w, dir) - Sqrt(q);
                        if (0.0f <= tt && tt <= len) {
                            tri = t;
                            pos = dir * tt + start;
                            nrm = pos - *v[k];
                            PSVECNormalize(&nrm, &nrm);
                            len = tt;
                            kind = k + 4;
                        }
                    }
                }
            }
        }
    }
}

/* every SharedCollDObjDesc::Reference in use */
extern SharedCollDObjDesc::List var_sharedCollDObjDescList;

SharedCollDObjDesc::SharedCollDObjDesc(HSD_DObjDesc* s)
{
    List::iterator it = var_sharedCollDObjDescList.begin();
    while (it != var_sharedCollDObjDescList.end() && s != (*it).src) {
        ++it;
    }
    ref = it;
    if (ref == var_sharedCollDObjDescList.end()) {
        Reference* r;
        {
            HeapGuard g(1);
            r = new Reference(s);
        }
        {
            HeapGuard g(0);
            var_sharedCollDObjDescList.push_back(*r);
        }
        delete r;
        ref = --var_sharedCollDObjDescList.end();
    }
    (*ref).count++;
}

SharedCollDObjDesc::~SharedCollDObjDesc()
{
    if (--(*ref).count == 0) {
        var_sharedCollDObjDescList.erase(ref);
    }
}

SharedCollDObjDesc& SharedCollDObjDesc::operator=(const SharedCollDObjDesc& o)
{
    if (&o != this) {
        ref = o.ref;
        (*ref).count++;
    }
    return *this;
}

SharedCollDObjDesc::List var_sharedCollDObjDescList;
