#ifndef SYSDOLPHIN_BASELIB_DISPLAYFUNC_H
#define SYSDOLPHIN_BASELIB_DISPLAYFUNC_H

/*
 * displayfunc (0x8040F00C-0x8040F218; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/* the z-sort list of deferred (xlu / texedge) draws */
struct HSD_JObj;
typedef struct _HSD_ZList {
    Mtx pmtx;
    MtxPtr vmtx;
    struct HSD_JObj* jobj;
    u32 rendermode;

    struct _HSD_ZList_sort {
        struct _HSD_ZList* texedge;
        struct _HSD_ZList* xlu;
    } sort;

    struct _HSD_ZList* next;
} HSD_ZList;

void HSD_JObjDisp(struct HSD_JObj* jobj, MtxPtr vmtx, u32 trsp_mask, u32 rendermode);
void HSD_JObjMakePositionMtx(struct HSD_JObj* jobj, MtxPtr vmtx, MtxPtr pmtx);
MtxPtr _HSD_mkEnvelopeModelNodeMtx(struct HSD_JObj* m, MtxPtr mtx);
void HSD_JObjDispSub(struct HSD_JObj* jobj, MtxPtr vmtx, MtxPtr pmtx, u32 trsp_mask, u32 rendermode);
void HSD_JObjDispDObj(struct HSD_JObj* jobj, MtxPtr vmtx, u32 trsp_mask, u32 rendermode);

void HSD_ZListInitAllocData(void);
void _HSD_ZListSort(void);
void _HSD_ZListDisp(void);
void _HSD_ZListClear(void);

void HSD_StateInitDirect(s32 vtxfmt, u32 rendermode);
void HSD_SetZSortMode(s32 listing, s32 sorting);
void HSD_SetEraseColor(u8 r, u8 g, u8 b, u8 a);
GXColor HSD_JObjGetSPtclColor(void);
void HSD_EraseRect(f32 top, f32 bottom, f32 left, f32 right, f32 z, int enable_color, int enable_alpha, int enable_depth);
void _HSD_DispForgetMemory(void);

#ifdef __cplusplus
}
#endif

#endif
