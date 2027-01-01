#ifndef _KAR_HSD_LOBJ_H_
#define _KAR_HSD_LOBJ_H_

/* KAR lobj.h subset. HSD_LObj layout is the same as Melee (0xD4 bytes);
 * HSD_LObjInfo gains `update` at 0x40 (docs/idioms/hsd-kar-layouts.md §2). */

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/hsdtypes.h> /* HSD_LObj, light params, LOBJ_* */

#define MAX_GXLIGHT 9

#define LOBJ_DIFF_DIRTY (1 << 7)
#define LOBJ_SPEC_DIRTY (1 << 8)

typedef struct HSD_LightDesc HSD_LightDesc;
typedef struct HSD_LightAnim HSD_LightAnim;
struct HSD_WObjDesc;
struct HSD_WObjAnim;

typedef struct HSD_LightPointDesc {
    f32 ref_br;
    f32 ref_dist;
    u32 dist_func;
} HSD_LightPointDesc;

typedef struct HSD_LightSpotDesc {
    f32 cutoff;
    u32 spot_func;
    f32 ref_br;
    f32 ref_dist;
    u32 dist_func;
} HSD_LightSpotDesc;

/* Same as Melee. */
struct HSD_LightDesc {
    /* 0x00 */ char* class_name;
    /* 0x04 */ HSD_LightDesc* next;
    /* 0x08 */ u16 flags;
    /* 0x0A */ u16 attnflags;
    /* 0x0C */ GXColor color;
    /* 0x10 */ struct HSD_WObjDesc* position;
    /* 0x14 */ struct HSD_WObjDesc* interest;
    /* 0x18 */ union {
        void* p;
        f32* shininess;
        HSD_LightPointDesc* point;
        HSD_LightSpotDesc* spot;
        HSD_LightAttn* attn;
    } u;
};

struct HSD_LightAnim {
    HSD_LightAnim* next;
    HSD_AObjDesc* aobjdesc;
    struct HSD_WObjAnim* position_anim;
    struct HSD_WObjAnim* interest_anim;
};

typedef struct HSD_LObjInfo {
    HSD_ObjInfo parent;
    int (*load)(HSD_LObj* lobj, HSD_LightDesc* ldesc); /* 0x3C */
    HSD_ObjUpdateFunc update;                           /* 0x40 KAR */
} HSD_LObjInfo;

#define HSD_LOBJ(o) ((HSD_LObj*) (o))
#define HSD_LOBJ_INFO(i) ((HSD_LObjInfo*) (i))
#define HSD_LOBJ_METHOD(o) HSD_LOBJ_INFO(HSD_OBJECT_METHOD((o)))

#ifdef __cplusplus
extern "C" {
#endif
u32 HSD_LObjGetFlags(HSD_LObj* lobj);
void HSD_LObjSetInterest(HSD_LObj* lobj, Vec3* interest);

s32 HSD_LObjGetLightMaskDiffuse(void);

struct HSD_LObj;
struct GXColor;
void HSD_LObjAnim(struct HSD_LObj* lobj);
void HSD_LObjGetColor(struct HSD_LObj* lobj, struct GXColor* color);
BOOL HSD_LObjGetPosition(struct HSD_LObj* lobj, Vec3* position);

void HSD_LObjAddAnim(struct HSD_LObj* lobj, HSD_LightAnim* lanim);

void HSD_LObjSetPosition(HSD_LObj* lobj, Vec3* position);
void HSD_LObjSetCurrentAll(HSD_LObj* lobj);
HSD_LObj* HSD_LObjLoadDesc(HSD_LightDesc* ldesc);
BOOL HSD_LObjGetInterest(HSD_LObj* lobj, Vec3* interest);
void HSD_LObjSetDefaultClass(HSD_LObjInfo* info);
struct HSD_LObj* HSD_LObjAlloc(void);
void HSD_LObjClearFlags(HSD_LObj* lobj, u16 flags);
void HSD_LObjAddCurrent(HSD_LObj* lobj);
void HSD_LObjAddAnimAll(HSD_LObj* lobj, HSD_LightAnim* lanim);
void HSD_LObjSetFlags(HSD_LObj* lobj, u16 flags);
/* the definitions' forms (lobj.c) */
void HSD_LObjAnimAll(HSD_LObj* lobj);
void HSD_LObjReqAnimAll(HSD_LObj* lobj, f32 startframe);

s32 HSD_LObjGetLightMaskAlpha(void);
s32 HSD_LObjGetLightMaskSpecular(void);
void HSD_LObjSetupSpecularInit(MtxPtr pmtx);

struct HSD_LObj;
s32 HSD_LObjGetLightMaskAttnFunc(void);
struct HSD_LObj* HSD_LObjGetActiveByID(u32 id);
void HSD_LObjReqAnim(struct HSD_LObj* lobj, f32 startframe);
void HSD_LObjGetLightVector(struct HSD_LObj* lobj, Vec3* dir);
struct HSD_LObj* HSD_LObjGetCurrentByType(u16 flags);
s32 HSD_Index2LightID(u32 index);
HSD_LObj* HSD_LObjGetActiveByIndex(s32 idx);
void LObjUpdateFunc(struct HSD_LObj* lobj, s32 type, HSD_ObjData* val);
s32 HSD_LObjGetNbActive(void);
void HSD_LObjRemoveAll(HSD_LObj* lobj);
void HSD_LObjSetColor(HSD_LObj* lobj, GXColor color);
void HSD_LObjSetup(HSD_LObj* lobj, GXColor color, f32 shininess);
void HSD_LObjDeleteCurrent(HSD_LObj* lobj);
void HSD_LObjDeleteCurrentAll(HSD_LObj* lobj);
HSD_WObj* HSD_LObjGetInterestWObj(HSD_LObj* lobj);
HSD_WObj* HSD_LObjGetPositionWObj(HSD_LObj* lobj);
u32 HSD_LightID2Index(s32 id);
void HSD_LObjSetupInit(HSD_CObj* cobj);

#ifdef __cplusplus
}
#endif

static inline void HSD_LObjSetNext(HSD_LObj* lobj, HSD_LObj* next)
{
    lobj ? (void) 0 : __assert("lobj.h", 0x12D, "lobj");
    lobj->next = next;
}

static inline u8 HSD_LObjGetPriority(HSD_LObj* lobj)
{
    lobj ? (void) 0 : __assert("lobj.h", 0x163, "lobj");
    return lobj->priority;
}

#endif
