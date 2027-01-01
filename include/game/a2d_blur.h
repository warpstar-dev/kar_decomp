#ifndef _GAME_A2D_BLUR_H_
#define _GAME_A2D_BLUR_H_

/*
 * The motion-blur trails (names from the RTTI):
 *   SlideBlur            : ObjCollect<SlideBlur>            (__vt__9SlideBlur 804BDE78, base 804BDE38)
 *   SimpleBlurMgr::Blur  : ObjCollect<SimpleBlurMgr::Blur>  (__vt__Q213SimpleBlurMgr4Blur 804DBEA0, base 804DBEC8);
 *                          only the ObjCollect slots (its dtor SimpleBlurMgr::Blur::~Blur frees the edge array).
 * Both keep their trail at +0x0C as a resizable array of BlurEdge (edges.resize(n) grows it with zeroed
 * edges or drops the tail; its dtor frees it). Layouts from the ctors: __ct__9SlideBlurFUcUl
 * (a2d_effect_slideblur.cpp) and the inline SimpleBlurMgr::Blur ctor __ct__12KirbySpeedUpFP9KirbyWork expands. Members are
 * named only where the code says what they are, the rest xNN.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_color.h"
#include "game/objcollect.h"
#include "game/kar_vec.h"


/* One step of a trail: two points (0.0f until set). Structural name. */
struct BlurEdge {
    Vec a;
    Vec b;
};                          /* 0x18 */

/* The trail array, a vector of edges: resize appends BlurEdge() (its instances are in tu_802FE890); the dtor is in a2d_gamemodeoperate.cpp. */
#include "msl/vector_t.h"
typedef Vector<BlurEdge> BlurEdges;

/* the joints of the target model a blur follows (names from the asserts of a2d_effect_slideblur.cpp) */
enum EffectSlideBlurPoint {
    EffectSlideBlurPoint_Front, /* "OBI_F*" */
    EffectSlideBlurPoint_Rear,  /* "OBI_B*" */
    EffectSlideBlurPoint_Right, /* "OBI_R*" */
    EffectSlideBlurPoint_Left   /* "OBI_L*" */
};

/* SlideBlur : ObjCollect<SlideBlur> (__ct__9SlideBlurFUcUl(self, blend, num): num edges, 0x26 (blend set) or 0x2A when
 * 0; SlideBlur::SlideBlur is the ctor with a target Kirby, a2d_effect_slideblur.cpp). Each update
 * (EffectSlideBlurMgr_UpdateObject) stores cur at edges.data[head], advances head around the ring and moves every
 * stored edge by shift; EffectSlideBlurMgr_RenderObject draws the newest count edges as a strip. */
typedef struct SlideBlur : ObjCollect<struct SlideBlur> {
    SlideBlur(u8 blend, u32 num);
    SlideBlur(class KirbyHandle* target, u8 blend, u32 num);
    ~SlideBlur() {}
    BlurEdges edges;        /* 0x0C resized to num: the ring of stored edges */
    u8 visible;             /* 0x18 ctor 1; EffectSlideBlurMgr_RenderObject draws only while it is set (KirbyHammer / Kirby clear it and count) */
    u16 head;               /* 0x1A ctor 0; the ring slot the next edge goes to (wraps at edges.size) */
    u16 count;              /* 0x1C ctor 0; the number of stored edges (up to edges.size; 0 clears the trail) */
    u16 num;                /* 0x1E ctor argument (when 0: 0x26 with blend, else 0x2A): the edge count */
    Color color;             /* 0x20 the colour at the newest edge (EffectSlideBlurMgr_UpdateObject: baseColor with fade in the alpha when blend is set, else faded from white) */
    Color tailColor;         /* 0x24 the colour EffectSlideBlurMgr_RenderObject blends to along the trail; ctor 0,0,0,0 (blend set) or
                             * 0xFF,0xFF,0xFF,0 */
    Color baseColor;         /* 0x28 ctor 0x64,0x64,0x64,0xFF (blend set) or 0xA0,0xA0,0xA0,0xFF */
    BlurEdge cur;           /* 0x2C ctor 0.0f; the edge the next update stores (EffectSlideBlurMgr_CalculateTransform from the target's joints;
                             * KirbyHammer's Update, Update__11KirbyHammerFUc8F32Valuebf, stores its own ends) */
    Vec shift;              /* 0x44 ctor 0.0f; added to every stored edge each update (KirbyHammer: work->vel) */
    class KirbyHandle* target; /* 0x50 __ct__9SlideBlurFUcUl 0; SlideBlur::SlideBlur's argument: the Kirby the trail follows */
    u8 blend;               /* 0x54 ctor argument: EffectSlideBlurMgr_RenderObject draws with GX_BM_BLEND when set, GX_BM_SUBTRACT when clear */
    u8 var_manualCur;                       /* 0x55: set with `cur` by the owner (KirbyHammer): the blur runs without a target joint */
    u8 x56[2];
    Vec jointPos[4];        /* 0x58 built with __construct_array(.., __ct__3VecFv, 0, 0xC, 4); SlideBlur::SlideBlur: the joints'
                             * positions relative to the target's root joint, by EffectSlideBlurPoint */
    struct HSD_JObj* jobjTbl_[4]; /* 0x88 SlideBlur::SlideBlur: the target model's joints, by EffectSlideBlurPoint */
    f32 fade;               /* 0x98 ctor 0.0f; 0..1, rises while the target's IsPushing is set and falls otherwise (EffectSlideBlurMgr_UpdateObject);
                             * scales color */
} SlideBlur;                /* 0x9C */

extern "C" {
/* a2d_effect_slideblur.cpp: the edge from the target's joints (returns 1 - |facing . dir|), one update (fade, colour, ring insert),
 * the draw */
f32 EffectSlideBlurMgr_CalculateTransform(SlideBlur* self, Vec* left, Vec* right, Vec* dir);
void EffectSlideBlurMgr_UpdateObject(SlideBlur* self);
void EffectSlideBlurMgr_RenderObject(SlideBlur* self);
/* the manager's update / draw over every SlideBlur (GameEffect::slideBlur; the bodies only walk the ObjCollect list) */
void EffectSlideBlurMgr_UpdateAllObjects(struct EffectSlideBlurMgr* self);
void EffectSlideBlurMgr_RenderAllObjects(struct EffectSlideBlurMgr* self);
}

/* SimpleBlurMgr::Blur : ObjCollect<SimpleBlurMgr::Blur> (C: SimpleBlurMgr_Blur). The ctor zeroes the array, sets
 * the bytes below and resizes the array to 0x20 edges. */
extern "C++" {
class SimpleBlurMgr {
public:
    struct Blur;            /* (SimpleBlurMgr's own members are not known) */
};
struct SimpleBlurMgr::Blur : ObjCollect<SimpleBlurMgr::Blur> {
    Blur() : x1A(0), x1C(0)
    {
        x1E.r = 0xFF; x1E.g = 0; x1E.b = 0xFF; x1E.a = 0xC0;
        x22.r = 0xFF; x22.g = 0xFF; x22.b = 0; x22.a = 0;
        edges.resize(0x20);
    }
    virtual ~Blur()
 {}

    BlurEdges edges;        /* 0x0C */
    u8 x18;                 /* 0x18 KirbySpeedUp sets 1 after the ctor */
    u8 pad19;
    u16 x1A;                /* 0x1A ctor 0 */
    u16 x1C;                /* 0x1C ctor 0 */
    GXColor x1E;            /* 0x1E ctor (0xFF, 0, 0xFF, 0xC0) */
    GXColor x22;            /* 0x22 ctor (0xFF, 0xFF, 0, 0) */
};                          /* 0x28 */
typedef SimpleBlurMgr::Blur SimpleBlurMgr_Blur;
}

extern "C" {
/* functions defined in the a2d files of this header's classes */
s32 ColorFade_StartScriptByKey(s32 *out, s32 key, s8 flag);
struct HSD_JObj;
void refractJObjDisp(struct HSD_JObj* jobj, Mtx vmtx, Mtx pmtx, u32 trsp_mask, u32 rendermode);
struct ColorFadeObj;

}

#endif
