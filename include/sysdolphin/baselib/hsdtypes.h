#ifndef _KAR_HSD_TYPES_H_
#define _KAR_HSD_TYPES_H_

/*
 * KAR (GKYE01) sysdolphin object layouts, type-only.
 *
 * This header holds the struct layouts of the HSD objects (Melee decomp
 * layout and field names, KAR differences marked "KAR:") and nothing else:
 * no prototypes, no inlines, no macros beyond the JObj flag bits. Game units
 * include it instead of carrying a local partial copy of HSD_JObj; the full
 * baselib headers (jobj.h, object.h, ...) include it too, so there is one
 * definition of every layout.
 *
 * Pointer members use struct tags so a unit may still define its own view
 * of an object this header only forward-declares (e.g. a local HSD_AObj).
 * Duplicate identical typedefs are legal under MWCC.
 */

#include "dolphin/gx/GXEnum.h"
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"

typedef struct HSD_Class HSD_Class;
typedef struct HSD_Obj HSD_Obj;
typedef struct HSD_JObj HSD_JObj;
typedef struct HSD_AObj HSD_AObj;
typedef struct HSD_DObj HSD_DObj;
typedef struct HSD_MObj HSD_MObj;
typedef struct HSD_TObj HSD_TObj;
typedef struct HSD_PObj HSD_PObj;
typedef struct HSD_LObj HSD_LObj;
typedef struct HSD_CObj HSD_CObj;
typedef struct HSD_WObj HSD_WObj;
typedef struct HSD_Material HSD_Material;
typedef struct HSD_PEDesc HSD_PEDesc;
typedef struct HSD_FObj HSD_FObj;
typedef struct HSD_RObj HSD_RObj;
typedef struct HSD_Spline HSD_Spline;
typedef struct HSD_SList HSD_SList;

/* 0x4: every HSD class instance starts with its class-info pointer. */
struct HSD_Class {
    /* 0x0 */ struct HSD_ClassInfo* class_info;
};

/* 0x8: reference-counted object header. */
struct HSD_Obj {
    /* 0x0 */ HSD_Class parent;
    /* 0x4 */ u16 ref_count;
    /* 0x6 */ u16 ref_count_individual;
};

/* HSD_JObj.flags bits */
#define JOBJ_SKELETON (1 << 0)
#define JOBJ_SKELETON_ROOT (1 << 1)
#define JOBJ_ENVELOPE_MODEL (1 << 2)
#define JOBJ_CLASSICAL_SCALE (1 << 3)
#define JOBJ_HIDDEN (1 << 4)
#define JOBJ_PTCL (1 << 5)
#define JOBJ_MTX_DIRTY (1 << 6)
#define JOBJ_LIGHTING (1 << 7)
#define JOBJ_TEXGEN (1 << 8)
#define JOBJ_BILLBOARD_FIELD 0xE00
#define JOBJ_BILLBOARD 0x200
#define JOBJ_VBILLBOARD 0x400
#define JOBJ_HBILLBOARD 0x600
#define JOBJ_RBILLBOARD 0x800
#define JOBJ_INSTANCE (1 << 12)
#define JOBJ_PBILLBOARD 0x2000
#define JOBJ_SPLINE (1 << 14)
#define JOBJ_FLIP_IK (1 << 15)
#define JOBJ_SPECULAR (1 << 16)
#define JOBJ_USE_QUATERNION (1 << 17)
#define JOBJ_NULL_OBJ (0 << 21)
#define JOBJ_JOINT1 (1 << 21)
#define JOBJ_JOINT2 (2 << 21)
#define JOBJ_EFFECTOR (3 << 21)
#define JOBJ_USER_DEF_MTX (1 << 23)
#define JOBJ_MTX_INDEP_PARENT (1 << 24)
#define JOBJ_MTX_INDEP_SRT (1 << 25)
#define JOBJ_ROOT_OPA (1 << 28)
#define JOBJ_ROOT_XLU (1 << 29)
#define JOBJ_ROOT_TEXEDGE (1 << 30)

/* 0x8: singly linked list node (HSD_SListAlloc/Append/Prepend). Same layout as Melee. */
struct HSD_SList {
    struct HSD_SList* next;
    void* data;
};

/* 0x40: joint description (the JObj loader's input). Same layout as Melee. */
typedef struct HSD_Joint {
    /*  +0 */ char* class_name;
    /*  +4 */ u32 flags;
    /*  +8 */ struct HSD_Joint* child;
    /*  +C */ struct HSD_Joint* next;
    /* +10 */ union HSD_Joint_u {
        struct HSD_DObjDesc* dobjdesc;      /* neither flag: the DObj desc list */
        struct HSD_Spline* spline;          /* JOBJ_SPLINE */
        struct HSD_SList* ptcl;             /* JOBJ_PTCL */
    } u;
    /* +14 */ Vec3 rotation;
    /* +20 */ Vec3 scale;
    /* +2C */ Vec3 position;
    /* +38 */ MtxPtr mtx;
    /* +3C */ struct HSD_RObjDesc* robjdesc;
} HSD_Joint;

/* 0x88: joint (scene-graph node). Same layout as Melee. */
struct HSD_JObj {
    /* 0x00 */ HSD_Obj object;
    /* 0x08 */ struct HSD_JObj* next;
    /* 0x0C */ struct HSD_JObj* parent;
    /* 0x10 */ struct HSD_JObj* child;
    /* 0x14 */ u32 flags;
    /* 0x18 */ union {
        struct HSD_SList* ptcl;     /* JOBJ_PTCL */
        struct HSD_DObj* dobj;      /* default */
        struct HSD_Spline* spline;  /* JOBJ_SPLINE */
    } u;
    /* 0x1C */ Quaternion rotate;   /* Euler x/y/z unless JOBJ_USE_QUATERNION */
    /* 0x2C */ Vec3 scale;
    /* 0x38 */ Vec3 translate;
    /* 0x44 */ Mtx mtx;
    /* 0x74 */ Vec3* scl;
    /* 0x78 */ MtxPtr envelopemtx;
    /* 0x7C */ struct HSD_AObj* aobj;
    /* 0x80 */ struct HSD_RObj* robj;
    /* 0x84 */ u32 id;
};

/* HSD_AObj.flags bits */
#define AOBJ_REWINDED (1 << 26)
#define AOBJ_FIRST_PLAY (1 << 27)
#define AOBJ_NO_UPDATE (1 << 28)
#define AOBJ_LOOP (1 << 29)
#define AOBJ_NO_ANIM (1 << 30)

/* 0x1C: animation player (one per animated object). Same layout as Melee. */
struct HSD_AObj {
    /* 0x00 */ u32 flags;
    /* 0x04 */ f32 curr_frame;
    /* 0x08 */ f32 rewind_frame;
    /* 0x0C */ f32 end_frame;
    /* 0x10 */ f32 framerate;
    /* 0x14 */ struct HSD_FObj* fobj;
    /* 0x18 */ struct HSD_Obj* hsd_obj;
};

/* HSD_DObj.flags bits (Melee) */
#define DOBJ_HIDDEN (1 << 0)

/* 0x18: display object (one mesh: material + polygon list). Same as Melee. */
struct HSD_DObj {
    /* 0x00 */ HSD_Class parent;
    /* 0x04 */ struct HSD_DObj* next;
    /* 0x08 */ struct HSD_MObj* mobj;
    /* 0x0C */ struct HSD_PObj* pobj;
    /* 0x10 */ struct HSD_AObj* aobj;
    /* 0x14 */ u32 flags;
};

/* 0x14: material colours. Same as Melee. */
struct HSD_Material {
    /* 0x00 */ GXColor ambient;
    /* 0x04 */ GXColor diffuse;
    /* 0x08 */ GXColor specular;
    /* 0x0C */ f32 alpha;
    /* 0x10 */ f32 shininess;
};

/* 0xC: pixel-engine (blend / z / alpha-compare) state. Same as Melee. */
struct HSD_PEDesc {
    /* 0x0 */ u8 flags;
    /* 0x1 */ u8 ref0;
    /* 0x2 */ u8 ref1;
    /* 0x3 */ u8 dst_alpha;
    /* 0x4 */ u8 type;
    /* 0x5 */ u8 src_factor;
    /* 0x6 */ u8 dst_factor;
    /* 0x7 */ u8 logic_op;
    /* 0x8 */ u8 z_comp;
    /* 0x9 */ u8 alpha_comp0;
    /* 0xA */ u8 alpha_op;
    /* 0xB */ u8 alpha_comp1;
};

/* 0x20: material object. Same as Melee. */
struct HSD_MObj {
    /* 0x00 */ HSD_Class parent;
    /* 0x04 */ u32 rendermode;
    /* 0x08 */ struct HSD_TObj* tobj;
    /* 0x0C */ struct HSD_Material* mat;
    /* 0x10 */ struct HSD_PEDesc* pe;
    /* 0x14 */ struct HSD_AObj* aobj;
    /* 0x18 */ struct _HSD_TExpTevDesc* tevdesc;
    /* 0x1C */ union HSD_TExp* texp;
};

/* 0xAC: texture object. Melee layout; the GX enum members are spelled as the
 * 4-byte integers src/lib/tobj.c (Matching) uses. */
/* a texture image (HSD_TObj.imagedesc / imagetbl[]). */
typedef struct HSD_ImageDesc {
    void* image_ptr;
    u16 width;
    u16 height;
    GXTexFmt format;
    u32 mipmap;
    f32 minLOD;
    f32 maxLOD;
} HSD_ImageDesc;

struct HSD_TObj {
    /* 0x00 */ HSD_Obj parent;
    /* 0x08 */ struct HSD_TObj* next;
    /* 0x0C */ s32 id;          /* GXTexMapID */
    /* 0x10 */ u32 src;         /* GXTexGenSrc */
    /* 0x14 */ u32 mtxid;
    /* 0x18 */ Quaternion rotate;
    /* 0x28 */ Vec3 scale;
    /* 0x34 */ Vec3 translate;
    /* 0x40 */ s32 wrap_s;      /* GXTexWrapMode */
    /* 0x44 */ s32 wrap_t;
    /* 0x48 */ u8 repeat_s;
    /* 0x49 */ u8 repeat_t;
    /* 0x4A */ u16 anim_id;     /* KAR: texanim lookup key (Melee padding), init 0xFFFF */
    /* 0x4C */ u32 flags;
    /* 0x50 */ f32 blending;
    /* 0x54 */ s32 magFilt;     /* GXTexFilter */
    /* 0x58 */ struct HSD_ImageDesc* imagedesc;
    /* 0x5C */ struct HSD_Tlut* tlut;
    /* 0x60 */ struct HSD_TexLODDesc* lod;
    /* 0x64 */ struct HSD_AObj* aobj;
    /* 0x68 */ struct HSD_ImageDesc** imagetbl;
    /* 0x6C */ struct HSD_Tlut** tluttbl;
    /* 0x70 */ u8 tlut_no;
    /* 0x74 */ Mtx mtx;
    /* 0xA4 */ u32 coord;       /* GXTexCoordID */
    /* 0xA8 */ struct HSD_TObjTev* tev;
};

/* 0x1C: polygon object. KAR: `aobj` at 0x18 (Melee keeps it in HSD_ShapeSet). */
/* PObj vertex attribute descriptors, terminated by attr GX_VA_NULL. Melee pobj.h. */
typedef struct HSD_VtxDescList {
    GXAttr attr;
    GXAttrType attr_type;
    s32 comp_cnt;
    s32 comp_type;
    u8 frac;
    u16 stride;
    void* vertex;
} HSD_VtxDescList;

struct HSD_PObj {
    /* 0x00 */ HSD_Class parent;
    /* 0x04 */ struct HSD_PObj* next;
    /* 0x08 */ struct HSD_VtxDescList* verts;
    /* 0x0C */ u16 flags;
    /* 0x0E */ u16 n_display;
    /* 0x10 */ u8* display;
    /* 0x14 */ union {
        struct HSD_JObj* jobj;            /* POBJ_SKIN */
        struct HSD_ShapeSet* shape_set;   /* POBJ_SHAPEANIM */
        struct HSD_SList* envelope_list;  /* POBJ_ENVELOPE */
    } u;
    /* 0x18 */ struct HSD_AObj* aobj;    /* KAR */
};

typedef struct HSD_LightPoint {
    f32 cutoff;
    u32 point_func;
    f32 ref_br;
    f32 ref_dist;
    u32 dist_func;
} HSD_LightPoint;

typedef struct HSD_LightSpot {
    f32 cutoff;
    u32 spot_func;
    f32 ref_br;
    f32 ref_dist;
    u32 dist_func;
} HSD_LightSpot;

typedef struct HSD_LightAttn {
    f32 a0;
    f32 a1;
    f32 a2;
    f32 k0;
    f32 k1;
    f32 k2;
} HSD_LightAttn;

/* Dolphin SDK opaque light object (GXStruct.h). */
#ifndef _KAR_GXLIGHTOBJ_
#define _KAR_GXLIGHTOBJ_
typedef struct _GXLightObj {
    u32 dummy[16];
} GXLightObj;
#endif

/* HSD_LObj.flags bits (Melee) */
#define LOBJ_TYPE_MASK 3
#define LOBJ_AMBIENT 0
#define LOBJ_INFINITE 1
#define LOBJ_POINT 2
#define LOBJ_SPOT 3
#define LOBJ_DIFFUSE (1 << 2)
#define LOBJ_SPECULAR (1 << 3)
#define LOBJ_ALPHA (1 << 4)
#define LOBJ_HIDDEN (1 << 5)
#define LOBJ_RAW_PARAM (1 << 6)

/* 0xD4: light object. Same as Melee. */
struct HSD_LObj {
    /* 0x00 */ HSD_Obj parent;
    /* 0x08 */ u16 flags;
    /* 0x0A */ u16 priority;
    /* 0x0C */ struct HSD_LObj* next;
    /* 0x10 */ GXColor color;
    /* 0x14 */ GXColor hw_color;
    /* 0x18 */ struct HSD_WObj* position;
    /* 0x1C */ struct HSD_WObj* interest;
    /* 0x20 */ union {
        HSD_LightPoint point;
        HSD_LightSpot spot;
        HSD_LightAttn attn;
    } u;
    /* 0x38 */ f32 shininess;
    /* 0x3C */ Vec3 lvec;
    /* 0x48 */ struct HSD_AObj* aobj;
    /* 0x4C */ s32 id;             /* GXLightID */
    /* 0x50 */ GXLightObj lightobj;
    /* 0x90 */ s32 spec_id;
    /* 0x94 */ GXLightObj spec_lightobj;
};

#define PROJ_PERSPECTIVE 1
#define PROJ_FRUSTUM 2
#define PROJ_ORTHO 3

typedef struct HSD_RectF32 {
    f32 xmin;
    f32 xmax;
    f32 ymin;
    f32 ymax;
} HSD_RectF32;

typedef struct HSD_Scissor {
    u16 left;
    u16 right;
    u16 top;
    u16 bottom;
} HSD_Scissor;

/* 0x9C: camera object. Same as Melee through proj_mtx (0x88); KAR adds the
 * eye vector at 0x8C (HSD_CObjSetupViewingMtx / GetEyeVector). */
struct HSD_CObj {
    /* 0x00 */ HSD_Obj parent;
    /* 0x08 */ u32 flags;
    /* 0x0C */ HSD_RectF32 viewport;
    /* 0x1C */ HSD_Scissor scissor;
    /* 0x24 */ struct HSD_WObj* eyepos;
    /* 0x28 */ struct HSD_WObj* interest;
    /* 0x2C */ union {
        f32 roll;
        Vec3 up;
    } u;
    /* 0x38 */ f32 near;
    /* 0x3C */ f32 far;
    /* 0x40 */ union {
        struct {
            f32 fov;
            f32 aspect;
        } perspective;
        struct {
            f32 top;
            f32 bottom;
            f32 left;
            f32 right;
        } frustum;
        struct {
            f32 top;
            f32 bottom;
            f32 left;
            f32 right;
        } ortho;
    } projection_param;
    /* 0x50 */ u8 projection_type;
    /* 0x54 */ Mtx view_mtx;
    /* 0x84 */ struct HSD_AObj* aobj;
    /* 0x88 */ Mtx* proj_mtx;
    /* 0x8C */ Vec3 eyevec;        /* KAR */
    /* 0x98 */ struct HSD_GObj* gobj; /* KAR: the GObj that owns this CObj (camCreate stores the camera's GObj here
                                     * after GObj_AddObject; cmlib reads its CmCamera user_data through it); sized by CObjInfoInit */
};

#endif
