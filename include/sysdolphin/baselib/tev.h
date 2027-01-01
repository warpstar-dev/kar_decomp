#ifndef _KAR_HSD_TEV_H_
#define _KAR_HSD_TEV_H_

/* HSD lighting channel state (HSD_Chan, Melee sysdolphin/baselib/tev.h). */

#include "types.h"
#include "dolphin/gxcolor.h"

typedef struct HSD_Chan {
    struct HSD_Chan* next;
    s32 chan;
    u32 flags;
    GXColor amb_color;
    GXColor mat_color;
    u8 enable;
    s32 amb_src;
    s32 mat_src;
    s32 light_mask;
    s32 diff_fn;
    s32 attn_fn;
    void* aobj;
} HSD_Chan;

extern s32 TevIndex2Stage[16]; /* GX TEV stage ids */

#ifdef __cplusplus
extern "C" {
#endif
void HSD_RenderInitAllocData(void);
struct HSD_ObjAllocData* HSD_RenderGetAllocData(void);
struct HSD_ObjAllocData* HSD_TevRegGetAllocData(void);
struct HSD_ObjAllocData* HSD_ChanGetAllocData(void);
void HSD_DisableChannelLighting(s32 chan);
void HSD_StateSetNumTexGens(void);
s32 HSD_StateGetNumTevStages(void);
void HSD_StateSetNumTevStages(void);
void HSD_SetTevRegAll(void);

/* HSD_StateInvalidate callbacks (state.c) */
void _HSD_StateInvalidateColorChannel(void);
void _HSD_StateInvalidateTevStage(void);
void _HSD_StateInvalidateTevRegister(void);
void _HSD_StateInvalidateTexCoordGen(void);

struct HSD_Chan;
struct HSD_TevDesc;
void HSD_SetupChannel(struct HSD_Chan* ch);
void HSD_StateRegisterTexGen(s32 coord);
s32 HSD_StateAssignTev(void);
void HSD_SetupTevStage(struct HSD_TevDesc* desc);
void HSD_SetupChannelAll(struct HSD_Chan* channel);
void HSD_SetupTevStageAll(struct HSD_TevDesc* desc);
s32 HSD_Channel2Num(s32 chan);

#ifdef __cplusplus
}
#endif

#endif
