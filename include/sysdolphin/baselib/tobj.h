#ifndef _KAR_HSD_TOBJ_H_
#define _KAR_HSD_TOBJ_H_

/*
 * KAR tobj.h subset: the texture-object class (lib/tobj.c). Layout and names as in Melee's
 * sysdolphin/baselib/tobj.h; KAR adds `update` at 0x48 (TObjInfoInit stores TObjUpdateFunc there
 * and TObjAnim passes it to HSD_AObjInterpretAnim). struct HSD_TObj: sysdolphin/baselib/hsdtypes.h.
 */

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/hsdtypes.h>

#include "dolphin/gxcolor.h"

typedef struct HSD_TObjDesc HSD_TObjDesc;

/* tobj.c's descriptor / palette / TEV / texture-anim types (Melee tobj.h names) */
typedef struct HSD_Tlut {
    void* lut;
    s32 fmt;
    u32 tlut_name;
    u16 n_entries;
} HSD_Tlut;

typedef struct HSD_TObjTev {
    u8 color_op;
    u8 alpha_op;
    u8 color_bias;
    u8 alpha_bias;
    u8 color_scale;
    u8 alpha_scale;
    u8 color_clamp;
    u8 alpha_clamp;
    u8 color_a, color_b, color_c, color_d;
    u8 alpha_a, alpha_b, alpha_c, alpha_d;
    GXColor konst, tev0, tev1;
    u32 active;
} HSD_TObjTev;

typedef struct HSD_TexLODDesc {
    s32 minFilt;
    f32 LODBias;
    u8 bias_clamp;
    u8 edgeLODEnable;
    s32 max_anisotropy;
} HSD_TexLODDesc;

struct HSD_TObjDesc {
    char* class_name;
    HSD_TObjDesc* next;
    u32 id;
    u32 src;
    Vec3 rotate;
    Vec3 scale;
    Vec3 translate;
    s32 wrap_s;
    s32 wrap_t;
    u8 repeat_s;
    u8 repeat_t;
    u32 blend_flags;
    f32 blending;
    s32 magFilt;
    HSD_ImageDesc* imagedesc;
    void* tlutdesc;
    HSD_TexLODDesc* lod;
    void* tev;
};

typedef struct HSD_TexAnim {
    struct HSD_TexAnim* next;
    s32 id;
    struct HSD_AObjDesc* aobjdesc;
    HSD_ImageDesc** imagetbl;
    HSD_Tlut** tluttbl;
    u16 n_imagetbl;
    u16 n_tluttbl;
} HSD_TexAnim;


/* 0x4C */
typedef struct HSD_TObjInfo {
    /* 0x00 */ HSD_ClassInfo parent;
    /* 0x3C */ void (*make_mtx)(HSD_TObj* tobj);
    /* 0x40 */ int (*load)(HSD_TObj* tobj, struct HSD_TObjDesc* desc);
    /* 0x44 */ void (*make_texp)(HSD_TObj* tobj, u32 lightmap, u32 lightmap_done, union HSD_TExp** c,
                                 union HSD_TExp** a, union HSD_TExp** list);
    /* 0x48 */ HSD_ObjUpdateFunc update; /* KAR */
} HSD_TObjInfo;

#define HSD_TOBJ_INFO(i) ((HSD_TObjInfo*) (i))
#define HSD_TOBJ_METHOD(o) HSD_TOBJ_INFO(HSD_CLASS_METHOD(o))

/* Melee tobj.h HSD_TlutDesc: a palette description (lut, GXTlutFmt, GXTlut, entry count). psdisp's particle draw
 * (psDispParticles) fills one on the stack for C4/C8 textures. */
typedef struct HSD_TlutDesc {
    void* lut;
    s32 fmt;
    u32 tlut_name;
    u16 n_entries;
} HSD_TlutDesc;

struct HSD_TObj;
void HSD_TObjRemoveAnimAll(struct HSD_TObj* tobj);
void HSD_TObjReqAnimAllByFlags(struct HSD_TObj* tobj, f32 startframe, u32 flags);
struct HSD_TObj* _HSD_TObjGetCurrentByType(struct HSD_TObj* from, u32 mapping);
s32 HSD_Index2TexMtx(u32 x);
s32 HSD_Index2TexMap(u32 x);
#ifdef __cplusplus
extern "C" {
#endif
struct HSD_ClassInfo;
void HSD_TObjRemoveAll(struct HSD_TObj* tobj);
struct HSD_TObj* HSD_TObjAlloc(void);
void HSD_TObjFree(struct HSD_TObj* tobj);
struct HSD_ImageDesc* HSD_ImageDescAlloc(void);
void HSD_TObjAddAnimAll(struct HSD_TObj* tobj, struct HSD_TexAnim* texanim);
struct HSD_TObj* HSD_TObjLoadDesc(struct HSD_TObjDesc* td);

struct HSD_ImageDesc;
struct HSD_TObj;
void HSD_TObjAnim(struct HSD_TObj* tobj);
void HSD_TObjAnimAll(struct HSD_TObj* tobj);
void HSD_TObjSetupTextureCoordGen(struct HSD_TObj* tobj);
void HSD_TObjSetupVolatileTev(struct HSD_TObj* tobj, u32 rendermode);
s32 HSD_TObjAssignResources(struct HSD_TObj* tobj_top);
void HSD_TObjSetup(struct HSD_TObj* tobj);
s32 HSD_TGTex2Index(s32 x);
void HSD_TObjInsertNext(struct HSD_TObj* tobj, struct HSD_TObj* n);
void HSD_TObjSetDefaultClass(struct HSD_ClassInfo* info);
void HSD_ImageDescCopyFromEFB(struct HSD_ImageDesc* idesc, u16 origx, u16 origy, u8 clear, s32 sync);

struct HSD_TObj;
struct HSD_TObj* HSD_TObjGetNext(struct HSD_TObj* tobj);
void HSD_ImageDescFree(struct HSD_ImageDesc* idesc);
void* HSD_TObjTevAlloc(void);
void* HSD_TObjTevLoadDesc(void* tevdesc);
s32 HSD_TexCoordID2TexGenSrc(u32 x);
s32 HSD_TexCoord2Index(u32 x);
s32 HSD_TexMtx2Index(s32 x);
void* HSD_TlutAlloc(void);
HSD_Tlut* HSD_TlutLoadDesc(void* tlutdesc);
void TObjInfoInit(void);
void HSD_TlutRemove(struct HSD_Tlut* tlut);

#ifdef __cplusplus
}
#endif

#endif
