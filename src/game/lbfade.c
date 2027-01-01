#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "game/lbfade.h"
#include "dolphin/gx/GXVert.h"
#include "sysdolphin/baselib/fog.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/hsd_3915.h"

/* lbfade.c: screen fade objects + default fade camera */

/* the fixed fades of lbFadeData (lbfade_Create hands out the dynamic ids from LbFadeId_FixId_Max + 1 on) */
typedef enum LbFadeId {
    LbFadeId_None = 0,
    LbFadeId_FixId_Max = 2
} LbFadeId;

/* .data */
static HSD_WObjDesc lbFade_eyepos = { NULL, { 320.0F, -240.0F, 415.69219970703125F }, NULL };
static HSD_WObjDesc lbFade_interest = { NULL, { 320.0F, -240.0F, 0.0F }, NULL };
static HSD_CameraDescPerspective lbFade_CObjDesc = {
    NULL, 0, PROJ_PERSPECTIVE, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &lbFade_eyepos, &lbFade_interest, 0.0F, NULL,
    0.10000000149011612F, 30000.0F, 60.0F, 1.3333332538604736F,
};
static LbFadeFixData lbFadeData[1] = {
    { 1, 0x15, { 0.0F, 640.0F, 0.0F, 480.0F } },
};
static char String__lbfade_c[] = "lbfade.c";
static char String__id_LbFadeId_None_and_id_LbFadeId_FixId_Max[] = "id > LbFadeId_None && id < LbFadeId_FixId_Max";
static char String__fade_FIX_ID_d_not_found_in_lbFadeData[44] = "fade FIX ID(%d) not found in lbFadeData...\n";

/* .sdata */
static GXColor var_lbFade_Black = { 0, 0, 0, 0xFF };
static GXColor var_lbFade_BlackClear = { 0, 0, 0, 0 };
static GXColor var_lbFade_White = { 0xFF, 0xFF, 0xFF, 0xFF };
static GXColor var_lbFade_WhiteClear = { 0, 0, 0, 0 };
static s32 var_lbFade_NextId = 3;
static char lbfade_assert_zero[] = "0";

/* .bss */
static HSD_ObjAllocData lbFade_alloc_data;

#define STEP(i)                                                         \
    if (fade->rate[i] > 0.0F) {                                         \
        v = fade->cur[i] + fade->rate[i];                               \
        if (v < (f32)fade->target[i]) {                                 \
            fade->cur[i] = v;                                           \
        } else {                                                        \
            fade->cur[i] = fade->target[i];                             \
        }                                                               \
    } else {                                                            \
        v = fade->cur[i] + fade->rate[i];                               \
        if (v > (f32)fade->target[i]) {                                 \
            fade->cur[i] = v;                                           \
        } else {                                                        \
            fade->cur[i] = fade->target[i];                             \
        }                                                               \
    }

void lbfade_StepColor(LbFadeData* fade) {
    f32 v;
    STEP(0)
    STEP(1)
    STEP(2)
    STEP(3)
}

void lbfade_Draw(HSD_RectF32* rect, s32 x, s32 y, s32 w, s32 h, u8 r, u8 g, u8 b, u8 a) {
    HSD_CObj* cobj = HSD_CObjGetCurrent();
    f32 width;
    f32 height;
    f32 sx;
    f32 sy;
    Mtx m;
    Mtx44 p;
    f32 hw;
    f32 hh;

    if (a != 0) {
        width = rect->xmax - rect->xmin;
        sx = width / 640.0F;
        height = rect->ymax - rect->ymin;
        sy = height / 480.0F;
        hw = 0.5F * width;
        hh = 0.5F * height;
        x = sx * ((f32)x - hw);
        y = sy * ((f32)y + hh);
        w = (f32)w * sx;
        h = (f32)h * sy;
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
        GXWGFifo.f32 = x;
        GXWGFifo.f32 = y;
        GXWGFifo.u8 = r;
        GXWGFifo.u8 = g;
        GXWGFifo.u8 = b;
        GXWGFifo.u8 = a;
        GXWGFifo.f32 = x + w;
        GXWGFifo.f32 = y;
        GXWGFifo.u8 = r;
        GXWGFifo.u8 = g;
        GXWGFifo.u8 = b;
        GXWGFifo.u8 = a;
        GXWGFifo.f32 = x + w;
        GXWGFifo.f32 = y - h;
        GXWGFifo.u8 = r;
        GXWGFifo.u8 = g;
        GXWGFifo.u8 = b;
        GXWGFifo.u8 = a;
        GXWGFifo.f32 = x;
        GXWGFifo.f32 = y - h;
        GXWGFifo.u8 = r;
        GXWGFifo.u8 = g;
        GXWGFifo.u8 = b;
        GXWGFifo.u8 = a;
        HSD_StateInvalidate(-1);
    }
}

void lbfade_GX(HSD_GObj* gobj, u32 pass) {
    LbFadeData* p = gobj->user_data;
    s32 y;

    if (!(pass == p->pass && !p->var_hidden && hsdGObj_current_gx != NULL && hsdGObj_current_gx->render_priority == p->link)) {
        return;
    }
    {
        if (p->cobj == 0 || p->cobj == hsdGObj_current_gx->hsd_obj) {
            HSD_FogSet(NULL);
            DrawSetup(1.0F, 1.0F, 1);
            switch (p->mode) {
            case 5:
            default:
                lbfade_Draw(&p->rect, 0, 0, 640, 480, p->color.r, p->color.g, p->color.b, p->color.a);
                break;
            case 3:
            case 4:
                if (p->finished) {
                    if (p->mode == 3) {
                        lbfade_Draw(&p->rect, 0, 0, 640, 480, 0, 0, 0, 0xFF);
                    }
                } else {
                    switch (p->wipe) {
                    case 0:
                        if (p->mode == 3) {
                            for (y = 0; y <= p->wipeY; y += p->wipeStepY) {
                                if (y == p->wipeY) {
                                    lbfade_Draw(&p->rect, 0, y, p->wipeX, p->wipeStepY, 0, 0, 0, 0xFF);
                                } else {
                                    lbfade_Draw(&p->rect, 0, y, 640, p->wipeStepY, 0, 0, 0, 0xFF);
                                }
                            }
                        } else {
                            for (y = p->wipeY; y <= 480; y += p->wipeStepY) {
                                if (y == p->wipeY) {
                                    lbfade_Draw(&p->rect, p->wipeX, y, 640 - p->wipeX, p->wipeStepY, 0, 0, 0, 0xFF);
                                } else {
                                    lbfade_Draw(&p->rect, 0, y, 640, p->wipeStepY, 0, 0, 0, 0xFF);
                                }
                            }
                        }
                        break;
                    }
                }
                break;
            }
            HSD_FogSet(fog_GetCurrent());
        }
    }
}

void lbfade_Proc(HSD_GObj* gobj) {
    LbFadeData* p = gobj->user_data;
    s32 i;

    switch (p->mode) {
    case 0:
    case 1:
    case 2:
        lbfade_StepColor(p);
        p->color.r = p->cur[0];
        p->color.g = p->cur[1];
        p->color.b = p->cur[2];
        p->color.a = p->cur[3];
        if (p->color.r == p->target[0] && p->color.g == p->target[1] && p->color.b == p->target[2] &&
            p->color.a == p->target[3])
        {
            p->finished = 1;
        }
        break;
    case 3:
    case 4:
        switch (p->wipe) {
        case 0:
            for (i = 0; i < p->wipeSpeed; i++) {
                if (p->wipeX < 640) {
                    p->wipeX += p->wipeStepX;
                } else if (p->wipeY < 480) {
                    p->wipeY += p->wipeStepY;
                    p->wipeX = 0;
                } else {
                    p->finished = 1;
                    break;
                }
            }
            break;
        }
        break;
    case 5:
        break;
    }
}

void lbfade_FreeUserData(void* obj) {
    HSD_ObjFree(&lbFade_alloc_data, obj);
}

HSD_GObj* lbfade_CreateGObj(s32 id, u8 link) {
    LbFadeData* cd;
    HSD_GObj* gobj;

    gobj = GObj_Create(7, 0x1D, 1);
    if (gobj == NULL) {
        OSReport("couldn t get fade gobj!\n");
        return NULL;
    }
    GObj_SetupGXLink(gobj, lbfade_GX, link, 1);
    HSD_GObj_SetupProc(gobj, lbfade_Proc, 0);
    cd = HSD_ObjAlloc(&lbFade_alloc_data);
    GObj_InitUserData(gobj, 7, lbfade_FreeUserData, cd);
    cd->var_hidden = 1;
    cd->mode = 0;
    cd->id = id;
    cd->finished = 1;
    cd->link = 0x15;
    cd->cobj = 0;
    cd->pass = 2;
    cd->rect.xmin = 0.0F;
    cd->rect.ymin = 0.0F;
    cd->rect.xmax = 640.0F;
    cd->rect.ymax = 480.0F;
    cd->cur[0] = 0.0F;
    cd->cur[1] = 0.0F;
    cd->cur[2] = 0.0F;
    cd->cur[3] = 0.0F;
    cd->rate[0] = 0.0F;
    cd->rate[1] = 0.0F;
    cd->rate[2] = 0.0F;
    cd->rate[3] = 0.0F;
    cd->target[0] = 0;
    cd->target[1] = 0;
    cd->target[2] = 0;
    cd->target[3] = 0;
    return gobj;
}

static inline void lbFade_SetupCamera(s32 link) {
    HSD_GObj* cur;
    HSD_GObj* gobj;
    for (cur = HSD_GObjPLinkHead[21]; cur != NULL; cur = cur->next) {
        if (HSD_GObjGetId(cur) == 6 && cur->render_priority == link) break;
    }
    if (cur == NULL) {
        gobj = GObj_Create(6, 0x15, 0);
        GObj_AddObject(gobj, HSD_GObj_CameraKind, lbfade_LoadCObj());
        GObj_SetupGXLinkMax(gobj, GObj_RenderCamera, link);
        gobj->gxlink_prios = 1ULL << 32;
    }
}

void lbfade_Init(void) {
    HSD_ObjAllocInit(&lbFade_alloc_data, 0x60, 4);
    HSD_ObjAllocSetNumLimit(&lbFade_alloc_data, 0x20);
    HSD_ObjAllocEnableNumLimit(&lbFade_alloc_data);
    lbFade_SetupCamera(0x15);
    fog_SetCurrent(NULL);
}

s32 lbfade_Create(u8 link) {
    s32 id = var_lbFade_NextId;
    if (++var_lbFade_NextId == 0x7FFFFFFF) {
        var_lbFade_NextId = 3;
    }
    if (lbfade_CreateGObj(id, link) != NULL) {
        return id;
    }
    return 0;
}

void lbfade_Destroy(s32 id) {
    HSD_GObj* n;
    if (id != 0) {
        for (n = HSD_GObjPLinkHead[29]; n != NULL; n = n->next) {
            if (((LbFadeData*)n->user_data)->id == id) break;
        }
        if (n != NULL) {
            HSD_GObjFree(n);
        }
    }
}

void lbfade_SetCObj(s32 id, HSD_CObj* cobj) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[29]; n != NULL; n = n->next) {
        if (((LbFadeData*)n->user_data)->id == id) break;
    }
    if (n != NULL) {
        ((LbFadeData*)n->user_data)->cobj = cobj;
    }
}

#define ASSERT_LINE(line, c) ((c) || (__assert(String__lbfade_c, line, String__id_LbFadeId_None_and_id_LbFadeId_FixId_Max), 0))

static s32 getEntryLink(s32 id) {
    s32 i;
    for (i = 0; i < 1; i++) {
        if (id == lbFadeData[i].id) {
            return lbFadeData[i].link;
        }
    }
    OSReport(String__fade_FIX_ID_d_not_found_in_lbFadeData, id);
    __assert(String__lbfade_c, 0x177, lbfade_assert_zero);
    return 0;
}

static HSD_RectF32* getEntryRect(s32 id) {
    s32 i;
    ASSERT_LINE(0x181, id > LbFadeId_None && id < LbFadeId_FixId_Max);
    for (i = 0; i < 1; i++) {
        if (id == lbFadeData[i].id) {
            return &lbFadeData[i].rect;
        }
    }
    OSReport(String__fade_FIX_ID_d_not_found_in_lbFadeData, id);
    __assert(String__lbfade_c, 0x187, lbfade_assert_zero);
    return NULL;
}

static inline HSD_GObj* getFade(s32 id) {
    HSD_GObj* n;
    HSD_RectF32* src;
    if (id == 0) {
        return NULL;
    }
    for (n = HSD_GObjPLinkHead[29]; n != NULL; n = n->next) {
        if (((LbFadeData*)n->user_data)->id == id) break;
    }
    if (n != NULL) {
        return n;
    }
    if (id < 3) {
        n = lbfade_CreateGObj(id, 0x20);
        if (n == NULL) {
            ASSERT_LINE(0x171, id > LbFadeId_None && id < LbFadeId_FixId_Max);
            ((LbFadeData*)n->user_data)->link = getEntryLink(id);
            src = getEntryRect(id);
            ((LbFadeData*)n->user_data)->rect = *src;
        }
    }
    return n;
}

void lbfade_SetGXLink(s32 id, s32 link) {
    HSD_GObj* n;

    n = getFade(id);
    if (n != NULL) {
        ((LbFadeData*)n->user_data)->link = link;
        lbFade_SetupCamera(link);
    }
}

void lbfade_SetPass(s32 id, u32 pass) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[29]; n != NULL; n = n->next) {
        if (((LbFadeData*)n->user_data)->id == id) break;
    }
    if (n != NULL) {
        ((LbFadeData*)n->user_data)->pass = pass;
    }
}

void lbfade_FadeOutToBlack(s32 id, s32 frames) {
    HSD_GObj* n;
    LbFadeData* cd;

    n = getFade(id);
    if (n != NULL) {
        cd = n->user_data;
        if (frames < 1) {
            frames = 1;
        }
        lbfade_StartColorRamp(id, &var_lbFade_BlackClear, &var_lbFade_Black, frames);
        cd->mode = 0;
        cd->finished = 0;
    }
}

void lbfade_FadeInFromBlack(s32 id, s32 frames) {
    HSD_GObj* n;
    LbFadeData* cd;

    n = getFade(id);
    if (n != NULL) {
        cd = n->user_data;
        if (frames < 1) {
            frames = 1;
        }
        lbfade_StartColorRamp(id, &var_lbFade_Black, &var_lbFade_BlackClear, frames);
        cd->mode = 1;
        cd->finished = 0;
    }
}

void lbfade_FadeOutToWhite(s32 id, s32 frames) {
    HSD_GObj* n;
    LbFadeData* cd;

    n = getFade(id);
    if (n != NULL) {
        cd = n->user_data;
        if (frames < 1) {
            frames = 1;
        }
        lbfade_StartColorRamp(id, &var_lbFade_WhiteClear, &var_lbFade_White, frames);
        cd->mode = 0;
        cd->finished = 0;
    }
}

void lbfade_FadeInFromWhite(s32 id, s32 frames) {
    HSD_GObj* n;
    LbFadeData* cd;

    n = getFade(id);
    if (n != NULL) {
        cd = n->user_data;
        if (frames < 1) {
            frames = 1;
        }
        lbfade_StartColorRamp(id, &var_lbFade_White, &var_lbFade_WhiteClear, frames);
        cd->mode = 1;
        cd->finished = 0;
    }
}

void lbfade_StartColorRamp(s32 id, GXColor* from, GXColor* to, s32 frames) {
    HSD_GObj* n;
    LbFadeData* cd;

    n = getFade(id);
    if (n != NULL) {
        cd = n->user_data;
        if (frames < 1) {
            frames = 1;
        }
        cd->var_hidden = 0;
        cd->mode = 2;
        cd->from = *from;
        cd->color = cd->from;
        *(GXColor*)cd->target = *to;
        cd->cur[0] = from->r;
        cd->cur[1] = from->g;
        cd->cur[2] = from->b;
        cd->cur[3] = from->a;
        cd->rate[0] = (f32)(to->r - from->r) / (f32)frames;
        cd->rate[1] = (f32)(to->g - from->g) / (f32)frames;
        cd->rate[2] = (f32)(to->b - from->b) / (f32)frames;
        cd->rate[3] = (f32)(to->a - from->a) / (f32)frames;
        cd->finished = 0;
    }
}

s32 lbfade_GetCurrentColor(s32 id, GXColor* out) {
    HSD_GObj* n;

    n = getFade(id);
    if (n != NULL) {
        *out = ((LbFadeData*)n->user_data)->color;
        return 1;
    }
    return 0;
}

s32 lbfade_IsFinished(s32 id) {
    HSD_GObj* n;

    n = getFade(id);
    if (n != NULL) {
        return ((LbFadeData*)n->user_data)->finished != 0;
    }
    return 1;
}

HSD_CObj* lbfade_LoadCObj(void) {
    return HSD_CObjLoadDesc((HSD_CObjDesc*)&lbFade_CObjDesc);
}
