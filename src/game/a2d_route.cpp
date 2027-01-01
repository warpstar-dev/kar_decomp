/*
 * Route: RouteEM_Build and the sector search tree (RouteEM_BuildTree / RouteEM_BuildNode / RouteEM_FindSector /
 * RouteEM_DestroyTree), Route::NewSector, the goal line (Route_GetStartPos, Route_CrossGoalLine, Route_GetGoalPos,
 * Route_FindRouteModel), the two ResultRoute ctors, the route's vector<Seg> insert / reserve and the file's template
 * instances (deleting ~Vector<Face> / ~Vector<Seg>, std::sort<f32*> and its helpers)
 */
#include "types.h"
#include "msl/algorithm_t.h"
#include "msl/float.h"
#include "msl/vector_t.h"
#include "game/a2d_route.h"
#include "msl/math_inline.h"
#include "game/vecinline.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/heap.h"
#include "game/kar_vector.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/kar_vec.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtx.h"
#include "game/pobjdesc.h"
#include "game/a2d_sector.h"
#include "game/a2d_routeem.h"
#include "game/a2d_dashbord.h"
#include "dolphin/mtxtypes.h"
#include "msl/stdlib.h"
#include "game/a2d_base.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx.h"
#include "game/colldobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "msl/MWRTTI.h"
#include "msl/math.h"
#include "msl/runtime.h"
#include "game/kar_cpp.h"
static inline MtxPtr getMtx(HSD_JObj* const jobj)
{
    if (!jobj) __assert("jobj.h", 0x47C, "jobj");
    HSD_JObjSetupMatrix(jobj);
    return jobj->mtx;
}

static inline bool operator==(const Vec3& a, const Vec3& b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
static inline Vec operator-(Vec a, const Vec3& b)
{
    PSVECSubtract(&a, &b, &a);
    return a;
}
static inline Vec operator+(Vec a, const Vec& b)
{
    PSVECAdd(&a, &b, &a);
    return a;
}
static inline Vec operator^(Vec a, const Vec& b)
{
    PSVECCrossProduct(&a, &b, &a);
    return a;
}
static inline f32 dot(Vec a, const Vec& b)
{
    return PSVECDotProduct(&a, &b);
}
static inline f32 mag(Vec a)
{
    return PSVECMag(&a);
}

/* RouteEM_Build's route segment: end points, start distance, length. Path is named ahead of FaceVector: the compiler writes the vectors'
 * members in the reverse of the order in which the classes are first named. */
struct Seg {
    Vec a;
    Vec b;
    f32 start;
    f32 length;
    Seg() {}
    Seg(const Seg& o) : a(o.a), b(o.b), start(o.start), length(o.length) {}
    Seg& operator=(const Seg& o) { a.x = o.a.x; a.y = o.a.y; a.z = o.a.z; b.x = o.b.x; b.y = o.b.y; b.z = o.b.z; start = o.start; length = o.length; return *this; }
};
typedef Vector<Seg> Path;

struct Link {
    Face* tri;
    Link* adj[3];
};

extern "C" {
void Route_FindRouteModel(Route* self, FL_JObj* course, HSD_JObj** jobj, void** desc);
}

static inline void pushZ(Vector<Seg>* v)
{
    Seg z;
    v->push_back(z);
}
static inline u32 degree(Link* l)
{
    u32 n = 0;
    if (l->adj[0] != NULL) n = 1;
    if (l->adj[1] != NULL) n++;
    if (l->adj[2] != NULL) n++;
    return n;
}
template <class T> static inline void swap(T& a, T& b)
{
    T t = a;
    a = b;
    b = t;
}
template <class T> static inline void reverse(T* first, T* last)
{
    if (first != last) {
        for (; first < --last; first++) {
            swap(*first, *last);
        }
    }
}
static inline Seg& at(Vector<Seg>* v, u32 n) { return v->data[n]; }

static inline void findEnd(Link* links, u32 c, u32& k)
{
    Link* l = links;
    for (k = 0; k < c; l++, k++) {
        if (degree(l) == 1) {
            break;
        }
    }
}
static inline Seg* segPtr(Seg* v) { return v; }
extern "C" {
void RouteEM_Build(Route* self)
{
    Link* links;
    u32 n;
    u32 e;
    HSD_JObj* jobj;
    void* desc;
    u32 i;
    u32 j;
    u32 k;
    Link* cur;
    u32 c;
    Path* path;
    FaceVector* m;

    Route_GetGoalPos(self, self->model, &self->goal0, &self->goal1);
    Route_FindRouteModel(self, self->model, &jobj, &desc);
    {
        HeapGuard g;
        m = new FaceVector((HSD_PObjDesc*)desc);
        links = new Link[m->size];
    }
    for (i = 0; i < m->size; i++) {
        links[i].tri = &m->data[i];
        links[i].adj[0] = 0;
        links[i].adj[1] = 0;
        links[i].adj[2] = 0;
    }
    for (i = 0; i < (c = m->size) - 1; i++) {
        for (j = i + 1; j < m->size; j++) {
            u8 ea;
            u8 eb;
            if (Face_FindSharedEdge(links[i].tri, links[j].tri, &ea, &eb)) {
                links[i].adj[ea] = &links[j];
                links[j].adj[eb] = &links[i];
            }
        }
    }
    findEnd(links, c, k);
    {
        HeapGuard g;
        path = new Path;
        path->reserve(m->size / 2 + 1);
        pushZ(path);
    }
    cur = &links[k];
    for (n = 1;; n++) {
        e = 0;
        if (cur->adj[0] == NULL) {
            e = 1;
            if (cur->adj[1] == NULL) {
                e = 2;
                if (cur->adj[2] == NULL) {
                    e = 3;
                }
            }
        }
        if (e == 3) {
            break;
        }
        if (!(n & 1)) {
            pushZ(path);
            path->data[path->size - 1].a = cur->tri->v[e].pos;
            path->data[path->size - 1].b = cur->tri->v[(e + 1) % 3].pos;
        }
        for (j = 0; j < 3; j++) {
            if (cur->adj[e]->adj[j] == cur) cur->adj[e]->adj[j] = 0;
        }
        cur = cur->adj[e];
    }
    for (e = 0; e < 3; e++) {
        if (cur->tri->v[e].pos == path->data[path->size - 1].a) break;
        if (cur->tri->v[e].pos == path->data[path->size - 1].b) break;
    }
    path->data[0].a = cur->tri->v[(e + 1) % 3].pos;
    path->data[0].b = cur->tri->v[(e + 2) % 3].pos;
    for (i = 0; i < path->size; i++) {
        PSMTXMultVec(getMtx(jobj), &path->data[i].a, &path->data[i].a);
        PSMTXMultVec(getMtx(jobj), &path->data[i].b, &path->data[i].b);
    }
    {
        Vec n1 = Vec(0.0f, 1.0f, 0.0f) ^ (self->goal1 - self->goal0);
        if (dot(Vec(0.0f, 1.0f, 0.0f) ^ (path->data[0].b - path->data[0].a), n1) > 0.0f) {
            reverse(path->data + 1, path->data + path->size);
            for (i = 0; i < path->size; i++) {
                swap(path->data[i].a, path->data[i].b);
            }
        }
    }
    for (i = 0; i < path->size - 1; i++) {
        at(path, i).length = 0.5f * mag(((path->data[i + 1].a - path->data[i].a) + path->data[i + 1].b) - path->data[i].b);
    }
    at(path, i).length = 0.5f * mag(((path->data[0].a - path->data[i].a) + path->data[0].b) - path->data[i].b);
    path->data[0].start = 0.0f;
    for (i = 1; i < path->size; i++) {
        at(path, i).start = at(path, i - 1).start + at(path, i - 1).length;
    }
    self->length = at(path, i - 1).length + at(path, i - 1).start;
    self->sectors.reserve(path->size);
    for (i = 0; i < path->size; i++) {
        Seg* s = segPtr(&path->data[i]);
        Sector* p;
        Route* route = self;
        Box_AddPoint(Box_AddPoint(&self->bounds, &s->a), &s->b);
        p = route->NewSector(path->data[i].a, path->data[i].b, path->data[i].start, path->data[i].length);
        self->sectors.push_back(p);
    }
    delete path;
    operator delete(links);
    delete m;
    RouteEM_BuildTree(self);
    {
        Sector* p = self->sectors.data[0];
        self->goal1 = p->var_edge1;
        self->goal0 = p->var_edge0;
    }
}
}

/* Route's vtable slot 2: a new Sector from its two end points, start distance and length (RouteEM_Build builds the
 * route's sectors with it) */
Sector* Route::NewSector(const Vec& a, const Vec& b, f32 start, f32 length)
{
    return new Sector(a, b, start, length);
}

/* the course Route */
static inline Route* getRoute(void)
{
    return dynamic_cast<Route*>(Singleton<Route>::instance);
}

extern "C" void RouteEM_BuildNode(Route* route, RouteEM::Ctx* ctx);

#pragma push
#pragma opt_common_subs off
extern "C" { /* the block form: ~Ctx follows this function */
void RouteEM_BuildTree(Route* self)
{
    RouteEM::Ctx b;
    u32 i;
    self->root = new Route::Node;
    b.node = self->root;
    {
        HeapGuard g;
        b.xs = new Vector<f32>;
        b.xs->reserve(self->sectors.size * 2);
        b.zs = new Vector<f32>;
        b.zs->reserve(self->sectors.size * 2);
        b.items = new Vector<u16>;
        b.items->reserve(self->sectors.size);
    }
    for (i = 0; i < self->sectors.size; i++) {
        Vec p;
        Vec q;
        p.x = self->sectors.data[i]->var_edge1.x; p.y = self->sectors.data[i]->var_edge1.y; p.z = self->sectors.data[i]->var_edge1.z;
        q.x = self->sectors.data[i]->var_edge0.x; q.y = self->sectors.data[i]->var_edge0.y; q.z = self->sectors.data[i]->var_edge0.z;
        b.xs->push_back(p.x);
        b.zs->push_back(p.z);
        b.xs->push_back(q.x);
        b.zs->push_back(q.z);
        b.items->push_back(i);
    }
    std::sort(b.xs->data, b.xs->data + b.xs->size);
    std::sort(b.zs->data, b.zs->data + b.zs->size);
    RouteEM_BuildNode(self, &b);
}
}
#pragma pop

/* the original was built without the global optimizer (`optimization_level 1` gives the same code for these functions
 * alone, but not reliably in this file: there it depends on the length of the file name) */

/* frees the sector search tree (root) */
static inline bool isNode(Route::Node* n) { if (n) return true; return false; }
extern "C" void RouteEM_DestroyTree(Route* self) {
    if (isNode(self->root)) {
        RouteEM_DestroyNode(self, self->root);
    }
}

/* frees a subtree; the compiler expands the recursion three levels deep */
extern "C" void RouteEM_DestroyNode(Route* self, Route::Node* n)
{
    if (n->GetLeft()) {
        RouteEM_DestroyNode(self, n->GetLeft());
        RouteEM_DestroyNode(self, n->GetRight());
    }
    delete n;
}

/* a sector's two end points (Sector var_edge1 / var_edge0): zeroed, then copied out of the route */
struct RSeg {
    Vec3 a;
    Vec3 b;
    RSeg() { a.x = a.y = a.z = 0.0f; (&a)[1].x = (&a)[1].y = (&a)[1].z = 0.0f; }
    RSeg& operator=(const Sector& o)
    {
        a.x = o.var_edge1.x; a.y = o.var_edge1.y; a.z = o.var_edge1.z;
        b.x = o.var_edge0.x; b.y = o.var_edge0.y; b.z = o.var_edge0.z;
        return *this;
    }
};

static inline Vec operator-(Vec a, const Vec& b)
{
    PSVECSubtract(&a, &b, &a);
    return a;
}

static inline Vec cross(Vec a, const Vec& b)
{
    PSVECCrossProduct(&a, &b, &a);
    return a;
}

/* the Route sector whose quad holds p (ResultRoute_FindSector's test), searched down the sector tree RouteEM.root */
extern "C" u32 RouteEM_FindSector(const Route* m, Route::Node* n, const Vec* p)
{
    u32 i;
    u32 j;
    u32 idx;

    if (n->items->size != 0) {
        Vec lo = n->min;
        Vec hi = n->max;
        if (p->x >= lo.x && p->z >= lo.z && p->x <= hi.x && p->z <= hi.z) {
            for (i = 0; i < n->items->size; i++) {
                Vec quad[4];
                idx = n->items->data[i];
                quad[1] = m->sectors.data[idx]->var_edge1;
                quad[0] = m->sectors.data[idx]->var_edge0;
                quad[2] = m->sectors.data[(idx + 1) % m->sectors.size]->var_edge1;
                quad[3] = m->sectors.data[(idx + 1) % m->sectors.size]->var_edge0;
                for (j = 0; j < 4; j++) {
                    if (cross(quad[j] - *p, quad[(j + 1) & 3] - *p).y < 0.0f) {
                        break;
                    }
                }
                if (j == 4) {
                    break;
                }
            }
            if (i < n->items->size) {
                return idx;
            }
        }
    }
    if (n->left != NULL) {
        if (n->type == 1) {
            if (p->x < n->split) {
                return RouteEM_FindSector(m, n->left, p);
            }
            return RouteEM_FindSector(m, n->right, p);
        }
        if (p->z < n->split) {
            return RouteEM_FindSector(m, n->left, p);
        }
        return RouteEM_FindSector(m, n->right, p);
    }
    return m->sectors.size;
}

static inline void set(Vec& v, f32 a, f32 b, f32 c) { v.x = a; v.y = b; v.z = c; }

typedef Route::Node Node;
typedef RouteEM::Ctx Ctx;

template <class T> static inline const T& min_(const T& a, const T& b) { return (b < a) ? b : a; }

#pragma push
#pragma inline_depth(3) /* the two contexts' dtors stay calls */
extern "C" {
void RouteEM_BuildNode(Route* route, Ctx* ctx)
{
    RSeg sg[2];
    RSeg* sp;
    s32 hi1;
    s32 lo1;
    s32 hi2;
    s32 lo2;
    u16 idx;
    u32 bDiff1;
    u32 bDiff2;
    u32 bI1;
    u32 bI2;
    u8 f1;
    u8 f2;
    s32 bHi1;
    s32 bLo1;
    s32 bHi2;
    s32 bLo2;
    u32 bMid1;
    u32 bMid2;
    Vector<f32>* xs;
    Vector<f32>* zs;
    f32 maxz;
    f32 minz;
    f32 maxx;
    f32 minx;
    Ctx* p;
    u32 i;
    u32 j;
    u32 d;
    f32 v;

    sp = sg;
    minz = minx = FLT_MAX;
    maxz = maxx = -minx;
    xs = ctx->xs;
    zs = ctx->zs;
    bDiff1 = -1;
    bDiff2 = -1;
    f1 = 0;
    f2 = 0;
    bMid1 = -1;
    bMid2 = -1;

    for (p = ctx; xs == NULL; xs = p->xs) {
        p = p->parent;
    }
    for (p = ctx; zs == NULL; zs = p->zs) {
        p = p->parent;
    }

    for (i = 0; i < xs->size; i++) {
        v = xs->data[i];
        hi1 = 0;
        lo1 = 0;
        s32 mid = 0;
        for (j = 0; j < ctx->items->size; j++) {
            idx = ctx->items->data[j];
            sp[0] = *route->sectors.data[idx];
            sp[1] = *route->sectors.data[(idx + 1) % route->sectors.size];
            if (v > sg[0].a.x && v > sg[0].b.x && v > sg[1].a.x && v > sg[1].b.x) {
                hi1++;
            } else if (v < sg[0].a.x && v < sg[0].b.x && v < sg[1].a.x && v < sg[1].b.x) {
                lo1++;
            } else {
                mid++;
            }
        }
        if (bMid1 > mid) {
            d = abs(hi1 - lo1);
            if (bDiff1 >= d && min_(hi1, lo1) > 0) {
                bDiff1 = d;
                bHi1 = hi1;
                bMid1 = mid;
                bLo1 = lo1;
                bI1 = i;
                f1 = 1;
            }
        }
    }

    for (i = 0; i < zs->size; i++) {
        v = zs->data[i];
        s32 mid = 0;
        hi2 = 0;
        lo2 = 0;
        for (j = 0; j < ctx->items->size; j++) {
            idx = ctx->items->data[j];
            sp[0] = *route->sectors.data[idx];
            sp[1] = *route->sectors.data[(idx + 1) % route->sectors.size];
            if (v > sg[0].a.z && v > sg[0].b.z && v > sg[1].a.z && v > sg[1].b.z) {
                hi2++;
            } else if (v < sg[0].a.z && v < sg[0].b.z && v < sg[1].a.z && v < sg[1].b.z) {
                lo2++;
            } else {
                mid++;
            }
        }
        if (bMid2 > mid) {
            d = abs(hi2 - lo2);
            if (bDiff2 >= d && min_(hi2, lo2) > 0) {
                bDiff2 = d;
                bHi2 = hi2;
                bLo2 = lo2;
                bMid2 = mid;
                bI2 = i;
                f2 = 1;
            }
        }
    }

    Ctx l;
    Ctx r;
    r.parent = ctx;
    l.parent = ctx;

    if (f1 && f2) {
        if (bMid1 > bMid2) {
            f1 = 0;
        } else if (bMid1 < bMid2) {
            f2 = 0;
        } else if (bDiff1 > bDiff2) {
            f1 = 0;
        } else {
            f2 = 0;
        }
    }

    if (f1) {
        l.node = new Node;
        r.node = new Node;
        ctx->node->left = l.node;
        ctx->node->right = r.node;
        ctx->node->items = new Vector<u16>;
        ctx->node->items->reserve(bMid1);
        {
            HeapGuard g;
            l.items = new Vector<u16>;
            l.items->reserve(bHi1);
            l.xs = new Vector<f32>;
            l.xs->reserve(bI1 + 1);
            r.items = new Vector<u16>;
            r.items->reserve(bLo1);
            r.xs = new Vector<f32>;
            r.xs->reserve(xs->size - (bI1 + 1));
        }
        f32 split = xs->data[bI1];
        for (i = 0; i < bI1 + 1; i++) {
            l.xs->push_back(xs->data[i]);
        }
        for (; i < xs->size; i++) {
            r.xs->push_back(xs->data[i]);
        }
        for (j = 0; j < ctx->items->size; j++) {
            idx = ctx->items->data[j];
            sp[0] = *route->sectors.data[idx];
            sp[1] = *route->sectors.data[(idx + 1) % route->sectors.size];
            if (split > sg[0].a.x && split > sg[0].b.x && split > sg[1].a.x && split > sg[1].b.x) {
                l.items->push_back(idx);
            } else if (split < sg[0].a.x && split < sg[0].b.x && split < sg[1].a.x && split < sg[1].b.x) {
                r.items->push_back(idx);
            } else {
                ctx->node->items->push_back(idx);
                if (sg[0].a.x > maxx) maxx = sg[0].a.x;
                if (sg[0].a.x < minx) minx = sg[0].a.x;
                if (sg[0].a.z > maxz) maxz = sg[0].a.z;
                if (sg[0].a.z < minz) minz = sg[0].a.z;
                if (sg[0].b.x > maxx) maxx = sg[0].b.x;
                if (sg[0].b.x < minx) minx = sg[0].b.x;
                if (sg[0].b.z > maxz) maxz = sg[0].b.z;
                if (sg[0].b.z < minz) minz = sg[0].b.z;
                if (sg[1].a.x > maxx) maxx = sg[1].a.x;
                if (sg[1].a.x < minx) minx = sg[1].a.x;
                if (sg[1].a.z > maxz) maxz = sg[1].a.z;
                if (sg[1].a.z < minz) minz = sg[1].a.z;
                if (sg[1].b.x > maxx) maxx = sg[1].b.x;
                if (sg[1].b.x < minx) minx = sg[1].b.x;
                if (sg[1].b.z > maxz) maxz = sg[1].b.z;
                if (sg[1].b.z < minz) minz = sg[1].b.z;
            }
        }
        ctx->node->type = 1;
        ctx->node->split = split;
        ctx->node->left = l.node;
        ctx->node->right = r.node;
        set(ctx->node->max, maxx, 0.0f, maxz);
        set(ctx->node->min, minx, 0.0f, minz);
        RouteEM_BuildNode(route, &l);
        RouteEM_BuildNode(route, &r);
    } else if (f2) {
        l.node = new Node;
        r.node = new Node;
        ctx->node->left = l.node;
        ctx->node->right = r.node;
        ctx->node->items = new Vector<u16>;
        ctx->node->items->reserve(bMid2);
        {
            HeapGuard g;
            l.items = new Vector<u16>;
            l.items->reserve(bHi2);
            l.zs = new Vector<f32>;
            l.zs->reserve(bI2 + 1);
            r.items = new Vector<u16>;
            r.items->reserve(bLo2);
            r.zs = new Vector<f32>;
            r.zs->reserve(zs->size - (bI2 + 1));
        }
        f32 split = zs->data[bI2];
        for (i = 0; i < bI2 + 1; i++) {
            l.zs->push_back(zs->data[i]);
        }
        for (; i < zs->size; i++) {
            r.zs->push_back(zs->data[i]);
        }
        for (j = 0; j < ctx->items->size; j++) {
            idx = ctx->items->data[j];
            sp[0] = *route->sectors.data[idx];
            sp[1] = *route->sectors.data[(idx + 1) % route->sectors.size];
            if (split > sg[0].a.z && split > sg[0].b.z && split > sg[1].a.z && split > sg[1].b.z) {
                l.items->push_back(idx);
            } else if (split < sg[0].a.z && split < sg[0].b.z && split < sg[1].a.z && split < sg[1].b.z) {
                r.items->push_back(idx);
            } else {
                ctx->node->items->push_back(idx);
                if (sg[0].a.x > maxx) maxx = sg[0].a.x;
                if (sg[0].a.x < minx) minx = sg[0].a.x;
                if (sg[0].a.z > maxz) maxz = sg[0].a.z;
                if (sg[0].a.z < minz) minz = sg[0].a.z;
                if (sg[0].b.x > maxx) maxx = sg[0].b.x;
                if (sg[0].b.x < minx) minx = sg[0].b.x;
                if (sg[0].b.z > maxz) maxz = sg[0].b.z;
                if (sg[0].b.z < minz) minz = sg[0].b.z;
                if (sg[1].a.x > maxx) maxx = sg[1].a.x;
                if (sg[1].a.x < minx) minx = sg[1].a.x;
                if (sg[1].a.z > maxz) maxz = sg[1].a.z;
                if (sg[1].a.z < minz) minz = sg[1].a.z;
                if (sg[1].b.x > maxx) maxx = sg[1].b.x;
                if (sg[1].b.x < minx) minx = sg[1].b.x;
                if (sg[1].b.z > maxz) maxz = sg[1].b.z;
                if (sg[1].b.z < minz) minz = sg[1].b.z;
            }
        }
        ctx->node->type = 2;
        ctx->node->split = split;
        ctx->node->left = l.node;
        ctx->node->right = r.node;
        set(ctx->node->max, maxx, 0.0f, maxz);
        set(ctx->node->min, minx, 0.0f, minz);
        RouteEM_BuildNode(route, &l);
        RouteEM_BuildNode(route, &r);
    } else {
        ctx->node->items = new Vector<u16>;
        ctx->node->items->reserve(ctx->items->size);
        for (j = 0; j < ctx->items->size; j++) {
            idx = ctx->items->data[j];
            ctx->node->items->push_back(idx);
            sp[0] = *route->sectors.data[idx];
            sp[1] = *route->sectors.data[(idx + 1) % route->sectors.size];
            {
                Vec3* q = &sg[0].a;
                s32 k;
                f32 x;
                for (k = 0; k < 4; k++) {
                    x = q[k].x;
                    if (x > maxx) maxx = x;
                    if (x < minx) minx = x;
                    if (q[k].z > maxz) maxz = q[k].z;
                    if (q[k].z < minz) minz = q[k].z;
                }
            }
        }
        set(ctx->node->max, maxx, 0.0f, maxz);
        set(ctx->node->min, minx, 0.0f, minz);
    }
}
}
#pragma pop

extern "C" {

#include "game/fl_jobj.h"

static inline void HSD_JObjGetMtx(HSD_JObj* jobj, Mtx m)
{
    PSMTXCopy(HSD_JObjGetMtxPtr(jobj), m);
}

void Route_GetStartPos(const Route* route, s32 idx, Vec3* pos, Vec3* dir)
{
    char* names[4] = {"PLAYER1P*", "PLAYER2P*", "PLAYER3P*", "PLAYER4P*"};
    Mtx m;
    HSD_JObj* jobj = (HSD_JObj*)FL_JObj_FindJoint(route->model, names[idx]);

    HSD_JObjGetMtx(jobj, m);
    vecSet(pos, m[0][3], m[1][3], m[2][3]);
    vecSet(dir, m[0][2], m[1][2], m[2][2]);
}
}

#define F_ONE 1.0f

inline Vec Cross(Vec a, const Vec& b) { PSVECCrossProduct(&a, &b, &a); return a; }
inline f32 Dot(Vec a, const Vec& b) { return PSVECDotProduct(&a, &b); }
inline Vec operator*(f32 k, Vec a) { PSVECScale(&a, &a, k); return a; }

/* Route_CrossGoalLine (KirbyMgr_Update calls it on the Route singleton): does the move p -> q cross the
 * route's line goal0 -> goal1 (in the plane spanned by it and the up axis), and within its ends? 1 when it crosses one way,
 * -1 the other way (out1 / out2 zeroed), 0 not at all; out1 / out2 the signed distances of p and q from the line. */
extern "C" s32 Route_CrossGoalLine(const Route* self, Vec* p, const Vec& q, f32* out1, f32* out2)
{
    Vec dir = self->goal1 - self->goal0;
    PSVECNormalize(&dir, &dir);
    Vec side = Cross(Vec(0.0f, F_ONE, 0.0f), dir);
    PSVECNormalize(&side, &side);
    Vec hit;
    f32 d0 = PSVECDotProduct(&self->goal0, &side);

    if (PSVECDotProduct(p, &side) < d0 && d0 <= PSVECDotProduct(&q, &side)) {
        hit = (Dot(self->goal0 - *p, side) / Dot(q - *p, side)) * (q - *p) + *p;
        if (PSVECDotProduct(&self->goal0, &dir) < PSVECDotProduct(&hit, &dir) &&
            PSVECDotProduct(&hit, &dir) < PSVECDotProduct(&self->goal1, &dir)) {
            *out1 = Dot(self->goal0 - *p, side);
            *out2 = Dot(q - self->goal0, side);
            return 1;
        }
    } else if (PSVECDotProduct(&q, &side) < d0 && d0 <= PSVECDotProduct(p, &side)) {
        hit = (Dot(self->goal0 - *p, side) / Dot(q - *p, side)) * (q - *p) + *p;
        if (PSVECDotProduct(&self->goal0, &dir) < PSVECDotProduct(&hit, &dir) &&
            PSVECDotProduct(&hit, &dir) < PSVECDotProduct(&self->goal1, &dir)) {
            *out2 = 0.0f;
            *out1 = 0.0f;
            return -1;
        }
    }
    *out2 = 0.0f;
    *out1 = 0.0f;
    return 0;
}
#undef F_ONE

extern "C" {
#include "dolphin/gx/GXVert.h"
#include "sysdolphin/baselib/cobj.h"

static inline void setColor(u8 r, u8 g, u8 b, u8 a)
{
    GXColor c;
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;
    GXSetTevColor(1, c);
}

/* a reference: with a plain s[i + 1] the compiler walks a pointer over the list instead of indexing it */
static inline Sector*& sectorAt(Sector** list, u32 i) { return list[i]; }
static inline void sendPos(const Vec& v) { GXPosition3f32(v.x, v.y, v.z); }

/* Route's vtable slot 1 (Route::Draw): the route's sectors as GX lines (the tuning mode's route view) */
void Route::Draw()
{
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(HSD_CObjGetCurrent()->view_mtx, 0);
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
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
    setColor(0xFF, 0, 0xFF, 0xFF);
    GXSetLineWidth(8, 0);
    GXBegin(0xA8, 0, sectors.size * 6);
    Sector** s = sectors.begin();
    u32 n = sectors.count();
    Vec a;
    Vec b;
    a = s[0]->var_edge1;
    b = s[0]->var_edge0;
    for (u32 i = 0; i < n - 1; i++) {
        Vec c;
        Vec d;
        c = sectorAt(s, i + 1)->var_edge1;
        d = sectorAt(s, i + 1)->var_edge0;
        sendPos(c);
        sendPos(a);
        sendPos(a);
        a = c;
        sendPos(b);
        sendPos(b);
        b = d;
        sendPos(d);
    }
    /* close the strip back to sector 0 */
    Vec c;
    Vec d;
    c = sectors[0]->var_edge1;
    d = sectors[0]->var_edge0;
    sendPos(c);
    sendPos(a);
    sendPos(a);
    sendPos(b);
    sendPos(b);
    sendPos(d);
}
}

extern "C" {

void Route_GetGoalPos(void* unused, FL_JObj* obj, Vec3* p0, Vec3* p1)
{
    NodeMtx t;
    NodeMtx m0;
    NodeMtx m1;

    PSMTXCopy(HSD_JObjGetMtxPtr((HSD_JObj*)FL_JObj_FindJoint(obj, "*GOAL0*")), m0.m);
    t = m0;
    p0->x = t.m[0][3];
    p0->y = t.m[1][3];
    p0->z = t.m[2][3];
    PSMTXCopy(HSD_JObjGetMtxPtr((HSD_JObj*)FL_JObj_FindJoint(obj, "*GOAL1*")), m1.m);
    t = m1;
    p1->x = t.m[0][3];
    p1->y = t.m[1][3];
    p1->z = t.m[2][3];
}
}

#include "game/a2d_kirby.h"
#include "game/a2d_jointpairs.h"

static inline char* GetName(char* p)
{
    char* n = ((char**) p)[-1];
    if (n != NULL) {
        return n;
    }
    return "";
}

/* 0x4020 = JOBJ_PTCL | JOBJ_SPLINE: then u is not the DObj desc list */
static inline bool IsValid(HSD_Joint* e)
{
    return ((e->flags & 0x4020) ? 0 : 1) && !(e->flags & 0x600007);
}

extern "C" void Route_FindRouteModel(Route* self, FL_JObj* course, HSD_JObj** jobj, void** desc)
{
    Lbl80313A84* obj;
    u32 i;

    {
        HeapGuard guard;
        obj = new Lbl80313A84(jointDesc(course), FL_JObj_FindJoint(course, 0));
    }

    for (i = 0; i < obj->size; i++) {
        HSD_Joint* e = obj->data[i].first;
        if (IsValid(e) && e->u.dobjdesc != NULL) {
            HSD_DObjDesc* n;
            for (n = e->u.dobjdesc; n != NULL; n = n->next) {
                char* name = GetName((char*)n);
                if (FL_GlobMatch("*ROUTE*", name)) {
                    *jobj = ((HSD_JObj*(*)[2]) obj->data)[i][1];
                    *desc = n->pobjdesc;
                    delete obj;
                    return;
                }
            }
        }
    }
    delete obj;
}

/* a sector's two end points (Sector var_edge1 / var_edge0): zeroed, then copied out of the route */

extern "C" {
extern u32 ResultRoute_FindSector(ResultRoute* self, const Vec* pos);
}

static inline f32 getLength(Sector* p) { return p->length; }

inline Vec& Vec::normalize()
{
    PSVECNormalize(this, this);
    return *this;
}

static inline f32 lerp(f32 a, f32 b, f32 t) { return FL_Lerp(a, b, t); }

/* MSL's inline sqrtf (three Newton steps on frsqrte) */
static inline f32 Sqrtf(f32 x)
{
    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);
        volatile f32 y;
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32)(x * guess);
        return y;
    }
    return x;
}

/* The parameter t of the quad edge (p, q) -> (r, s) that passes through pos (x/z plane): the root of
 * a*t^2 - b*t + c (low picks the smaller one), or c / b when the edge is linear (|a| tiny).
 * Written out once per call
 *  site: the two differ in
 *    which locals they reuse (the
 *  discriminant in qc / px,
 *    b in its own local
 *  or in pz) and in
 *    declaration order, which sets the registers. */
static inline void InvLerpV(const Vec& pos, const Vec& p, const Vec& q, const Vec& r, const Vec& s, f32& qb, s32 low, f32* pc)
{
    f32 qa;
    f32 qc;
    f32 drz;
    f32 drx;
    f32 dpz;
    f32 dpx;
    f32 px;
    f32 sz;
    f32 sx;
    f32 qz;
    f32 qx;
    f32 pz;
    f64 fa;
    sz = s.z;
    drz = r.z - sz;
    px = pos.x;
    qz = q.z;
    dpz = p.z - qz;
    qx = q.x;
    dpx = p.x - qx;
    pz = pos.z;
    sx = s.x;
    drx = r.x - sx;
    qa = dpz * drx - dpx * drz;
    qc = ((((pz * qx - px * qz) - pz * sx) + qz * sx) + px * sz) - qx * sz;
    qb = dpx * sz + (((((dpz * px - drz * px) - dpx * pz) + drx * pz) + drz * qx) - drx * qz - dpz * sx);
    fa = __fabs(qa);
    if ((f32)fa > 0.001f) {
        f32 a4 = 4.0f * qa;
        qc = qb * qb - a4 * qc;
        qc = Sqrtf(qc);
        if (low) {
            *pc = (qb - qc) / (2.0f * qa);
        } else {
            *pc = (qb + qc) / (2.0f * qa);
        }
    } else {
        *pc = qc / qb;
    }
}

static inline void InvLerpU(const Vec& pos, const Vec& p, const Vec& q, const Vec& r, const Vec& s, s32 low, f32* pc)
{
    f32 qa;
    f32 qc;
    f32 drz;
    f32 drx;
    f32 dpz;
    f32 dpx;
    f32 px;
    f32 sz;
    f32 sx;
    f32 qz;
    f32 qx;
    f32 pz;
    f64 fa;
    sz = s.z;
    drz = r.z - sz;
    qz = q.z;
    dpz = p.z - qz;
    px = pos.x;
    qx = q.x;
    dpx = p.x - qx;
    drx = r.x - (sx = s.x);
    pz = pos.z;
    qa = dpz * drx - dpx * drz;
    qc = ((((pz * qx - px * qz) - pz * sx) + qz * sx) + px * sz) - qx * sz;
    pz = dpx * sz + (((((dpz * px - drz * px) - dpx * pz) + drx * pz) + drz * qx) - drx * qz - dpz * sx);
    fa = __fabs(qa);
    if ((f32)fa > 0.001f) {
        f32 a4 = 4.0f * qa;
        px = pz * pz - a4 * qc;
        px = Sqrtf(px);
        if (low) {
            *pc = (pz - px) / (2.0f * qa);
        } else {
            *pc = (pz + px) / (2.0f * qa);
        }
    } else {
        *pc = qc / pz;
    }
}

static inline u32 __ir1_80319BDC(u32 v) { return v; }
static inline u32 __ir2_80319BDC(u32 v) { return v; }
ResultRoute::ResultRoute(const Vec& point) : pos(point)
{
    f32 v;
    u32 k;
    Sector* p;
    u32 k2;
    Sector* p2;
    f32 u;
    u32 i;
    f32 h0;
    f32 h1;
    f32 b0;
    f32 b1;
    f32 qb;

    idx = ResultRoute_FindSector(this, &point);
    if ((i = idx) < getRoute()->sectors.size) {
        pt = getRoute()->sectors.data[i];
        RSeg s2;
        RSeg s0;
        RSeg s1;
        s0.a = pt->var_edge1;
        s0.b = pt->var_edge0;
        {
            k = __ir2_80319BDC((idx + 1) % getRoute()->sectors.size);
            p = getRoute()->sectors.data[k];
            s1.a = p->var_edge1;
            s1.b = p->var_edge0;
        }
        k2 = __ir1_80319BDC((idx + 2) % getRoute()->sectors.size);
        p2 = getRoute()->sectors.data[k2];
        s2.a = p2->var_edge1;
        s2.b = p2->var_edge0;
        InvLerpV(point, s0.a, s0.b, s1.a, s1.b, qb, 0, &v);
        InvLerpU(point, s1.b, s0.b, s1.a, s0.a, 1, &u);
        width = lerp(mag(s0.a - s0.b), mag(s1.a - s1.b), u);
        route_dist = lerp(pt->start, pt->start + getLength(pt), u);
        offset = 0.5f * (width * FL_Lerp(-1.0f, 1.0f, v));
        h0 = FL_Lerp(s0.a.y, s0.b.y, v);
        h1 = FL_Lerp(s1.a.y, s1.b.y, v);
        height = FL_Lerp(h0, h1, u);
        Vec n0 = Vec3_Lerp(s1.b - s0.b, s1.a - s0.a, v);
        Vec n1 = Vec3_Lerp(s2.b - s1.b, s2.a - s1.a, v);
        PSVECNormalize((Vec3*)&n0, (Vec3*)&n0);
        PSVECNormalize((Vec3*)&n1, (Vec3*)&n1);
        dir = Vec3_Lerp(n0, n1, u);
        PSVECNormalize((Vec3*)&dir, (Vec3*)&dir);
        b0 = fabs(cross((s0.b - s0.a).normalize(), (s1.b - s0.a).normalize()).y);
        b0 -= (f32)fabs(cross((s0.a - s0.b).normalize(), (s1.a - s0.b).normalize()).y);
        b1 = fabs(cross((s1.b - s1.a).normalize(), (s2.b - s1.a).normalize()).y);
        b1 -= (f32)fabs(cross((s1.a - s1.b).normalize(), (s2.a - s1.b).normalize()).y);
        bank = FL_Lerp(b0, b1, u);
    } else {
        route_dist = 0.0f;
        offset = 0.0f;
        height = 0.0f;
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
        width = 0.0f;
        bank = 0.0f;
        idx = 0;
        pt = 0;
    }
}

/* a sector's two end points (Sector var_edge1 / var_edge0): zeroed, then copied out of the route */

extern "C" {
extern u32 Route_FindSector(ResultRoute* self, f32 a, f32 t);
}

static inline Sector* __ir1_8031A74C(Sector* v) { return v; }
static inline u32 __ir2_8031A74C(u32 v) { return v; }
static inline u32 __ir3_8031A74C(u32 v) { return v; }
static inline Sector* __ir4_8031A74C(Sector* v) { return v; }
ResultRoute::ResultRoute(f32 a, f32 b) : route_dist(b), offset(a)
{
    f32 t;
    u32 i;
    f32 v;
    u32 k;
    Sector* p;
    u32 k2;
    Sector* p2;
    f32 u;
    f32 h0;
    f32 h1;
    f32 b0;
    f32 b1;

    t = fmod(b, getRoute()->length);
    idx = Route_FindSector(this, a, t);
    if ((i = idx) < getRoute()->sectors.size) {
        pt = getRoute()->sectors.data[i];
        RSeg s2;
        RSeg s0;
        RSeg s1;
        s0.a = pt->var_edge1;
        s0.b = pt->var_edge0;
        {
            k = __ir2_8031A74C((idx + 1) % getRoute()->sectors.size);
            p = __ir4_8031A74C(getRoute()->sectors.data[k]);
            s1.a = p->var_edge1;
            s1.b = p->var_edge0;
        }
        k2 = __ir3_8031A74C((idx + 2) % getRoute()->sectors.size);
        p2 = __ir1_8031A74C(getRoute()->sectors.data[k2]);
        u = (t - pt->start) / pt->length;
        s2.a = p2->var_edge1;
        s2.b = p2->var_edge0;
        width = lerp(mag(s0.a - s0.b), mag(s1.a - s1.b), u);
        v = (0.5f * width + a) / width;
        pos = Vec3_Lerp(Vec3_Lerp(s0.b, s0.a, v), Vec3_Lerp(s1.b, s1.a, v), u);
        h0 = FL_Lerp(s0.a.y, s0.b.y, v);
        h1 = FL_Lerp(s1.a.y, s1.b.y, v);
        height = FL_Lerp(h0, h1, u);
        Vec n0 = Vec3_Lerp(s1.b - s0.b, s1.a - s0.a, v);
        Vec n1 = Vec3_Lerp(s2.b - s1.b, s2.a - s1.a, v);
        PSVECNormalize((Vec3*)&n0, (Vec3*)&n0);
        PSVECNormalize((Vec3*)&n1, (Vec3*)&n1);
        dir = Vec3_Lerp(n0, n1, u);
        PSVECNormalize((Vec3*)&dir, (Vec3*)&dir);
        b0 = fabs(cross((s0.b - s0.a).normalize(), (s1.b - s0.a).normalize()).y);
        b0 -= (f32)fabs(cross((s0.a - s0.b).normalize(), (s1.a - s0.b).normalize()).y);
        b1 = fabs(cross((s1.b - s1.a).normalize(), (s2.b - s1.a).normalize()).y);
        b1 -= (f32)fabs(cross((s1.a - s1.b).normalize(), (s2.a - s1.b).normalize()).y);
        bank = FL_Lerp(b0, b1, u);
    } else {
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
        height = 0.0f;
        width = 0.0f;
        bank = 0.0f;
        idx = 0;
        pt = 0;
    }
}

#pragma push

/* a sector's two end points (Sector var_edge1 / var_edge0): zeroed, then copied out of the route */
static inline bool hasRoot(Route* m)
{
    return m->root != NULL;
}

static inline Sector* nextSector(u32 i)
{
    u32 n = getRoute()->sectors.size;
    return getRoute()->sectors.data[(i + 1) % n];
}
static inline Sector* sectorAt(u32 k)
{
    Route* m = getRoute();
    return m->sectors.data[k];
}
/* the Route sector whose quad (its var_edge1 / var_edge0 and the next sector's) holds p, seen from above (every edge
 * cross's y >= 0); through the sector search tree (RouteEM_FindSector) once it is built */
extern "C" u32 ResultRoute_FindSector(ResultRoute* self, const Vec* pos)
{
    u32 j;
    u32 i;

    if (getRoute()->root != NULL) {
        Route* m = getRoute();
        bool b = hasRoot(m);
        if (b) {
            return RouteEM_FindSector(m, m->root, pos);
        }
        return m->sectors.size;
    }
    for (i = 0; i < getRoute()->sectors.size; i++) {
        RSeg s[2];
        Sector* e0;
        Sector* e1;
        e0 = sectorAt(i);
        s[0].b = e0->var_edge1;
        s[0].a = e0->var_edge0;
        e1 = nextSector(i);
        s[1].a = e1->var_edge1;
        s[1].b = e1->var_edge0;
        for (j = 0; j < 4; j++) {
            if (cross((&s[0].a)[j] - *pos, (&s[0].a)[(j + 1) & 3] - *pos).y < 0.0f) {
                break;
            }
        }
        if (j == 4) {
            break;
        }
    }
    return i;
}

extern "C" {

u32 Route_FindSector(ResultRoute* self, f32 a, f32 t)
{
    u32 i;
    for (i = 0; i < getRoute()->sectors.size; i++) {
        Sector* e = getRoute()->sectors.data[i];
        if (e->start + e->length > t) {
            break;
        }
    }
    return i;
}
}

