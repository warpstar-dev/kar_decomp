#ifndef _DOLPHIN_GX_GXSTRUCT_H_
#define _DOLPHIN_GX_GXSTRUCT_H_

/* Dolphin SDK GX opaque object types (GXStruct.h). The SDK hides their layout behind
 * dummy words; the GX library units that look inside use their own GX*Int views. */

#include "types.h"

typedef struct _GXTexObj {
    u32 dummy[8];
} GXTexObj;

typedef struct _GXTlutObj {
    u32 dummy[3];
} GXTlutObj;

#ifndef _KAR_GXLIGHTOBJ_
#define _KAR_GXLIGHTOBJ_
typedef struct _GXLightObj {
    u32 dummy[16];
} GXLightObj;
#endif

typedef struct _GXTexRegion {
    u32 dummy[4];
} GXTexRegion;

typedef struct _GXTlutRegion {
    u32 dummy[4];
} GXTlutRegion;

/* GXInitFogAdjTable / GXSetFogRangeAdj (GXPixel.c; HSD_FogAdj embeds one) */
typedef struct _GXFogAdjTable {
    u16 r[10];
} GXFogAdjTable;

/* The render mode (VIConfigure, HSD video). */
typedef struct GXRenderModeObj {
    s32 viTVmode; /* VITVMode */
    u16 fbWidth;
    u16 efbHeight;
    u16 xfbHeight;
    u16 viXOrigin;
    u16 viYOrigin;
    u16 viWidth;
    u16 viHeight;
    s32 xFBmode; /* VIXFBMode */
    u8 field_rendering;
    u8 aa;
    u8 sample_pattern[12][2];
    u8 vfilter[7];
} GXRenderModeObj;

/* SDK GXFrameBuffer.h: the render modes this game links (GXInit.c's __GXInitGX picks one by TV format) */
extern GXRenderModeObj GXNtsc480IntDf;
extern GXRenderModeObj GXMpal480IntDf;
extern GXRenderModeObj GXPal528IntDf;
extern GXRenderModeObj GXEurgb60Hz480IntDf;

/* SDK GXStruct.h: the vertex descriptor / attribute format lists (GXSetVtxDescv / GXSetVtxAttrFmtv in GXAttr.c;
 * GXDraw.c's vcd / vat statics). attr / type / cnt are the GX enums (int). */
typedef struct _GXVtxDescList {
    int attr;
    int type;
} GXVtxDescList;

typedef struct _GXVtxAttrFmtList {
    int attr;
    int cnt;
    int type;
    u8 frac;
} GXVtxAttrFmtList;

#endif
