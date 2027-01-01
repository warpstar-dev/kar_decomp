#ifndef _KAR_HSD_SHADOW_H_
#define _KAR_HSD_SHADOW_H_

/*
 * HSD projected shadows (sysdolphin shadow.c, lib/shadow.c). Layout and names as in Melee's
 * sysdolphin/baselib/shadow.h.
 */

#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/hsdtypes.h>

/* 0x28: shadow projector. Same as Melee. */
typedef struct HSD_Shadow {
    /* 0x00 */ struct HSD_SList* objects;  /* jobjs casting the shadow */
    /* 0x04 */ struct HSD_CObj* camera;
    /* 0x08 */ struct HSD_TObj* texture;
    /* 0x0C */ f32 scaleS;
    /* 0x10 */ f32 scaleT;
    /* 0x14 */ f32 transS;
    /* 0x18 */ f32 transT;
    /* 0x1C */ s32 active;
    /* 0x20 */ u8 intensity;
    /* 0x24 */ void* user_data;
} HSD_Shadow;

/* 0x54: shadow viewing rectangle. Melee names; KAR keeps the two flags as bits
 * (Melee: int perspective). */
typedef struct HSD_ViewingRect {
    /* 0x00 */ Vec3 origin;
    /* 0x0C */ Vec3 up_v;
    /* 0x18 */ Vec3 right_v;
    /* 0x24 */ Vec3 eye_v;
    /* 0x30 */ Vec3 eye_vn;
    /* 0x3C */ f32 distance;
    /* 0x40 */ f32 top;
    /* 0x44 */ f32 bottom;
    /* 0x48 */ f32 left;
    /* 0x4C */ f32 right;
    /* 0x50 */ s8 perspective : 1;
    s8 invalid : 1;
} HSD_ViewingRect;

HSD_Shadow* HSD_ShadowAlloc(void);
void HSD_ShadowRemove(HSD_Shadow* shadow);
void HSD_ShadowInit(HSD_Shadow* shadow);
void HSD_ShadowSetSize(HSD_Shadow* shadow, u16 width, u16 height);
void HSD_ShadowStartRender(HSD_Shadow* shadow);
void HSD_ShadowEndRender(HSD_Shadow* shadow);
void HSD_ShadowSetActive(HSD_Shadow* shadow, int active);
void HSD_ShadowAddObject(HSD_Shadow* shadow, HSD_JObj* jobj);
void HSD_ShadowDeleteObject(HSD_Shadow* shadow, HSD_JObj* jobj);
void HSD_ShadowSetViewingRect(HSD_Shadow* shadow, f32 top, f32 bottom, f32 left, f32 right);
void HSD_ViewingRectInit(HSD_ViewingRect* rect, Vec3* position, Vec3* interest, Vec3* upvector, int perspective);
int HSD_ViewingRectCheck(HSD_ViewingRect* rect);
void HSD_ViewingRectAddRect(HSD_ViewingRect* rect, Vec3* position, f32 top, f32 bottom, f32 left, f32 right);

void HSD_ShadowInitAllocData(void);
struct HSD_ObjAllocData;
struct HSD_ObjAllocData* HSD_ShadowGetAllocData(void);

static inline void HSD_ShadowSetIntensity(HSD_Shadow* shadow, u8 intensity)
{
    shadow ? (void) 0 : __assert("shadow.h", 0x67, "shadow");
    shadow->intensity = intensity;
}

#endif
