#include "types.h"

/* Part of HSD state.c: the render/tevreg/chan object allocators. */
#include "sysdolphin/baselib/objalloctypes.h"
#include "sysdolphin/baselib/objalloc.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/debug.h"
#include "msl/string.h"
#include "sysdolphin/baselib/texp.h"
#include "sysdolphin/baselib/tev.h"
#include "sysdolphin/baselib/state.h"

typedef struct HSD_TevOrder {
    s32 coord;
    s32 map;
    s32 color;
} HSD_TevOrder;

static struct TevReg_t {
    GXColorS10 a;
    s32 c;
} TevReg[4] = { 0 };

static HSD_Chan prev_ch[4] = {
    { NULL, 0, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0xff, 0, 0, 0, 0, 2, NULL },
    { NULL, 1, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0xff, 0, 0, 0, 0, 2, NULL },
    { NULL, 2, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0xff, 0, 0, 0, 0, 2, NULL },
    { NULL, 3, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0xff, 0, 0, 0, 0, 2, NULL },
};

/* one set-up per GXTevMode: [0] for stage 0, [1] for the later stages */
static HSD_TevConf TevSimpleModeTable[2][5] = {
    {
        {
            GX_TEV_ADD, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        },
        {
            GX_TEV_ADD, GX_CC_RASC, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        },
        {
            GX_TEV_ADD, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        },
        {
            GX_TEV_ADD, GX_CC_RASC, GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        },
        {
            GX_TEV_ADD, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        },
    },
    {
        {
            GX_TEV_ADD, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        },
        {
            GX_TEV_ADD, GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        },
        {
            GX_TEV_ADD, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        },
        {
            GX_TEV_ADD, GX_CC_CPREV, GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        },
        {
            GX_TEV_ADD, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        },
    },
};

s32 TevIndex2Stage[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
static s32 TevStage2Num[16] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
static s32 TevRegIDs[4] = { GX_TEVREG0, GX_TEVREG1, GX_TEVREG2, GX_TEVPREV };
static s32 TevTexCoordID2Num[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };

static HSD_ObjAllocData render_alloc_data;

static HSD_ObjAllocData tevreg_alloc_data;

static HSD_ObjAllocData chan_alloc_data;
static HSD_TevOrder prev_tev_order[16];
static HSD_TevConf prev_tev_conf[16];

static int current_tev;
static int prev_amb_invalid[2];
static int prev_mat_invalid[2];
static int prev_num_chans;
static int num_tex_gens;

void HSD_RenderInitAllocData(void)
{
    HSD_ObjAllocInit(&render_alloc_data, 0x1C, 4);
    HSD_ObjAllocInit(&tevreg_alloc_data, 0x14, 4);
    HSD_ObjAllocInit(&chan_alloc_data, 0x30, 4);
}

HSD_ObjAllocData* HSD_RenderGetAllocData(void)
{
    return &render_alloc_data;
}

HSD_ObjAllocData* HSD_TevRegGetAllocData(void)
{
    return &tevreg_alloc_data;
}

HSD_ObjAllocData* HSD_ChanGetAllocData(void)
{
    return &chan_alloc_data;
}

static inline BOOL CompareRGB(GXColor* c0, GXColor* c1)
{
    u32* d0 = (u32*) c0;
    u32* d1 = (u32*) c1;
    return ((*d0 ^ *d1) & 0xFFFFFF00) != 0;
}

static inline BOOL CompareRGBA(GXColor* c0, GXColor* c1)
{
    u32* d0 = (u32*) c0;
    u32* d1 = (u32*) c1;
    return *d0 != *d1;
}

static inline void CopyRGB(GXColor* dst, GXColor* src)
{
    u32* d = (u32*) dst;
    u32* s = (u32*) src;
    *d = (*d & 0xff) | (*s & 0xffffff00);
}

void HSD_SetupChannel(HSD_Chan* ch)
{
    s32 idx;
    s32 chan;
    s32 no;

    if (ch == NULL || ch->chan == 0xFF) {
        return;
    }

    chan = ch->chan;
    idx = chan & 3;
    no = chan & 1;
    if (ch->enable != 0 && ch->amb_src == 0) {
        if (prev_amb_invalid[no] != 0) {
            prev_amb_invalid[no] = 0;
            GXSetChanAmbColor(no + 4, ch->amb_color);
            prev_ch[no].amb_color = ch->amb_color;
        } else if (chan == 4 || chan == 5) {
            if (CompareRGBA(&ch->amb_color, &prev_ch[no].amb_color)) {
                prev_ch[no].amb_color = ch->amb_color;
                goto set_amb;
            }
        } else if (chan == 0 || chan == 1) {
            if (CompareRGB(&ch->amb_color, &prev_ch[no].amb_color)) {
                CopyRGB(&prev_ch[no].amb_color, &ch->amb_color);
                goto set_amb;
            }
        } else if (ch->amb_color.a != prev_ch[no].amb_color.a) {
            prev_ch[no].amb_color.a = ch->amb_color.a;
        set_amb:
            GXSetChanAmbColor(chan, ch->amb_color);
        }
    }

    if (ch->mat_src == 0) {
        if (prev_mat_invalid[no] != 0) {
            prev_mat_invalid[no] = 0;
            GXSetChanMatColor(no + 4, ch->mat_color);
            prev_ch[no].mat_color = ch->mat_color;
        } else if (chan == 4 || chan == 5) {
            if (CompareRGBA(&ch->mat_color, &prev_ch[no].mat_color)) {
                prev_ch[no].mat_color = ch->mat_color;
                goto set_mat;
            }
        } else if (chan == 0 || chan == 1) {
            if (CompareRGB(&ch->mat_color, &prev_ch[no].mat_color)) {
                CopyRGB(&prev_ch[no].mat_color, &ch->mat_color);
                goto set_mat;
            }
        } else if (ch->mat_color.a != prev_ch[no].mat_color.a) {
            prev_ch[no].mat_color.a = ch->mat_color.a;
        set_mat:
            GXSetChanMatColor(chan, ch->mat_color);
        }
    }

    if ((ch->enable != prev_ch[idx].enable) ||
        (ch->amb_src != prev_ch[idx].amb_src) ||
        (ch->mat_src != prev_ch[idx].mat_src) ||
        (ch->light_mask != prev_ch[idx].light_mask) ||
        (ch->diff_fn != prev_ch[idx].diff_fn) ||
        (ch->attn_fn != prev_ch[idx].attn_fn))
    {
        GXSetChanCtrl(chan, ch->enable, ch->amb_src, ch->mat_src,
                         ch->light_mask, ch->diff_fn, ch->attn_fn);
        prev_ch[idx].enable = ch->enable;
        prev_ch[idx].amb_src = ch->amb_src;
        prev_ch[idx].mat_src = ch->mat_src;
        prev_ch[idx].light_mask = ch->light_mask;
        prev_ch[idx].diff_fn = ch->diff_fn;
        prev_ch[idx].attn_fn = ch->attn_fn;
        if (chan == 4 || chan == 5) {
            prev_ch[idx + 2].enable = ch->enable;
            prev_ch[idx + 2].amb_src = ch->amb_src;
            prev_ch[idx + 2].mat_src = ch->mat_src;
            prev_ch[idx + 2].light_mask = ch->light_mask;
            prev_ch[idx + 2].diff_fn = ch->diff_fn;
            prev_ch[idx + 2].attn_fn = ch->attn_fn;
        }
    }
}

void HSD_DisableChannelLighting(s32 chan)
{
    s32 idx = chan & 3;
    s32 amb_src, mat_src, diff_fn, attn_fn;

    switch (chan) {
    case 4:
    case 5:
        if (prev_ch[idx].enable != 0 || prev_ch[idx + 2].enable != 0) {
            prev_ch[idx + 2].enable = 0;
            prev_ch[idx].enable = 0;
            prev_ch[idx + 2].light_mask = 0;
            prev_ch[idx].light_mask = 0;
            amb_src = prev_ch[idx].amb_src;
            mat_src = prev_ch[idx].mat_src;
            diff_fn = prev_ch[idx].diff_fn;
            attn_fn = prev_ch[idx].attn_fn;
            prev_ch[idx + 2].amb_src = amb_src;
            prev_ch[idx + 2].mat_src = mat_src;
            prev_ch[idx + 2].diff_fn = diff_fn;
            prev_ch[idx + 2].attn_fn = attn_fn;
            GXSetChanCtrl(chan, 0, amb_src, mat_src, 0, diff_fn, attn_fn);
        }
        break;
    default:
        if (prev_ch[idx].enable != 0) {
            prev_ch[idx].enable = 0;
            prev_ch[idx].light_mask = 0;
            GXSetChanCtrl(chan, 0, prev_ch[idx].amb_src, prev_ch[idx].mat_src, 0,
                             prev_ch[idx].diff_fn, prev_ch[idx].attn_fn);
        }
        break;
    }
}

void HSD_StateSetNumChans(s32 num)
{
    if (prev_num_chans != num) {
        GXSetNumChans(num);
        prev_num_chans = num;
    }
}

void HSD_SetupChannelAll(HSD_Chan* channel)
{
    s32 num = 0;
    while (channel != NULL) {
        s32 temp = HSD_Channel2Num(channel->chan);
        if (temp > num) {
            num = temp;
        }
        HSD_SetupChannel(channel);
        channel = channel->next;
    }
    HSD_StateSetNumChans((u8) num);
}

static inline s32 HSD_TexCoordID2Num(s32 id)
{
    if (id == 0xFF) {
        return 0;
    }
    return TevTexCoordID2Num[id];
}

void HSD_StateRegisterTexGen(s32 coord)
{
    s32 n = HSD_TexCoordID2Num(coord);
    if (n > num_tex_gens) {
        num_tex_gens = n;
    }
}

void HSD_StateSetNumTexGens(void)
{
    GXSetNumTexGens(num_tex_gens);
    num_tex_gens = 0;
}

void HSD_StateInitTev(void)
{
    current_tev = 0;
}

s32 HSD_StateGetNumTevStages(void)
{
    return current_tev;
}

s32 HSD_StateAssignTev(void)
{
    return TevIndex2Stage[current_tev++];
}

void HSD_StateSetNumTevStages(void)
{
    GXSetNumTevStages(current_tev);
    current_tev = 0;
}


void HSD_SetupTevStage(HSD_TevDesc* desc)
{
    HSD_TevOrder* o = &prev_tev_order[desc->stage];
    HSD_TevConf* c = &prev_tev_conf[desc->stage];
    HSD_TevConf* conf;

    if (desc->coord != o->coord || desc->map != o->map || desc->color != o->color) {
        o->coord = desc->coord;
        o->map = desc->map;
        o->color = desc->color;
        GXSetTevOrder(desc->stage, desc->coord, desc->map, desc->color);
    }

    if (desc->flags == 0) {
        conf = &TevSimpleModeTable[desc->stage != 0][desc->u.tevop.tevmode];
    } else {
        conf = &desc->u.tevconf;
        if (c->ras_swap != conf->ras_swap || c->tex_swap != conf->tex_swap) {
            c->ras_swap = conf->ras_swap;
            c->tex_swap = conf->tex_swap;
            GXSetTevSwapMode(desc->stage, conf->ras_swap, conf->tex_swap);
        }
        if (c->kcsel != conf->kcsel) {
            c->kcsel = conf->kcsel;
            GXSetTevKColorSel(desc->stage, conf->kcsel);
        }
        if (c->kasel != conf->kasel) {
            c->kasel = conf->kasel;
            GXSetTevKAlphaSel(desc->stage, conf->kasel);
        }
    }
    if (conf->clr_op != c->clr_op || conf->clr_bias != c->clr_bias ||
        conf->clr_scale != c->clr_scale || conf->clr_clamp != c->clr_clamp ||
        conf->clr_out_reg != c->clr_out_reg)
    {
        c->clr_op = conf->clr_op;
        c->clr_bias = conf->clr_bias;
        c->clr_scale = conf->clr_scale;
        c->clr_clamp = conf->clr_clamp;
        c->clr_out_reg = conf->clr_out_reg;
        GXSetTevColorOp(desc->stage, conf->clr_op, conf->clr_bias, conf->clr_scale,
                           conf->clr_clamp, conf->clr_out_reg);
    }
    if (conf->clr_a != c->clr_a || conf->clr_b != c->clr_b ||
        conf->clr_c != c->clr_c || conf->clr_d != c->clr_d)
    {
        c->clr_a = conf->clr_a;
        c->clr_b = conf->clr_b;
        c->clr_c = conf->clr_c;
        c->clr_d = conf->clr_d;
        GXSetTevColorIn(desc->stage, conf->clr_a, conf->clr_b, conf->clr_c, conf->clr_d);
    }
    if (conf->alpha_op != c->alpha_op || conf->alpha_bias != c->alpha_bias ||
        conf->alpha_scale != c->alpha_scale || conf->alpha_clamp != c->alpha_clamp ||
        conf->alpha_out_reg != c->alpha_out_reg)
    {
        c->alpha_op = conf->alpha_op;
        c->alpha_bias = conf->alpha_bias;
        c->alpha_scale = conf->alpha_scale;
        c->alpha_clamp = conf->alpha_clamp;
        c->alpha_out_reg = conf->alpha_out_reg;
        GXSetTevAlphaOp(desc->stage, conf->alpha_op, conf->alpha_bias, conf->alpha_scale,
                           conf->alpha_clamp, conf->alpha_out_reg);
    }
    if (conf->alpha_a != c->alpha_a || conf->alpha_b != c->alpha_b ||
        conf->alpha_c != c->alpha_c || conf->alpha_d != c->alpha_d)
    {
        c->alpha_a = conf->alpha_a;
        c->alpha_b = conf->alpha_b;
        c->alpha_c = conf->alpha_c;
        c->alpha_d = conf->alpha_d;
        GXSetTevAlphaIn(desc->stage, conf->alpha_a, conf->alpha_b, conf->alpha_c, conf->alpha_d);
    }
}


static inline s32 setupTevStages(HSD_TevDesc* desc)
{
    s32 num = 0;

    while (desc != NULL) {
        s32 temp = TevStage2Num[desc->stage];
        if (temp > num) {
            num = temp;
        }
        HSD_SetupTevStage(desc);
        desc = desc->next;
    }
    return num;
}

void HSD_SetupTevStageAll(HSD_TevDesc* desc)
{
    current_tev = setupTevStages(desc);
    GXSetNumTevStages(current_tev);
    current_tev = 0;
}

s32 HSD_Channel2Num(s32 chan)
{
    switch (chan) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 1;
    case 3:
        return 2;
    case 4:
        return 1;
    case 5:
        return 2;
    case 0xFF:
        return 0;
    default:
        __assert("tev.c", 0x481, "0");
        return 0;
    }
}

static inline s32 Index2TevReg(s32 i)
{
    return TevRegIDs[i];
}

void HSD_SetTevRegAll(void)
{
    u32 i;
    for (i = 0; i < 4; i++) {
        if (TevReg[i].c != 0) {
            GXSetTevColorS10(Index2TevReg(i), TevReg[i].a);
            TevReg[i].c = 0;
        }
    }
}

static HSD_Chan invalid_prev_ch[4] = {
    { NULL, 0, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0xff, 0, 0, 0, 0, 2, NULL },
    { NULL, 1, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0xff, 0, 0, 0, 0, 2, NULL },
    { NULL, 2, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0xff, 0, 0, 0, 0, 2, NULL },
    { NULL, 3, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0xff, 0, 0, 0, 0, 2, NULL },
};

void _HSD_StateInvalidateColorChannel(void)
{
    memcpy(prev_ch, invalid_prev_ch, sizeof(prev_ch));
    prev_amb_invalid[0] = 1;
    prev_amb_invalid[1] = 1;
    prev_mat_invalid[0] = 1;
    prev_mat_invalid[1] = 1;
    prev_num_chans = -1;
}

static HSD_TevOrder TevOrderReset = { -1, -1, -1 };
static HSD_TevConf TevConfReset = {
    -1, -1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, -1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
    -1, -1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, -1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
    -1, -1, GX_TEV_SWAP0, -1, -1,
};

void _HSD_StateInvalidateTevStage(void)
{
    int i;
    current_tev = 0;
    for (i = 0; i < 16; i++) {
        HSD_TevOrder order = TevOrderReset;
        HSD_TevConf conf = TevConfReset;
        prev_tev_order[i] = order;
        prev_tev_conf[i] = conf;
    }
}

void _HSD_StateInvalidateTevRegister(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        TevReg[i].c = 0;
    }
}

void _HSD_StateInvalidateTexCoordGen(void)
{
    num_tex_gens = 0;
}
