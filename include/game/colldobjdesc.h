#ifndef _GAME_COLLDOBJDESC_H_
#define _GAME_COLLDOBJDESC_H_

#include "game/kar_list.h"
#include "game/colldobj.h"
#include "msl/vector_t.h"
#include "msl/tree_t.h" /* first: the instances come out in the order of the templates */
#include "msl/list_t.h"
extern "C" {
#include "game/collbox.h"
}

/*
 * the shared collision DObj descriptors (0x80386C5C-0x80388300).  Include AFTER "types.h" and
 * `#pragma cplusplus on`.
 *
 *   CollDObjDesc                  a DObj's collision triangles + bounds (0x30)
 *   SharedCollDObjDesc::Reference a CollDObjDesc plus its use count (0x34); every SharedCollDObjDesc handle points at one
 *                                 node of the global list of them, var_sharedCollDObjDescList
 */

class CollDObjDesc {
public:
    typedef ::Tri Tri; /* a collision triangle (0x70; game/collbox.h) */
    typedef ::Box Box; /* the bounding box of the triangles (Box_Merge grows one) */
    CollDObjDesc(struct HSD_DObjDesc* src);
    virtual ~CollDObjDesc() {}
    struct HSD_DObjDesc* src; /* the DObj desc it was built from (the ctor decodes its PObjDesc list; the SharedCollDObjDesc
                               * ctor's lookup key; CollJObj::Node's ctor passes the joint's DObjDesc) */
    Vector<Tri> tris;     /* 0x08 the triangles (the segment query, T_80385FA0's ctor, walks them) */
    Box box;              /* 0x14 their bounds (T_80385FA0's ctor) */
};
/* the segment query's result (0x20; game/a2d_base.h's CollHit holds one): the triangle hit, the contact point and normal in
 * the node's space, and what was hit (0 the face, 1..3 an edge, 4..6 a corner) */
struct T_80385FA0 {
    const Tri* tri;
    Vec pos;
    Vec nrm;
    s32 kind;
    /* the segment start -> end, swept with radius r, against the DObj's triangles (tri NULL: no hit) */
    T_80385FA0(const CollDObjDesc& mesh, const Vec& start, const Vec& end, f32 r);
};
extern "C" void CollDObjDesc_DrawTris(const CollDObjDesc& desc);

class SharedCollDObjDesc {
public:
    class Reference : public CollDObjDesc {
    public:
        Reference(struct HSD_DObjDesc* src) : CollDObjDesc(src), count(0) {}
        virtual ~Reference() {}
        s32 count;
    };
    typedef std::list<Reference> List;
    /* the dtor drops the use and erases the node at 0 */
    virtual ~SharedCollDObjDesc();
    List::iterator ref; /* the handle's node of the list */
    /* find src's Reference in the list, or build one and add it; add a use (game/a2d_colldobjdesc.cpp) */
    SharedCollDObjDesc(struct HSD_DObjDesc* src);
    SharedCollDObjDesc(const SharedCollDObjDesc& src) : ref(src.ref) { ref->count++; }
    /* unless o is this handle, take o's node and add a use (the old node keeps its count) */
    SharedCollDObjDesc& operator=(const SharedCollDObjDesc& o);
};


/*
 * CollJObj::Node::DObjNode (__vt__Q38CollJObj4Node8DObjNode, 0x18; dtor __dt__Q38CollJObj4Node8DObjNodeFv,
 * DObjNode(desc, dobj) builds one) as the vector<DObjNode> members see it: the SharedCollDObjDesc handle, the DObj, and its
 * vector<CollDObj>.  Its copy constructor is the implicit one (memberwise: handle copy, dobj, vector copy); the
 * insert / reserve helpers insert__40__vector_data<Q38CollJObj4Node8DObjNode>FPQ38CollJObj4Node8DObjNodeUlRCQ38CollJObj4Node8DObjNode / reserve__40__vector_data<Q38CollJObj4Node8DObjNode>FUl inline it, CollJObj::Node::DObjNode::DObjNode is its out-of-line copy
 * (__ct__Q38CollJObj4Node8DObjNodeFRCQ38CollJObj4Node8DObjNode) and defines COLLJOBJ_DOBJNODE_COPY_DECL.
 */

/* CollDObj, the element of DObjNode's vector: game/colldobj.h */

typedef Vector<CollDObj> DObjVector;

struct CollJObj {
    /* CollJObj::Key (RTTI __RTTI__Q28CollJObj3Key, vtable __vt__Q28CollJObj3Key: two slots): the filter the node
     * builders take (CollJObj's ctor tests each joint, Node's each DObj with its desc). The defaults
     * accept everything; the Course's CollKey* override slot 0. */
    class Key {
    public:
        virtual bool TestDObj(const struct HSD_DObjDesc& desc, struct HSD_DObj* dobj) { return true; }
        virtual bool TestJoint(const struct HSD_Joint* joint, struct HSD_JObj* jobj) { return true; }
    };
    /* CollJObj::Node (0xAC; the class name from its nested DObjNode's RTTI): a joint of the collision tree with its
     * matrices and one DObjNode per DObj (its ctor). JObjNode names it too (the typedef below). */
    struct Node : CollMtxRec {
        struct DObjNode : SharedCollDObjDesc {
            struct HSD_DObj* dobj; /* 0x08 the DObj it was built for (the ctor; CollJObj::Key::TestDObj's dobj) */
            DObjVector dobjs;
            /* one CollDObj per matrix of the DObj's chain (game/a2d_colljobj.cpp; CollJObj::Node's ctor builds them) */
            DObjNode(struct HSD_DObjDesc* desc, const struct HSD_DObj* dobj);
            virtual ~DObjNode() {}
#ifdef COLLJOBJ_DOBJNODE_COPY_DECL
            DObjNode(const DObjNode& o);
#endif
            /* the member every node calls on its DObjNodes (the .data PMF lbl_804F4C70 that DebugDraw__Q28CollJObj4NodeFv
             * calls): runs CollDObjDesc_DrawTris on the shared descriptor */
            void DrawTris();
        };
        Node(const struct HSD_Joint* desc, struct HSD_JObj* jobj, Key* filter);
        const struct HSD_Joint* joint;  /* 0x98 the joint desc (the ctor) */
        struct HSD_JObj* jobj;          /* 0x9C the joint (the ctor) */
        Vector<DObjNode> dobjs;         /* 0xA0 one DObjNode per DObj the ctor's filter accepts */
        /* the two members CollJObj calls on every node through the .data PMFs lbl_804F4C58 (JObjNodeVector_Update) and
         * lbl_804F4C64 (JObjNodeVector_DebugDraw): set up the joint's matrix and take it (as Node::fn_CopyWorldMtx does), and load the
         * joint's matrix for drawing and call DrawTris__Q38CollJObj4Node8DObjNodeFv on each DObjNode */
        void UpdateMtx();
        void DebugDraw();
        /* take the joint's matrix (mtx = *world) and clear the cached inverses; the .data PMFs lbl_804C7970
         * (a2d_gamesession), lbl_804EFB88 (a2d_grenademgr.cpp) and lbl_804F0748 (a2d_kurakko) point at it */
        void fn_CopyWorldMtx();
    };
    /* one Node per usable joint of the two trees that the filter accepts */
    CollJObj(struct HSD_Joint* desc, struct HSD_JObj* jobj, Key* filter);
    Vector<Node> nodes;
};
typedef Vector<CollJObj::Node> JObjNodeVector;
typedef CollJObj::Node::DObjNode DObjNode;
extern "C" {
void JObjNodeVector_Update(JObjNodeVector* self);     /* every node takes its joint's matrix */
void JObjNodeVector_DebugDraw(JObjNodeVector* self);  /* draws every node's triangles */
}

/* vector<CollJObj::Node::DObjNode> (msl/vector_t.h's Vector: the default ctor zeroes it) */
typedef Vector<DObjNode> DObjNodeVector;

/* JObjNode, the name the C units and a2d_base.h's CollHit use for CollJObj::Node */
typedef CollJObj::Node JObjNode;

#endif
