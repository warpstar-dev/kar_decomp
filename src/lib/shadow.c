#include "types.h"
#include "msl/float.h"
#include "sysdolphin/baselib/list.h"
#include "sysdolphin/baselib/objalloc.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "msl/string.h"
#include "msl/math_inline.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/shadow.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/util.h"
#include "sysdolphin/baselib/object.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/tev.h"
#include "sysdolphin/baselib/texp.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/perf.h"
#include "sysdolphin/baselib/mtx.h"
#include "dolphin/gx.h"

HSD_ObjAllocData shadow_alloc_data; 

HSD_ObjAllocData* HSD_ShadowGetAllocData(void)
{
    return &shadow_alloc_data;
}

void HSD_ShadowInitAllocData(void)
{
    HSD_ObjAllocInit(&shadow_alloc_data, sizeof(HSD_Shadow), 4);
}

static inline HSD_TObj* makeShadowTObj(void)
{
    HSD_TObj* shadowTObj;
    shadowTObj = HSD_TObjAlloc();
    shadowTObj->src = 0;
    shadowTObj->wrap_s = 0;
    shadowTObj->wrap_t = 0;
    shadowTObj->flags = 0x540103;
    shadowTObj->imagedesc = HSD_ImageDescAlloc();
    return shadowTObj;
}

HSD_Shadow* HSD_ShadowAlloc(void)
{
    HSD_Shadow* shadow;

    shadow = HSD_ObjAlloc(&shadow_alloc_data);
    memset(shadow, 0, sizeof(HSD_Shadow));
    shadow->camera = HSD_CObjAlloc();
    shadow->texture = makeShadowTObj();

    shadow->scaleS = 0.5f;
    shadow->scaleT = -0.5f;
    shadow->transS = 0.5f;
    shadow->transT = 0.5f;
    shadow->intensity = 0;

    shadow->texture->imagedesc->format = 0;
    shadow->texture->imagedesc->width = 256;
    shadow->texture->imagedesc->height = 256;

    {
        f32 a = 0.0f;
        f32 b = 256.0f;
        HSD_CObjSetViewportfx4(shadow->camera, a, b, a, b);
    }
    HSD_CObjSetScissorx4(shadow->camera, 0, 256, 0, 256);

    return shadow;
}

void HSD_ShadowRemove(HSD_Shadow* shadow)
{
    HSD_CObj* cobj;
    HSD_TObj* tobj;

    if (shadow == NULL) {
        return;
    }
    if ((cobj = shadow->camera) != NULL) {
        if (ref_DEC(cobj)) {
            hsdDelete(cobj);
        }
    }
    HSD_ShadowDeleteObject(shadow, 0);
    if (shadow->active) {
        HSD_MObjDeleteShadowTexture(shadow->texture);
    }
    if (shadow->texture->imagedesc->image_ptr != NULL) {
        HSD_Free(shadow->texture->imagedesc->image_ptr);
    }
    tobj = shadow->texture;
    HSD_ImageDescFree(tobj->imagedesc);
    HSD_TObjFree(tobj);
    HSD_ObjFree(&shadow_alloc_data, shadow);
}

void HSD_ShadowInit(HSD_Shadow* shadow)
{
    HSD_ImageDesc* imagedesc;

    HSD_ASSERT(245, shadow);
    imagedesc = shadow->texture->imagedesc;
    GXSetTexCopySrc(0, 0, imagedesc->width, imagedesc->height);
    GXSetTexCopyDst(imagedesc->width, imagedesc->height, 0x20, 0);
}

void HSD_ShadowSetSize(HSD_Shadow* shadow, u16 width, u16 height)
{
    u32 size;
    HSD_ImageDesc* imgdesc;

    HSD_ASSERT(0x115, shadow);
    HSD_ASSERT(0x116, width > 0);
    HSD_ASSERT(0x117, height > 0);

    imgdesc = shadow->texture->imagedesc;
    if (imgdesc->image_ptr == NULL || imgdesc->width != width || imgdesc->height != height) {
        if (imgdesc->image_ptr != NULL) {
            HSD_Free(imgdesc->image_ptr);
        }
        size = GXGetTexBufferSize(width, height, 0, 0, 0);
        HSD_ASSERT(0x122, size > 0);
        imgdesc->image_ptr = HSD_Alloc(size);
        imgdesc->width = width;
        imgdesc->height = height;
        HSD_CObjSetViewportfx4(shadow->camera, 0.0f, width, 0.0f, height);
        HSD_CObjSetScissorx4(shadow->camera, 0, width, 0, height);
    }
}

void HSD_ShadowStartRender(HSD_Shadow* shadow)
{
    static HSD_Chan chan = {
        NULL, GX_COLOR0A0, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 255 }, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP,
        GX_AF_NONE, NULL,
    };
    static HSD_TevDesc tev = {
        NULL,
        TEVCONF_MODE,
        GX_TEVSTAGE0,
        GX_TEXCOORD_NULL,
        GX_TEXMAP_NULL,
        GX_COLOR0A0,
        { { GX_TEV_ADD, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TEV_ADD, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE, GX_TEVPREV,
            GX_TC_LINEAR } },
    };
    static HSD_PEDesc pedesc = {
        9, 0, 0, 0, GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_SET, GX_ALWAYS, GX_ALWAYS, GX_AOP_AND, GX_ALWAYS,
    };
    f32 projection[4][4];
    HSD_CObj* camera;
    u8 i;
    HSD_ImageDesc* imgdesc;
    HSD_SList* l;

    HSD_ASSERT(0x159, shadow);
    HSD_ASSERT(0x15a, shadow->camera);
    HSD_ASSERT(0x15b, shadow->texture);
    HSD_ASSERT(0x15c, shadow->texture->imagedesc);

    camera = shadow->camera;
    imgdesc = shadow->texture->imagedesc;
    if (shadow->active) {
        HSD_StateInitTev();
        HSD_SetupTevStageAll(&tev);
        HSD_StateSetNumTexGens();
        HSD_SetupPEMode(0, &pedesc);
        chan.mat_color.r = 0xFF;
        chan.mat_color.g = 0xFF;
        chan.mat_color.b = 0xFF;
        HSD_SetupChannelAll(&chan);
        C_MTXOrtho(projection, 1.0f, 0.0F, 0.0F, 1.0f, -1.0f, 1.0f);
        GXSetProjection(projection, 1);
        GXSetViewport(0.0F, 0.0F, imgdesc->width, imgdesc->height, 0.0F, 1.0f);
        GXSetScissor(0, 0, imgdesc->width, imgdesc->height);
        GXLoadPosMtxImm(HSD_IdentityMtx, 0);
        HSD_PerfCurrentStat.nb_mtx_load++;
        GXSetCurrentMtx(0);
        HSD_ClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 0, 0, 0);
        HSD_StateSetCullMode(2);
        GXBegin(0x80, 0, 4);
        *(volatile s8*) 0xCC008000 = 0;
        *(volatile s8*) 0xCC008000 = 1;
        *(volatile s8*) 0xCC008000 = 1;
        *(volatile s8*) 0xCC008000 = 1;
        *(volatile s8*) 0xCC008000 = 1;
        *(volatile s8*) 0xCC008000 = 0;
        *(volatile s8*) 0xCC008000 = 0;
        *(volatile s8*) 0xCC008000 = 0;
        i = shadow->intensity;
        chan.mat_color.r = i;
        chan.mat_color.g = i;
        chan.mat_color.b = i;
        HSD_SetupChannelAll(&chan);
        if (shadow->objects != NULL && HSD_CObjGetEyeDistance(camera) >= FLT_EPSILON && HSD_CObjSetCurrent(camera)) {
            GXSetScissor(2, 2, imgdesc->width - 4, imgdesc->height - 4);
            for (l = shadow->objects; l != NULL; l = l->next) {
                HSD_JObjDispAll(l->data, 0, 5, 0x04000000);
            }
            HSD_CObjEndCurrent();
        }
    }
}

static void makeMatrix(HSD_Shadow* shadow);
void HSD_ShadowEndRender(HSD_Shadow* shadow)
{
    HSD_ImageDesc* idesc;

    HSD_ASSERT(0x1ed, shadow);
    idesc = shadow->texture->imagedesc;
    if (!idesc->image_ptr) {
        HSD_ShadowSetSize(shadow, idesc->width, idesc->height);
    }
    GXCopyTex(idesc->image_ptr, 1);
    GXPixModeSync();
    GXInvalidateTexAll();
    makeMatrix(shadow);
}

void HSD_ShadowSetActive(HSD_Shadow* shadow, int active)
{
    HSD_ImageDesc* idesc;

    HSD_ASSERT(0x23a, shadow);
    if ((shadow->active && active) || (!shadow->active && !active)) {
        return;
    }
    shadow->active = active;
    if (active) {
        idesc = shadow->texture->imagedesc;
        if (!idesc->image_ptr) {
            HSD_ShadowSetSize(shadow, idesc->width, idesc->height);
        }
        HSD_MObjAddShadowTexture(shadow->texture);
    } else {
        HSD_MObjDeleteShadowTexture(shadow->texture);
    }
}

void HSD_ShadowAddObject(HSD_Shadow* shadow, HSD_JObj* jobj)
{
    HSD_SList* list;

    if (!shadow || !jobj) {
        return;
    }

    for (list = shadow->objects; list; list = list->next) {
        if (list->data == jobj) {
            return;
        }
    }
    shadow->objects = HSD_SListAllocAndPrepend(shadow->objects, jobj);
    HSD_JObjRef(jobj);
}

void HSD_ShadowDeleteObject(HSD_Shadow* shadow, HSD_JObj* jobj)
{
    if (!shadow) {
        return;
    }

    if (jobj) {
        HSD_SList** list = &(shadow->objects);
        for (; *list; list = &((*list)->next)) {
            if ((*list)->data == jobj) {
                HSD_JObjUnref(jobj);
                (*list) = HSD_SListRemove(*list);
                return;
            }
        }
    } else {
        while (shadow->objects) {
            HSD_JObjUnref(shadow->objects->data);
            shadow->objects = HSD_SListRemove(shadow->objects);
        }
    }
}

static void makeMatrix(HSD_Shadow* shadow)
{
    static Mtx fallback_mtx = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } };
    Mtx Mprj;

    if (HSD_CObjGetEyeDistance(shadow->camera) < FLT_EPSILON) {
        PSMTXCopy(fallback_mtx, shadow->texture->mtx);
        return;
    }

    switch (HSD_CObjGetProjectionType(shadow->camera)) {
    case 1:
        C_MTXLightPerspective(Mprj, shadow->camera->projection_param.perspective.fov, shadow->camera->projection_param.perspective.aspect,
                                 shadow->scaleS, shadow->scaleT, shadow->transS, shadow->transT);
        break;

    case 2:
        C_MTXLightFrustum(Mprj, shadow->camera->projection_param.frustum.top, shadow->camera->projection_param.frustum.bottom,
                             shadow->camera->projection_param.frustum.left, shadow->camera->projection_param.frustum.right,
                             shadow->camera->near, shadow->scaleS, shadow->scaleT,
                             shadow->transS, shadow->transT);
        break;

    case 3:
        C_MTXLightOrtho(Mprj, shadow->camera->projection_param.ortho.top, shadow->camera->projection_param.ortho.bottom,
                           shadow->camera->projection_param.ortho.left, shadow->camera->projection_param.ortho.right,
                           shadow->scaleS, shadow->scaleT, shadow->transS,
                           shadow->transT);
        break;

    default:
        HSD_ASSERT(0x2BB, 0);
    }

    PSMTXConcat(Mprj, shadow->camera->view_mtx, shadow->texture->mtx);
}

void HSD_ShadowSetViewingRect(HSD_Shadow* shadow, f32 top, f32 bottom, f32 left, f32 right)
{
    HSD_CObj* cobj;
    f32 distance;

    HSD_ASSERT(0x2D2, shadow);

    cobj = shadow->camera;
    distance = HSD_CObjGetEyeDistance(cobj);
    if (distance < FLT_EPSILON) {
        return;
    }

    switch (HSD_CObjGetProjectionType(cobj)) {
    case 1: {
        f32 width, height;

        if (fabs(top) > fabs(bottom)) {
            width = fabs(top);
        } else {
            width = fabs(bottom);
        }
        if (fabs(left) > fabs(right)) {
            height = fabs(left);
        } else {
            height = fabs(right);
        }
        HSD_CObjSetAspect(cobj, height / (width + FLT_EPSILON));
        HSD_CObjSetFov(cobj, 57.29578f * (f32) atan2(width, distance));
    } break;

    case 3:
        HSD_CObjSetOrtho(cobj, top, bottom, left, right);
        break;

    case 2: {
        f32 scale = HSD_CObjGetNear(cobj) / distance;
        if (scale < FLT_EPSILON) {
            scale = FLT_EPSILON;
        }
        HSD_CObjSetFrustum(cobj, scale * top, scale * bottom, scale * left, scale * right);
    } break;

    default:
        HSD_ASSERT(0x2FF, 0);
    }
}

void HSD_ViewingRectInit(HSD_ViewingRect* rect, Vec3* position, Vec3* interest, Vec3* upvector, int perspective)
{
    HSD_ASSERT(0x31E, rect);

    rect->invalid = 0;
    rect->origin = *position;
    PSVECSubtract(interest, position, &rect->eye_v);
    if (vec_normalize_check(&rect->eye_v, &rect->eye_vn) < 0) {
        rect->invalid = 1;
        return;
    }
    PSVECCrossProduct(&rect->eye_vn, upvector, &rect->right_v);
    if (vec_normalize_check(&rect->right_v, &rect->right_v) < 0) {
        HSD_VecGetOrthogonal(&rect->eye_vn, &rect->right_v);
        PSVECNormalize(&rect->right_v, &rect->right_v);
    }
    PSVECCrossProduct(&rect->right_v, &rect->eye_vn, &rect->up_v);
    rect->distance = PSVECMag(&rect->eye_v);

    rect->top = rect->right = -3.4028235e+38f;
    rect->bottom = rect->left = 3.4028235e+38f;
    rect->perspective = perspective != 0;
}

int HSD_ViewingRectCheck(HSD_ViewingRect* rect)
{
    HSD_ASSERT(0x33C, rect);
    return !rect->invalid && rect->top > rect->bottom && rect->right > rect->left;
}

void HSD_ViewingRectAddRect(HSD_ViewingRect* rect, Vec3* position, f32 top, f32 bottom, f32 left, f32 right)
{
    f32 x, y, dot, scale;
    Vec3 o2p, e2p;

    HSD_ASSERT(0x362, rect);
    HSD_ASSERT(0x363, position);
    if (rect->invalid) {
        return;
    }

    PSVECSubtract(position, &rect->origin, &o2p);
    dot = PSVECDotProduct(&o2p, &rect->eye_vn);
    if (rect->perspective) {
        if (dot <= 0.0f) {
            return;
        }
        scale = rect->distance / dot;
        PSVECScale(&o2p, &o2p, scale);
        PSVECSubtract(&o2p, &rect->eye_v, &e2p);
        x = PSVECDotProduct(&rect->right_v, &e2p);
        y = PSVECDotProduct(&rect->up_v, &e2p);

        top *= scale;
        bottom *= scale;
        left *= scale;
        right *= scale;
    } else {
        Vec3 tmp;
        PSVECScale(&rect->eye_vn, &tmp, dot);
        PSVECSubtract(&o2p, &tmp, &e2p);
        x = PSVECDotProduct(&rect->right_v, &e2p);
        y = PSVECDotProduct(&rect->up_v, &e2p);
    }

    if (x + right > rect->right) {
        rect->right = x + right;
    }
    if (x + left < rect->left) {
        rect->left = x + left;
    }
    if (y + top > rect->top) {
        rect->top = y + top;
    }
    if (y + bottom < rect->bottom) {
        rect->bottom = y + bottom;
    }
}

/* the assert text of a function that is not linked */
static char aAssert[] = "a > 0.0F";
