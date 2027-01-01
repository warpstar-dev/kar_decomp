#pragma inline_depth(7)
#define VECTOR_COPY_IN_PLACE
/*
 * The collision joint tree: CollJObj's ctor and the members of CollJObj::Node, its DObjNode and the query over them, then
 * the compiler's vector instances for the three element types. Their clear and dtor are kept in game/a2d_course.cpp.
 * Node and CollDObj start with the same matrix record (CollMtxRec, game/colldobj.h). Its two valid flags are mutable: the
 * inserts read a const Node as one that may change.
 */

#include "types.h"
#include "dolphin/mtx.h"
#include "game/colldobjdesc.h"
#include "game/heap.h"
#include "game/kar_list.h"
#include "game/kar_vector.h"
#include "game/kar_cpp.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gx.h"
#include "game/kar_vec.h"

/* CollJObj::Node (the .data PMFs {0, -1, fn} lbl_804C7970 in a2d_gamesession, lbl_804EFB88 in a2d_grenademgr.cpp and
 * lbl_804F0748 in a2d_kurakko point at it, so it is a member function): take the joint's current matrix (mtx = *world), clear the cached inverses */
void CollJObj::Node::fn_CopyWorldMtx()
{
    NodeMtx m;
    PSMTXCopy(world, m.m);
    mtx = m;
    invMtxValid = 0;
    invWorldValid = 0;
}

#pragma push
#pragma cplusplus off /* jobj.h is C (its inlines return NULL as a pointer) */
#include "sysdolphin/baselib/jobj.h"
#pragma cplusplus reset
#include "game/a2d_jointpairs.h"

/* a joint with DObjs (no particle / spline) that is not part of a skeleton */
static inline bool okItem(HSD_Joint* joint)
{
    return ((joint->flags & (JOBJ_SPLINE | JOBJ_PTCL)) ? 0 : 1) &&
           !(joint->flags & (JOBJ_JOINT2 | JOBJ_JOINT1 | JOBJ_ENVELOPE_MODEL | JOBJ_SKELETON_ROOT | JOBJ_SKELETON));
}

/* CollJObj's node vector from a model's joint pairs (a, b): one CollJObj::Node per usable joint that
 * passes the optional filter */
CollJObj::CollJObj(HSD_Joint* a, HSD_JObj* b, Key* f)
{
    Lbl80313A84* list;
    u32 n;
    u32 i;

    {
        HeapGuard g;
        list = new Lbl80313A84(a, b);
    }
    n = 0;
    for (i = 0; i < list->size; i++) {
        if (okItem(list->data[i].first) && (f == NULL || f->TestJoint(list->data[i].first, list->data[i].second))) {
            n++;
        }
    }
    nodes.reserve(n);
    for (i = 0; i < list->size; i++) {
        if (okItem(list->data[i].first) && (f == NULL || f->TestJoint(list->data[i].first, list->data[i].second))) {
            JObjNode* e;
            {
                HeapGuard g;
                e = new Node(list->data[i].first, list->data[i].second, f);
            }
            nodes.push_back(*e);
            delete e;
        }
    }
    delete list;
}

#pragma pop

/* CollJObj: UpdateMtx__Q28CollJObj4NodeFv on every node */
extern "C" void JObjNodeVector_Update(JObjNodeVector* self)
{
    kar::for_each(self->data, self->data + self->size, kar::mem_fun_ref(&CollJObj::Node::UpdateMtx));
}

#pragma cplusplus off /* jobj.h is C (its inlines return NULL as a pointer) */
#pragma cplusplus reset

/* jobj.h's HSD_JObjMtxIsDirty / HSD_JObjSetupMatrix with a u8 result (the shape UpdateMtx and Node's ctor compile to) */
static inline u8 MtxIsDirty(HSD_JObj* jobj)
{
    u8 result;
    if (jobj == NULL) {
        __assert("jobj.h", 0x25D, "jobj");
    }
    result = FALSE;
    if (!(jobj->flags & 0x800000) && (jobj->flags & 0x40)) {
        result = TRUE;
    }
    return result;
}

static inline void SetupMatrix(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        return;
    }
    if (MtxIsDirty(jobj)) {
        HSD_JObjSetupMatrixSub(jobj);
    }
}

/* CollJObj: DebugDraw__Q28CollJObj4NodeFv on every node */
extern "C" void JObjNodeVector_DebugDraw(JObjNodeVector* self)
{
    kar::for_each(self->data, self->data + self->size, kar::mem_fun_ref(&CollJObj::Node::DebugDraw));
}

#pragma push
#pragma cplusplus off /* jobj.h is C (its inlines return NULL as a pointer) */
#pragma cplusplus reset

/* CollJObj::Node (the PMF &CollJObj::Node::UpdateMtx that JObjNodeVector_Update calls on every node): set up its HSD_JObj's matrix, then take
 * the world matrix as Node::fn_CopyWorldMtx does */
void CollJObj::Node::UpdateMtx()
{
    HSD_JObj* j = jobj;
    NodeMtx m;
    if (j->flags & 0x10) {
        SetupMatrix(j);
    }
    PSMTXCopy(world, m.m);
    mtx = m;
    invWorldValid = invMtxValid = 0;
}

#pragma pop

#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/cobj.h"

/* CollJObj::Node (the PMF &CollJObj::Node::DebugDraw that JObjNodeVector_DebugDraw calls on every node): loads the joint's world matrix under
 * the current camera's view, then calls DObjNode::DrawTris on each DObjNode */
void CollJObj::Node::DebugDraw()
{
    Mtx r;
    Mtx m;
    PSMTXCopy(world, m);
    PSMTXConcat(HSD_CObjGetCurrent()->view_mtx, m, r);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(r, 0);
    kar::for_each(dobjs.begin(), dobjs.end(), kar::mem_fun_ref(&DObjNode::DrawTris));
}

/* CollJObj::Node::DObjNode (the PMF &DObjNode::DrawTris that CollJObj::Node::DebugDraw calls on every DObjNode):
 * CollDObjDesc_DrawTris on the shared descriptor (the handle's node's Reference, a CollDObjDesc) */
void CollJObj::Node::DObjNode::DrawTris()
{
    CollDObjDesc_DrawTris(*ref);
}

#include "game/a2d_base.h"

CollHit::CollHit(CollJObj* coll, const Vec& start, const Vec& end, CollJObj::Key* filter, f32 radius)
    : hit(0), tri(0), radius(radius)
{
    Vec to(end);
    {
    for (u32 i = 0; i < coll->nodes.size; i++) {
        JObjNode* n = &coll->nodes[i];
        if (filter == 0 || filter->TestJoint(n->joint, n->jobj)) {
            if (n->invMtxValid == 0) {
                n->invMtx = n->mtx.inverse();
                n->invMtxValid = 1;
            }
            Vec a = n->invMtx * start;
            if (n->invWorldValid == 0) {
                const NodeMtx& t = NodeMtx(n->world);
                n->invWorld = t.inverse();
                n->invWorldValid = 1;
            }
            Vec b = n->invWorld * to;
            for (u32 j = 0; j < n->dobjs.size; j++) {
                DObjNode* d = &n->dobjs[j];
                if (filter == 0 || filter->TestDObj(*d->ref->src, d->dobj)) {
                    T_80385FA0* h = new T_80385FA0(*d->ref, a, b, radius);
                    if (h->tri != 0) {
                        if (hit != 0) {
                            delete hit;
                        }
                        hit = h;
                        node = n;
                        part = (CollHitPart*)d;
                        b.x = hit->pos.x; b.y = hit->pos.y; b.z = hit->pos.z;
                        {
                            NodeMtx m(n->world);
                            Vec w = m * b;
                            Vec* pw = &w;
                            pos.x = pw->x; pos.y = pw->y; pos.z = pw->z;
                        }
                        to.x = pos.x; to.y = pos.y; to.z = pos.z;
                        {
                            const Vec3* v = &hit->nrm;
                            NodeMtx m2(n->world);
                            nrm = m2.multSR(*v);
                        }
                    } else {
                        delete h;
                    }
                }
            }
        }
    }
    }
}

/* Face's copy ctor: its caller in the DOL is vector<Face>'s construct (game/fl_pobjdesc.cpp), the link kept this file's copy. The body
 * is the implicit one (the constant vptr store of the polymorphic element, vtable __vt__14PObjDescVertex, and the array copy of Pair[8]):
 * most likely a function between CollHit's and Node's ctors copied a Face and the link dropped it. Nothing tells what it was, so the
 * ctor is written out over local types with the layout of game/pobjdesc.h's */

struct Pair { f32 a, b; Pair(const Pair& o) : a(o.a), b(o.b) {} };
struct PObjDescVertex {
    virtual void f();
    u32 x4, x8, xc;
    f32 f10, f14, f18, f1c, f20, f24;
    Pair p[8];
    u32 x68, x6c;
};
struct Face {
    PObjDescVertex e0, e1, e2;
    f32 f150, f154, f158;
    Face(const Face& o);
};
Face::Face(const Face& o)
    : e0(o.e0), e1(o.e1), e2(o.e2), f150(o.f150), f154(o.f154), f158(o.f158) {}

/* CollJObj::Node's ctor from a joint: the matrix record, then one DObjNode per DObj the filter accepts (counted first). */
#include "sysdolphin/baselib/dobj.h"

static inline MtxPtr GetMtxPtr(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x47C, "jobj");
    }
    SetupMatrix(jobj);
    return jobj->mtx;
}

CollJObj::Node::Node(const HSD_Joint* src, HSD_JObj* jobj, Key* filter) : CollMtxRec(GetMtxPtr(jobj)), joint(src), jobj(jobj)
{
    s32 count;
    HSD_DObjDesc* n = src->u.dobjdesc;
    HSD_DObj* c;
    HSD_DObjDesc* n2;
    HSD_DObj* c2;

    count = 0;
    for (c = jobj->u.dobj; c != NULL; c = c->next, n = n->next) {
        if (filter == NULL || filter->TestDObj(*n, c)) {
            count++;
        }
    }
    dobjs.reserve(count);
    for (c2 = jobj->u.dobj, n2 = src->u.dobjdesc; c2 != NULL; c2 = c2->next, n2 = n2->next) {
        if (filter == NULL || filter->TestDObj(*n2, c2)) {
            DObjNode* item;
            {
                HeapGuard g;
                item = new DObjNode(n2, c2);
            }
            dobjs.push_back(*item);
            delete item;
        }
    }
}

/* CollJObj::Node::DObjNode::DObjNode(HSD_DObjDesc*, HSD_DObj*) (RTTI __RTTI__Q38CollJObj4Node8DObjNode, base
 * SharedCollDObjDesc): the shared descriptor of the DObj desc, the DObj, and one CollDObj per texture object of its
 * material (CollJObj::Node's ctor builds one per accepted DObj) */

/* game/colldobj.h's CollDObj built for one TObj of the DObj's material: it follows the texture matrix */
static inline MtxPtr GetMtxPtr(HSD_TObj* t) { return t->mtx; }
inline CollDObj::CollDObj(HSD_TObj* t) : CollMtxRec(GetMtxPtr(t)), tobj(t) {}

CollJObj::Node::DObjNode::DObjNode(struct HSD_DObjDesc* desc, const struct HSD_DObj* d) : SharedCollDObjDesc(desc), dobj((struct HSD_DObj*)d)
{
    HSD_MObj* mobj = d->mobj;
    if (mobj != NULL && mobj->tobj != NULL) {
        HSD_TObj* q;
        u32 n = 0;
        for (q = mobj->tobj; q != NULL; q = q->next) {
            n++;
        }
        dobjs.reserve(n);
        for (q = d->mobj->tobj; q != NULL; q = q->next) {
            CollDObj* e;
            {
                HeapGuard g;
                e = new CollDObj(q);
            }
            dobjs.push_back(*e);
            delete e;
        }
    }
}

