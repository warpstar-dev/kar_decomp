#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/shadow.h"
#include "sysdolphin/baselib/initialize.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbarealightzone.h"
#include "game/lbshadow.h"
#include "game/lbvector.h"
#include "game/lbnet.h"
#include "game/lbairride.h"

HSD_ObjAllocData lbShadow_alloc_data; 

void lbShadow_Init(void) {
    HSD_ObjAllocInit(&lbShadow_alloc_data, 0x24, 4);
}

extern HSD_GObj** HSD_GObjPLinkHead;
extern HSD_GObj** HSD_GObjGXLinkHead;
extern HSD_GObj* hsdGObj_current_render;

#define K0 0.0f
#define K1 1.0f

static inline HSD_LObj* LObjNext(HSD_LObj* l)
{
    if (l == NULL) {
        return NULL;
    }
    return l->next;
}

static inline HSD_LObj* findLight(void)
{
    HSD_GObj* g;
    HSD_LObj* l;

    for (g = *HSD_GObjGXLinkHead; g != NULL; g = g->next_gx) {
        for (l = g->hsd_obj; l != NULL; l = LObjNext(l)) {
            if (l->flags & 3) {
                return l;
            }
        }
    }
    OSReport("cant fine shadow light!\n");
    __assert("lbshadow.c", 0x38, "0");
    return NULL;
}

void lbShadow_RenderAll(void)
{
    HSD_ViewingRect rect;
    Vec3 lightPos;
    Vec3 lightDir;
    Vec3 upVec;
    Vec3 lightVec;
    Vec3 fixPos;
    Vec3 fixUp;
    Vec3 rightVec;
    Vec3 normDir;
    Vec3 eye;
    Vec3 inter;
    Vec3 pos;
    Vec3 up;
    HSD_GObj* node;
    LbShadow* d;
    HSD_GObj* g;
    HSD_LObj* lobj;
    char* base = 0;

    node = HSD_GObjPLinkHead[15];
    if (node == NULL) {
        return;
    }
    lobj = findLight();
    if (!HSD_LObjGetPosition(lobj, &lightPos)) {
        OSReport("coudn t get light position ...\n");
        __assert("lbshadow.c", 0x4e, "0");
    }
    if (HSD_LObjGetInterest(lobj, &lightDir)) {
        lightPos.x -= lightDir.x;
        lightPos.y -= lightDir.y;
        lightPos.z -= lightDir.z;
        lightDir.x = lightDir.y = lightDir.z = K0;
    } else {
        lightDir.x = lightDir.y = lightDir.z = K0;
    }
    lightVec.x = lightPos.x - lightDir.x;
    lightVec.y = lightPos.y - lightDir.y;
    lightVec.z = lightPos.z - lightDir.z;
    if (PSVECMag(&lightVec) < 0.001f) {
        return;
    }
    if (lightVec.x * lightVec.x + lightVec.z * lightVec.z > 0.0000010000001f) {
        upVec.x = K0;
        upVec.z = K0;
        upVec.y = K1;
        normDir.x = lightDir.x - lightPos.x;
        normDir.y = lightDir.y - lightPos.y;
        normDir.z = lightDir.z - lightPos.z;
        if (lbvector_NormalizeWithAxisFallback(&normDir, &normDir) < 100.0f) {
            lightPos.x = -(100.0f * normDir.x - lightDir.x);
            lightPos.y = -(100.0f * normDir.y - lightDir.y);
            lightPos.z = -(100.0f * normDir.z - lightDir.z);
        }
        lbvector_CrossNormalize(&upVec, &normDir, &rightVec);
        lbvector_CrossNormalize(&normDir, &rightVec, &upVec);
    } else {
        upVec.x = K0;
        upVec.y = K0;
        upVec.z = (-1.0f);
    }
    {
        f32 one;
        f32 zero;
        zero = K0;
        one = K1;
        fixPos.x = zero;
        fixPos.y = one;
        fixPos.z = zero;
        fixUp.x = one;
        fixUp.y = zero;
        fixUp.z = one;
    }
    for (; node != NULL; node = node->next) {
        d = node->user_data;
        if (d->inactive) {
            continue;
        }
        if (d->var_light_from_above) {
            pos = fixPos;
            pos.y = 100.0f;
            up = fixUp;
        } else {
            pos = lightPos;
            up = upVec;
        }
        HSD_ShadowSetIntensity(d->shadow, d->intensity);
        eye.x = d->pos.x + pos.x;
        eye.y = d->pos.y + pos.y;
        eye.z = d->pos.z + pos.z;
        inter.x = d->pos.x + lightDir.x;
        inter.y = d->pos.y + lightDir.y;
        inter.z = d->pos.z + lightDir.z;
        HSD_CObjSetEyePosition(d->shadow->camera, &eye);
        HSD_CObjSetInterest(d->shadow->camera, &inter);
        HSD_CObjSetUpVector(d->shadow->camera, &up);
        HSD_ViewingRectInit(&rect, &eye, &inter, &up, 0);
        {
            f32 s = d->size;
            f32 top = 1.2f * s;
            f32 bot = 1.2f * -s;
            HSD_ViewingRectAddRect(&rect, &d->pos, top, bot, bot, top);
        }
        if (HSD_ViewingRectCheck(&rect)) {
            HSD_ShadowSetViewingRect(d->shadow, rect.top, rect.bottom, rect.left, rect.right);
        } else {
{
            f32 t = 128.0f;
            f32 b = (-128.0f);
            HSD_CObjSetOrtho(d->shadow->camera, t, b, b, t);
            }
        }
        HSD_ShadowInit(d->shadow);
        HSD_StartRender(3);
        hsdGObj_current_render = d->owner;
        if (d->cb != NULL) {
            d->cb(d->owner);
        }
        HSD_ShadowStartRender(d->shadow);
        HSD_ShadowEndRender(d->shadow);
        HSD_EndRender();
    }
}

HSD_GObj* lbShadow_Create(HSD_GObj* owner) {
    HSD_Shadow* shadow;
    HSD_JObj* jobj;
    HSD_GObj* gobj;
    LbShadow* data;

    gobj = GObj_Create(0x18, 0xF, 0);
    data = HSD_ObjAlloc(&lbShadow_alloc_data);
    GObj_InitUserData(gobj, 0x18, lbShadow_Free, data);
    data->owner = owner;
    jobj = owner->hsd_obj;
    shadow = HSD_ShadowAlloc();
    HSD_CObjSetProjectionType(shadow->camera, 3);
    HSD_CObjSetNear(shadow->camera, 0.001f);
    HSD_CObjSetFar(shadow->camera, 5000.0f);
    HSD_CObjSetFlags(shadow->camera, 1);
    HSD_ShadowSetSize(shadow, 0x200, 0x200);
    HSD_ShadowSetIntensity(shadow, 0xC0);
    shadow->scaleS = 0.45f;
    shadow->scaleT = (-0.45f);
    HSD_ShadowAddObject(shadow, jobj);
    HSD_ShadowSetActive(shadow, 1);
    data->shadow = shadow;
    data->cb = NULL;
    data->intensity = 0x80;
    data->inactive = 0;
    return gobj;
}

void lbShadow_Activate(HSD_GObj* p) {
    LbShadow* d = p->user_data;
    if (d->inactive) {
        d->inactive = 0;
        HSD_ShadowSetActive(d->shadow, 1);
    }
}

void lbShadow_Deactivate(HSD_GObj* p) {
    LbShadow* d = p->user_data;
    if (!d->inactive) {
        d->inactive = 1;
        HSD_ShadowSetActive(d->shadow, 0);
    }
}

void lbShadow_SetCenter(HSD_GObj* p, Vec3* v, f32 size) {
    LbShadow* d = p->user_data;
    d->pos = *v;
    d->size = size;
}

void lbShadow_SetLightFromAbove(HSD_GObj* p) {
    LbShadow* d = p->user_data;
    d->var_light_from_above = 1;
}

void lbShadow_Free(void* user_data) {
    LbShadow* p = user_data;

    HSD_ShadowRemove(p->shadow);
    HSD_ObjFree(&lbShadow_alloc_data, p);
}

void JObj_EnableShadow(HSD_JObj* p) {
    JObj_SetMOBJFlags(p, 0x04000000);
    if (HSD_JObjGetChild(p) != NULL) {
        JObj_SetAllMOBJFlags(p, 0x04000000);
    }
}
