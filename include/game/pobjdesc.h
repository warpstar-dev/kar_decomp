#ifndef _GAME_POBJDESC_H_
#define _GAME_POBJDESC_H_

/*
 * The display-list vertex decoder of the a2d collision builders (game/fl_pobjdesc.cpp).
 *
 *   HSD_VtxDescList  one vertex attribute of a PObj's descriptor list (0x18; attr 0xFF ends the list):
 *             GX attr (9 pos, 0xA nrm, 0xB/0xC clr0/1, 0xD..0x14 tex0..7), index type (3 = 16-bit index),
 *             component count / type (comp 0..4: u8 / s8 / u16 / s16 / f32), fixed-point frac, the array
 *   VtxMask   the bitset<12> of attributes to decode (bit 0 pos, 1 nrm, 2 clr.., 2 << n texn)
 *   PObjDescVertex  one decoded vertex (0x70, RTTI-named, polymorphic): flags of the decoded attributes, its HSD_VtxDescList,
 *             pos / nrm / 8 tex coords / 2 colors; the default ctor and the decoding one. Vtx is its short name
 *   Face      a triangle: PObjDescVertex copies of its three corners + its normal (0x15C); FaceVector is the vector of them
 *
 * One struct per object for both languages (collbox.h pattern): C sees PObjDescVertex's vptr as `vt`; C++ declares the virtual dtor and
 * the ctors (none is emitted by an includer).
 */

#include "types.h"

struct HSD_VtxDescList; /* sysdolphin/baselib/hsdtypes.h */

#include "dolphin/mtxtypes.h"

#include "game/kar_cpp.h"
#include "game/kar_vec.h"

struct VtxMask {
    u32 bits;
    VtxMask(u32 b) : bits(b) {}
};

/*
 * PObjDescVertex (RTTI __RTTI__14PObjDescVertex, no base list; vtable __vt__14PObjDescVertex, one slot: the dtor
 * __dt__14PObjDescVertexFv): one decoded vertex (0x70). C sees the vptr as `vt`; C++ declares the virtual dtor.
 */
struct PObjDescVertex {
    struct TexCoord {
        f32 s, t;
        TexCoord() {}
        TexCoord(const TexCoord& o) : s(o.s), t(o.t) {}
    };
    struct Color {
        u8 c[4];        /* r, g, b, a */
        Color() {}
        Color& operator=(const Color& o)
        {
            c[0] = o.c[0];
            c[1] = o.c[1];
            c[2] = o.c[2];
            c[3] = o.c[3];
            return *this;
        }
    };
    PObjDescVertex() : flags(0), desc(0), dl_addr(0) {}
    PObjDescVertex(const struct HSD_VtxDescList* d, const u8** pp, VtxMask mask = VtxMask(0xFFF));   /* the decoder */
    virtual ~PObjDescVertex() {}
    u32 flags;          /* 0x04 the decoded attributes (VtxMask bits) */
    const struct HSD_VtxDescList* desc;  /* 0x08 */
    const u8* dl_addr;  /* 0x0C: the vertex's address in the display list */
    Vec pos;          /* 0x10 */
    Vec nrm;          /* 0x1C */
    TexCoord tex[8];    /* 0x28 */
    Color clr[2];       /* 0x68 */
};

typedef PObjDescVertex Vtx; /* the decoded vertex by its short name */

/* a triangle: PObjDescVertex copies of its three corners + its normal (0x15C) */
struct Face {
    PObjDescVertex v[3];    /* built by __ct__14PObjDescVertexFv, destroyed by __dt__14PObjDescVertexFv */
    Vec n;                /* 0x150 */
    Face(const Vtx* a, const Vtx* b, const Vtx* c);
    ~Face() {}
};

#include "msl/vector_t.h"
struct HSD_PObjDesc;

/* the faces a PObjDesc chain's display lists are decoded into (CollDObjDesc's ctor builds its triangles from a DObjDesc's list) */
struct FaceVector : Vector<Face> {
    FaceVector(struct HSD_PObjDesc* pobj);
};

extern "C" {
u8 Face_FindSharedEdge(Face* a, Face* b, u8* ea, u8* eb);
}

#endif
