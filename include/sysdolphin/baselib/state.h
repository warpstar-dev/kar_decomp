#ifndef SYSDOLPHIN_BASELIB_STATE_H
#define SYSDOLPHIN_BASELIB_STATE_H

/* HSD state.c: the cached GX render state. */

#include "types.h"
#include "dolphin/gxcolor.h"

#ifdef __cplusplus
extern "C" {
#endif

void HSD_StateInvalidate(s32 mask);

void HSD_StateInitTev(void);
void HSD_StateSetCullMode(s32 mode);

void HSD_StateSetNumChans(s32 num);

void HSD_SetupChannelMode(u32 rendermode);
void HSD_SetMaterialColor(GXColor ambient, GXColor diffuse, GXColor specular, f32 alpha);
void HSD_SetupRenderMode(u32 rendermode);
struct HSD_PEDesc;
void HSD_SetupPEMode(u32 flags, struct HSD_PEDesc* pe);
void HSD_SetupRenderModeWithCustomPE(u32 rendermode, struct HSD_PEDesc* pe);
void HSD_StateSetBlendMode(s32 type, s32 src_factor, s32 dst_factor, s32 op);
void HSD_StateSetAlphaCompare(s32 comp0, u8 ref0, s32 op, s32 comp1, u8 ref1);
void HSD_StateSetDstAlpha(s32 arg0, u8 alpha);
void HSD_StateSetZCompLoc(u32 before_tex);
void HSD_StateSetDither(u32 dither);
void _HSD_StateInvalidatePrimitive(void);
void _HSD_StateInvalidateVtxAttr(void);
void _HSD_StateInvalidateRenderMode(void);

void HSD_StateSetLineWidth(u8 width, s32 texOffsets);
void HSD_StateSetPointSize(u8 pointSize, s32 texOffsets);
void HSD_StateSetColorUpdate(u32 update_enable);
void HSD_StateSetAlphaUpdate(u32 update_enable);

#ifdef __cplusplus
}
#endif

#endif
