#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/fog.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsd_3915.h"
#include "game/lbarchive.h"
#include "game/lbkdcoll.h"
#include "game/lbdvd.h"
#include "game/lbbgflash.h"

static ScriptEntry* lbBgFlashColAnimData;

HSD_ObjAllocData lbBgFlash_alloc_data; 

void lbBgFlashInit(void) {
    HSD_ObjAllocInit(&lbBgFlash_alloc_data, 0xD8, 4);
    lbLoadArchive(0, "LbBgFlash.dat", &lbBgFlashColAnimData, "lbBgFlashColAnimData", 0);
}

void lbBgFlashFree(void* obj) {
    HSD_ObjFree(&lbBgFlash_alloc_data, obj);
}

#define GXPosition2f32(x,y) (GXWGFifo.f32 = (x), GXWGFifo.f32 = (y))

static inline void sendColor(const u8* p)
{
    u8 a = p[3], b = p[2], g = p[1];
    GXWGFifo.u8 = p[0];
    GXWGFifo.u8 = g;
    GXWGFifo.u8 = b;
    GXWGFifo.u8 = a;
}

void lbBgFlashDraw(LbBgFlashRect* rect, GXColor* c, f32 sx, f32 sy)
{
    Mtx m;
    Mtx44 p;
    s32 x;
    s32 y;
    s32 w;
    s32 h;
    f32 x0;
    f32 x1;
    f32 y0;
    f32 y1;
    f32 hw;
    f32 hh;
    HSD_CObj* cobj;

    cobj = HSD_CObjGetCurrent();
    if (c->a == 0) {
        return;
    }
    x0 = rect->left;
    x1 = rect->right;
    y0 = rect->top;
    y1 = rect->bottom;
    hw = 0.5f * (x1 - x0);
    hh = 0.5f * (y1 - y0);
    x = sx * (x0 - hw);
    y = sy * (y0 + hh);
    C_MTXPerspective(p, cobj->projection_param.perspective.fov, cobj->projection_param.perspective.aspect, cobj->near, cobj->far);
    m[0][0] = p[0][0];
    m[0][1] = p[0][1];
    m[0][2] = p[0][2];
    m[0][3] = p[0][3];
    m[1][0] = p[1][0];
    m[1][1] = p[1][1];
    m[1][2] = p[1][2];
    m[1][3] = p[1][3];
    m[2][0] = p[2][0];
    m[2][1] = p[2][1];
    m[2][2] = p[2][2];
    m[2][3] = p[2][3];
    GXLoadPosMtxImm(m, 0);
    GXSetCurrentMtx(0);
    GXBegin(0x80, 0, 4);
    w = x1 * sx;
    h = y1 * sy;
    GXPosition2f32(x, y);
    sendColor(&c->r);
    GXPosition2f32(x + w, y);
    sendColor(&c->r);
    GXPosition2f32(x + w, y - h);
    sendColor(&c->r);
    GXPosition2f32(x, y - h);
    sendColor(&c->r);
    HSD_StateInvalidate(-1);
}

void lbBgFlashGX(HSD_GObj* gobj, u32 pass) {
    LbBgFlash* d = gobj->user_data;
    HSD_GObj* s;
    if (pass == 2 && !d->var_hidden) {
        s = hsdGObj_current_gx;
        if (s == NULL || s->render_priority != d->render_priority) {
            return;
        }
        if (d->cobj == NULL || d->cobj == s->hsd_obj) {
            HSD_FogSet(NULL);
            DrawSetup(1.0f, 1.0f, 1);
            lbBgFlashDraw(&d->rect, &d->color, d->scale_x, d->scale_y);
            HSD_FogSet(fog_GetCurrent());
        }
    }
}

HSD_GObj* lbBgFlashCreate(LbBgFlashDesc* desc) {
    HSD_GObj* gobj = GObj_Create(7, 0x1E, 0);
    LbBgFlash* d;
    if (gobj != NULL) {
        d = HSD_ObjAlloc(&lbBgFlash_alloc_data);
        if (d != NULL) {
            GObj_SetupGXLink(gobj, lbBgFlashGX, 0xF, 1);
            HSD_GObj_SetupProc(gobj, lbBgFlashProc, 0x15);
            GObj_InitUserData(gobj, 0x1B, lbBgFlashFree, d);
            d->color_scale = desc->color_scale;
            d->alpha = 0xFF;
            d->render_priority = desc->render_priority;
            d->cobj = desc->cobj;
            d->color.a = 0;
            d->color.b = 0;
            d->color.g = 0;
            d->color.r = 0;
            d->var_hidden = 1;
            d->scale_y = 1.0f;
            d->scale_x = 1.0f;
            d->rect = desc->rect;
            lbBgFlashReset(gobj);
        } else {
            HSD_GObjFree(gobj);
        }
    }
    return gobj;
}

void lbBgFlashProc(HSD_GObj* gobj) {
    LbBgFlash* d = gobj->user_data;
    lbBgFlashUpdateColAnim(gobj);
    if (d->colanim.color_on) {
        d->color.r = d->colanim.col0.r * d->color_scale;
        d->color.g = d->colanim.col0.g * d->color_scale;
        d->color.b = d->colanim.col0.b * d->color_scale;
        d->color.a = d->colanim.col0.a * d->alpha / 255;
        d->var_hidden = 0;
    } else {
        d->color.a = 0;
        d->color.b = 0;
        d->color.g = 0;
        d->color.r = 0;
        d->var_hidden = 1;
    }
}

struct Script2;

void fn_lbBgFlashColAnimCallback(void* owner, struct Script2* s, u32 op) {
}

void lbBgFlashReset(HSD_GObj* gobj) {
    LbBgFlash* d = gobj->user_data;
    lbcolanim_Reset(&d->colanim);
}

s32 lbBgFlashApply(HSD_GObj* gobj, s32 idx, s32 life) {
    LbBgFlash* d = gobj->user_data;
    return lbcolanim_Apply(&d->colanim, lbBgFlashColAnimData, idx, life);
}

void lbBgFlashUpdateColAnim(HSD_GObj* gobj) {
    LbBgFlash* d = gobj->user_data;
    while (lbcolanim_Think(d, &d->colanim, fn_lbBgFlashColAnimCallback) != 0) {
        lbcolanim_Reset(&d->colanim);
    }
}

void fn_lbBgFlashDestroy(struct HSD_GObj* gobj) {
    if (gobj != NULL) {
        HSD_GObjFree(gobj);
    }
}
