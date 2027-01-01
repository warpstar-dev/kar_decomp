#include "types.h"
#include "dolphin/os.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/object.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/initialize.h"
#include "sysdolphin/baselib/sislib.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ending3d.h"
#include "game/ending2d.h"

void Ending3D_SetAnimRate(void* obj, f32 rate) {
    HSD_ForeachAnim(obj, 6, 0xFFFF, HSD_AObjSetRate, 1, rate);
}

#pragma defer_codegen on

HSD_TObjDesc var_ending3DImageTObjDesc = {
    NULL, NULL, 0xFF, 4, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0, 1, 1, 0x360010, 1.0f, 1, NULL, NULL, NULL, NULL,
};
HSD_WObjDesc var_ending3DTextImageEyeDesc = { NULL, { 0.0f, 0.0f, 1.0f }, NULL };
HSD_WObjDesc var_ending3DTextImageInterestDesc = { NULL, { 0.0f, 0.0f, 0.0f }, NULL };

HSD_CameraDescFrustum Ending3D_TextImageCObjDesc = {
    NULL, 0, PROJ_ORTHO, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &var_ending3DTextImageEyeDesc, &var_ending3DTextImageInterestDesc, 0.0f, NULL,
    0.0f, 32768.0f, 0.0f, 480.0f, 0.0f, 640.0f,
};

static inline void HSD_ObjUnref(HSD_Obj* o)
{
    if (o != NULL) {
        if (ref_DEC(o)) {
            hsdDelete(o);
        }
    }
}

/* Render the text canvas p (Ending3D_CreateText) into a new image of its box size times its font scale. */
HSD_ImageDesc* Ending3D_CreateTextImage(HSD_Text* p, s32 lines)
{
    HSD_ImageDesc* d;
    u32 size;
    HSD_CObj* cobj;
    HSD_GObj* gobj;

    if (p == NULL) {
        return NULL;
    }
    d = HSD_ImageDescAlloc();
    d->width = p->box_size_x * p->font_size.x;
    d->height = p->box_size_y * p->font_size.y;
    d->format = 1;
    size = (GXGetTexBufferSize(d->width, d->height, d->format, 0, 0) + 0x1F) & ~0x1F;
    d->image_ptr = HSD_Alloc(size);
    DCFlushRange(d->image_ptr, size);
    cobj = HSD_CObjLoadDesc((HSD_CObjDesc*)&Ending3D_TextImageCObjDesc);
    HSD_CObjSetOrtho(cobj, 0.0f, -p->box_size_y * p->font_size.y, 0.0f, p->box_size_x * p->font_size.x);
    HSD_CObjSetViewportfx4(cobj, 0.0f, p->box_size_x * p->font_size.x, 0.0f, p->box_size_y * p->font_size.y);
    HSD_CObjSetScissorx4(cobj, 0, p->box_size_x * p->font_size.x, 0, p->box_size_y * p->font_size.y);
    gobj = GObj_Create(0, 0, 0);
    GObj_InitUserData(gobj, 0, (void (*)(void*))fn_Ending3D_DestroyText, p);
    HSD_SetEraseColor(0, 0, 0, 0);
    HSD_StartRender(3);
    if (HSD_CObjSetCurrent(cobj)) {
        HSD_SisLib_GXLink(gobj, 2);
        if (lines) {
            Ending3D_DrawTextLine(p->box_size_x, p->box_size_y);
        }
        HSD_CObjEndCurrent();
    }
    HSD_EndRender();
    GXSetTexCopySrc(0, 0, d->width, d->height);
    GXSetTexCopyDst(d->width, d->height, 0x28, d->mipmap != 0);
    HSD_StateSetZMode(1, 3, 1);
    GXCopyTex(d->image_ptr, 1);
    GXPixModeSync();
    GXInvalidateTexAll();
    HSD_GObjUserDataUnlink(gobj);
    HSD_GObjFree(gobj);
    HSD_ObjUnref(&cobj->parent);
    return d;
}

void fn_Ending3D_DestroyText(HSD_Text* text) {
    HSD_SisLib_Destroy(text);
}

void Ending3D_DrawTextLine(u32 n, u32 h) {
    GXColor color;
    f32 mtx[3][4];
    volatile f32* fifo = (volatile f32*)0xCC008000;
    GXSetBlendMode(1, 4, 5, 0);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(7, 9, 1, 4, 0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetNumChans(1);
    GXSetTevOrder(0, 0xff, 0xff, 4);
    GXSetTevOp(0, 4);
    GXSetTevColorIn(0, 0xf, 0xf, 0xf, 2);
    GXSetTevColorOp(0, 0, 0, 0, 0, 0);
    GXSetTevAlphaIn(0, 7, 7, 7, 1);
    GXSetTevAlphaOp(0, 0, 0, 0, 0, 0);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), mtx);
    GXLoadPosMtxImm(mtx, 0);
    color.r = 0xff;
    color.g = 0xff;
    color.b = 0xff;
    color.a = 0xff;
    GXSetTevColor(1, color);
    GXSetLineWidth(0x12, 0);
    GXBegin(0xa8, 7, 2);
    *fifo = 0.0f;
    *fifo = -148.0f;
    *fifo = 0.0f;
    *fifo = (f32)n;
    *fifo = -148.0f;
    *fifo = 0.0f;
    HSD_StateInvalidate(-1);
    HSD_ClearVtxDesc();
}

/* void* parameter: an HSD_DObj* one gives the copies in Ending3D_SetJObjImage other registers. */
static void Ending3D_CompileTev(void* dobj) { if (dobj != NULL) { dobj = ((HSD_DObj*)dobj)->mobj; HSD_MObjCompileTev(dobj); } }

/* Put `desc` on every textured material of the joint tree (a fresh TObj each, its flags 0x00F00000 field set to 5). */
void Ending3D_SetJObjImage(HSD_JObj* jobj, HSD_ImageDesc* desc)
{
    HSD_JObj* j;
    HSD_DObj* d;

    if (jobj != NULL) {
    for (j = jobj; j != NULL; j = j->child) {
        Ending3D_SetJObjImage(j->next, desc);
        for (d = HSD_JObjGetDObj(j); d != NULL; d = d->next) {
            if (d->mobj != NULL && d->mobj->tobj != NULL) {
                HSD_TObjInsertNext(d->mobj->tobj, Ending3D_LoadImageTObj(desc));
                d->mobj->tobj->flags &= 0xFF0FFFFF;
                d->mobj->tobj->flags |= 0x500000;
                Ending3D_CompileTev(d);
            }
        }
    }
    }
}

/* The (u32) round trip generates no code; it is there for the register use of Ending3D_SetJObjImage, which has copies
 * of this function. */
HSD_TObj* Ending3D_LoadImageTObj(HSD_ImageDesc* desc)
{
    HSD_TObj* t = HSD_TObjLoadDesc(&var_ending3DImageTObjDesc);
    t->imagedesc = desc;
    t = (HSD_TObj*)(u32)t;
    return t;
}

HSD_Text* Ending3D_CreateText(s32 sis_idx, u32 w, u32 h) {
    HSD_Text* r = HSD_SisLib_CreateGObj(0, -1, 0.0f, 0.0f, 0.0f, (f32)w, (f32)h);
    r->font_size.x = 1.0f;
    r->font_size.y = 1.0f;
    HSD_SisLib_SetSisText(r, sis_idx);
    return r;
}
