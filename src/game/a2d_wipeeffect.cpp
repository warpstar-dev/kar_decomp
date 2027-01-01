/* The WipeEffectContainer methods: model load (WipeEffectContainer_LoadModel), set anim, the per-frame update
 * (WipeEffectContainer_Update), the replay's black bars (WipeEffect_DrawLetterbox / WipeEffectContainer_DrawLetterbox) and
 * the draw (WipeEffectContainer_Draw). The C-named functions are extern "C". */
#include "types.h"
#include "game/fl_jobj.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/lobj.h"
#include "dolphin/os/OSFastCast.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx.h"
#include "game/mnglobal.h"   /* SceneDesc: the container's scene_data */
#include "game/a2d_game_lib.h"
#include "game/a2d_wipeeffect.h"
#include "game/objcollect.h"

extern "C" {

/* the RTTI of ObjCollect<WipeEffect> / WipeEffect that WipeEffectContainer_Update's __dynamic_cast of the WipeEffect list
 * reads */
char String__a2d_wipeeffect_cpp[19] = "a2d_wipeeffect.cpp";
char String__jobj__251[6] = "jobj_";
}

extern "C" {
void WipeEffectContainer_LoadModel(WipeEffectContainer* s, HSD_Joint* desc)
{
    if (s->jobj_ == NULL) {
        s->jobj_ = HSD_JObjLoadJoint(desc);
        if (s->jobj_ == NULL) {
            __assert(String__a2d_wipeeffect_cpp, 0x23, String__jobj__251);
        }
    }
}

void WipeEffectContainer_SetAnim(WipeEffectContainer* self, DynamicModelDesc* anim, s32 kind)
{
    if (self->jobj_ != NULL) {
        HSD_JObjRemoveAnimAll(self->jobj_);
        FL_JObj_AddModelSetAnim(self->jobj_, anim, kind);
    }
}
}

static inline void SetAnim(WipeEffectContainer* h, DynamicModelDesc** p)
{
    s32 id = h->kind;
    DynamicModelDesc* data = *p;
    if (h->jobj_ != NULL) {
        HSD_JObjRemoveAnimAll(h->jobj_);
        FL_JObj_AddModelSetAnim(h->jobj_, data, id);
    }
}

static inline WipeEffect* __ir2(WipeEffect* v) { return v; }
/* the container's per-frame update: starts the wipe a WipeEffect asks for, runs it, and clears the requests once it
 * has ended */
extern "C" void WipeEffectContainer_Update(WipeEffectContainer* self)
{
    u8 active = 0;
    WipeEffect* item = __ir2(dynamic_cast<WipeEffect*>(ObjCollect<WipeEffect>::head));
    while (item != NULL) {
        if (item->request != 0) {
            if (self->playing == 0) {
                s32 classId = item->kind;
                if (self->kind != classId) {
                    self->kind = classId;
                    SetAnim(self, self->scene->models);
                }
                HSD_JObjReqAnimAll(self->jobj_, 0.0f);
                self->playing = 1;
            }
            active = 1;
            break;
        }
        item = item->nextT();
    }
    if (!active || FL_JObj_IsAllAObjFinished(self->jobj_) != 0) {
        self->playing = 0;
        item = dynamic_cast<WipeEffect*>(ObjCollect<WipeEffect>::head);
        while (item != NULL) {
            item->request = 0;
            item = item->nextT();
        }
        return;
    }
    HSD_JObjAnimAll(self->jobj_);
}

extern "C" {

static inline void vtxColor4u8(u8 r, u8 g, u8 b, u8 a)
{
    GXWGFifo.u8 = r;
    GXWGFifo.u8 = g;
    GXWGFifo.u8 = b;
    GXWGFifo.u8 = a;
}

#define VTX(x, y) GXPosition2f32(x, y); vtxColor4u8(c.r, c.g, c.b, c.a);

static inline void vtx(f32 x, f32 y, const GXColor& c) { GXPosition2f32(x, y); vtxColor4u8(c.r, c.g, c.b, c.a); }

void WipeEffect_DrawLetterbox(s32 arg0, s32 arg1)
{
    HSD_CObj* cobj = HSD_CObjGetCurrent();
    GXColor c = { 0, 0, 0, 0xFF };
    f32 y1;
    f32 x0;
    f32 l, r, t, b;
    x0 = (f32)-arg0;
    y1 = (f32)arg1 - OSu16tof32(&cobj->scissor.bottom);
    l = OSu16tof32(&cobj->scissor.left);
    r = OSu16tof32(&cobj->scissor.right);
    t = OSu16tof32(&cobj->scissor.top);
    b = OSu16tof32(&cobj->scissor.bottom);
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXInvalidateVtxCache();
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(cobj->view_mtx, 0);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetTevColorIn(0, 0xF, 0xF, 0xC, 0xA);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 7, 7, 6, 5);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 1, 1, 0, 0, 2);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(0, 7, 0);
    GXBegin(0x80, 0, 8);
    vtx(l, t, c);
    vtx(r, t, c);
    vtx(r, x0, c);
    vtx(l, x0, c);
    vtx(l, y1, c);
    vtx(r, y1, c);
    vtx(r, -b, c);
    vtx(l, -b, c);
}

void WipeEffectContainer_DrawLetterbox(WipeEffectContainer* self)
{
    if ((s32)HSD_CObjSetCurrent((HSD_CObj*)self->orthoCObj) != 0) {
        WipeEffect_DrawLetterbox(0x28, 0x3c);
        HSD_CObjEndCurrent();
    }
}

void WipeEffectContainer_Draw(WipeEffectContainer* s)
{
    if (s->playing && (s32)HSD_CObjSetCurrent(s->cobj)) {
        HSD_LObjDeleteCurrentAll(0);
        HSD_LObjSetupInit(HSD_CObjGetCurrent());
        HSD_LObjAddCurrent(s->lobj);
        HSD_JObjDispAll(s->jobj_, 0, 1, 0x8000000);
        HSD_JObjDispAll(s->jobj_, 0, 4, 0x8000000);
        HSD_JObjDispAll(s->jobj_, 0, 2, 0x8000000);
        HSD_CObjEndCurrent();
    }
}
}
