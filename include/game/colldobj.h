#ifndef _GAME_COLLDOBJ_H_
#define _GAME_COLLDOBJ_H_

#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/kar_vec.h"

/*
 * the 0x9C-byte element of CollJObj::Node::DObjNode's vector<CollDObj> (no RTTI name; the name is the vector
 * units' own).  DObjNode's ctor fills one per texture object.  Copies go member by member (PSMTXCopy for the matrices), assignments by member assignment, hence the
 * matrices as structs.  Same layout as the first 0x9C bytes of CollJObj::Node
 * (game/colldobjdesc.h, which has the vector classes).
 */

/* a 3x4 matrix as a struct, so an assignment copies it by value */
typedef struct NodeMtx {
    Mtx m;
    NodeMtx() {}
    NodeMtx(MtxPtr o) { PSMTXCopy(o, m); }
    NodeMtx(const NodeMtx& o) { PSMTXCopy((MtxPtr)o.m, m); }
    NodeMtx inverse() const { NodeMtx r; PSMTXInverse((MtxPtr)m, r.m); return r; }
    Vec operator*(const Vec& v) const { Vec r(0.0f); PSMTXMultVec((MtxPtr)m, &v, &r); return r; }    /* a point */
    Vec multSR(const Vec3& v) const { Vec r(0.0f); PSMTXMultVecSR((MtxPtr)m, &v, &r); return r; }   /* a direction */
} NodeMtx;

/* the matrix record a joint's node and a texture object's record start with */
struct CollMtxRec {
    MtxPtr world;       /* 0x00 the matrix it follows */
    NodeMtx mtx;        /* 0x04 identity from the ctor */
    NodeMtx invWorld;   /* 0x34 inverse of *world, cached while invWorldValid; *world from the ctor */
    NodeMtx invMtx;     /* 0x64 inverse of mtx, cached while invMtxValid; *world from the ctor */
    mutable u8 invWorldValid;   /* 0x94 */
    mutable u8 invMtxValid;     /* 0x95 */

    CollMtxRec(MtxPtr m) : world(m), invWorld(m), invMtx(m), invWorldValid(0), invMtxValid(0) { PSMTXIdentity(mtx.m); }
};
struct CollDObj : CollMtxRec {
    struct HSD_TObj* tobj; /* 0x98 */
    CollDObj(struct HSD_TObj* t);
    ~CollDObj() {}
};

#endif
