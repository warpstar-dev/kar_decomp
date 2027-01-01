#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/fog.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "game/simpleshadow.h"
#include "msl/math.h"
#include "game/lbvector.h"
#include "msl/string.h"
#include "game/cpdata.h"

SimpleShadowSys simpleShadowSys;

void SimpleShadow_FreeUserData(void* user_data) {
    SimpleShadow* p = user_data;
    if (p->plane_cache != NULL) {
        SimpleShadow_FreePlaneCache(p->plane_cache);
    }
    HSD_ObjFree(&simpleShadowSys.pool, p);
}

s32 SimpleShadow_IsPrimaryPass(void) {
    return simpleShadowSys.in_primary_pass;
}

extern Mtx HSD_IdentityMtx;

static void SimpleShadow_DrawScreenQuad(HSD_CObj* cobj, GXColor color, s32 src, s32 dst)
{
    GXColor c = {0, 0, 0, 0x7F};
    f32 nw;
    f32 w;
    f32 h;
    f32 nh;
    f32 z;
    f32 nz;
    f32 t;
    z = 0.5 * (HSD_CObjGetNear(cobj) + HSD_CObjGetFar(cobj));
    nz = -z;
    t = tan(0.5f * (0.017453292f * cobj->projection_param.perspective.fov));
    h = z * t;
    w = h * cobj->projection_param.perspective.aspect;
    nh = -h;
    nw = -w;
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetTevOp(0, 4);
    GXSetCullMode(2);
    GXSetAlphaCompare(7, 0, 1, 7, 0);
    GXSetZCompLoc(1);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 1, 0, 0, 2);
    GXClearVtxDesc();
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 0xB, 1, 5, 0);
    GXLoadPosMtxImm((MtxPtr)HSD_IdentityMtx, 0);
    GXSetCurrentMtx(0);
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(0xB, 1);
    GXSetZMode(0, 1, 0);
    GXSetColorUpdate(0);
    GXSetAlphaUpdate(1);
    GXSetBlendMode(2, 0, 0, 7);
    GXBegin(0x80, 0, 4);
    GXPosition3f32(nw, h, nz);
    GXColor4u8(c.r, c.g, c.b, c.a);
    GXPosition3f32(w, h, nz);
    GXColor4u8(c.r, c.g, c.b, c.a);
    GXPosition3f32(w, nh, nz);
    GXColor4u8(c.r, c.g, c.b, c.a);
    GXPosition3f32(nw, nh, nz);
    GXColor4u8(c.r, c.g, c.b, c.a);
    GXSetColorUpdate(1);
    GXSetBlendMode(1, src, dst, 5);
    GXBegin(0x80, 0, 4);
    GXPosition3f32(nw, h, nz);
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXPosition3f32(w, h, nz);
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXPosition3f32(w, nh, nz);
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXPosition3f32(nw, nh, nz);
    GXColor4u8(color.r, color.g, color.b, color.a);
}

extern HSD_GObj** HSD_GObjPLinkHead;

void SimpleShadow_GX(HSD_GObj* skip, u32 pass)
{
    HSD_GObj* groups[8][12];
    HSD_JObj* jobj;
    HSD_GObj* gobj;
    HSD_CObj* cobj;
    u32 i;
    u32 j;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 12; j++) {
            groups[i][j] = 0;
        }
    }
    if (pass != 0) {
        return;
    }
    cobj = HSD_CObjGetCurrent();
    SimpleShadow_ResetVtxCache();
    HSD_FogSet(NULL);
    gobj = HSD_GObjPLinkHead[15];
    if (SimpleShadow_GetDrawEnabled() != 0) {
        SimpleShadowSys* sys = &simpleShadowSys;
        for (; gobj != NULL; gobj = gobj->next) {
            if (gobj == skip) {
                continue;
            }
            if (SimpleShadow_GetGroup(gobj) != 8) {
                SimpleShadow_AppendToGroup(gobj, groups[SimpleShadow_GetGroup(gobj)]);
            } else if (SimpleShadow_GetRenderFlag(gobj) != 0) {
                sys->in_primary_pass = 1;
                jobj = gobj->hsd_obj;
                if (fn_SimpleShadow_GetPrimaryPass() != 0 || SimpleShadow_GetPrimaryPassOverride(gobj) != 0) {
                    SimpleShadow_SetColorUpdate(1);
                } else {
                    SimpleShadow_SetColorUpdate(0);
                }
                HSD_JObjDispAll(jobj, NULL, 1, 0);
                SimpleShadow_ResetVtxCache();
                sys->in_primary_pass = 0;
                if (fn_SimpleShadow_GetSecondaryPass() != 0 || SimpleShadow_GetSecondaryPassOverride(gobj) != 0) {
                    SimpleShadow_SetColorUpdate(1);
                } else {
                    SimpleShadow_SetColorUpdate(0);
                }
                HSD_JObjDispAll(jobj, NULL, 1, 0);
                SimpleShadow_ResetVtxCache();
            }
        }
    }
    SimpleShadow_DrawScreenQuad(cobj, simpleShadowSys.shadow_color, simpleShadowSys.shadow_blend_src, simpleShadowSys.shadow_blend_dst);
    SimpleShadow_DrawGroups(groups);
    HSD_FogSet(fog_GetCurrent());
    HSD_StateInvalidate(-1);
}

void fn_SimpleShadow_ManagerProc(HSD_GObj* gobj)
{
}

void SimpleShadow_UpdateTransform(HSD_GObj* gobj) {
    SimpleShadow* ud = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 dir;
    Vec3 up;
    Vec3 side;
    f32 m[3][4];
    up = ud->up;
    dir.x = ud->pos.x - ud->end.x;
    dir.y = ud->pos.y - ud->end.y;
    dir.z = ud->pos.z - ud->end.z;
    ud->extents.y = PSVECMag(&dir);
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    lbvector_NormalizeWithAxisFallback(&up, &up);
    lbvector_CrossNormalize(&dir, &up, &side);
    m[0][0] = side.x * ud->extents.x;
    m[1][0] = side.y * ud->extents.x;
    m[2][0] = side.z * ud->extents.x;
    m[0][1] = dir.x * ud->extents.y;
    m[1][1] = dir.y * ud->extents.y;
    m[2][1] = dir.z * ud->extents.y;
    m[0][2] = up.x * ud->extents.z;
    m[1][2] = up.y * ud->extents.z;
    m[2][2] = up.z * ud->extents.z;
    m[0][3] = ud->pos.x;
    m[1][3] = ud->pos.y;
    m[2][3] = ud->pos.z;
    ud->cache_dirty = 1;
    HSD_JObjCopyMtx(jobj, m);
}

u8 var_simpleShadowVolumeDL[] = {
    152, 0, 34, 32, 30, 33, 26, 27, 24, 25, 22, 23, 20, 21, 18, 19, 16, 17, 14, 15, 12, 13, 10, 11, 8, 9, 6, 7, 4, 5, 2, 3,
    0, 1, 29, 32, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

Vec3 var_simpleShadowVolumeVerts[34] = {
    { 0.46194f, 0.0f, 0.191341f },
    { 0.46194f, -0.999999f, 0.191341f },
    { 0.353553f, 0.0f, 0.353553f },
    { 0.353553f, -0.999999f, 0.353553f },
    { 0.191342f, 0.0f, 0.46194f },
    { 0.191342f, -0.999999f, 0.46194f },
    { 0.0f, 0.0f, 0.5f },
    { 0.0f, -0.999999f, 0.5f },
    { -0.191341f, 0.0f, 0.46194f },
    { -0.191341f, -0.999999f, 0.46194f },
    { -0.353553f, 0.0f, 0.353553f },
    { -0.353553f, -0.999999f, 0.353553f },
    { -0.46194f, 0.0f, 0.191342f },
    { -0.46194f, -0.999999f, 0.191342f },
    { -0.5f, 0.0f, 0.0f },
    { -0.5f, -0.999999f, 0.0f },
    { -0.46194f, 0.0f, -0.191342f },
    { -0.46194f, -0.999999f, -0.191342f },
    { -0.353553f, 0.0f, -0.353553f },
    { -0.353553f, -0.999999f, -0.353553f },
    { -0.191342f, 0.0f, -0.46194f },
    { -0.191342f, -0.999999f, -0.46194f },
    { -0.0f, 0.0f, -0.5f },
    { -0.0f, -0.999999f, -0.5f },
    { 0.191342f, 0.0f, -0.46194f },
    { 0.191342f, -0.999999f, -0.46194f },
    { 0.353553f, 0.0f, -0.353553f },
    { 0.353553f, -0.999999f, -0.353553f },
    { 0.0f, 0.0f, 0.0f },
    { 0.5f, 0.0f, 0.0f },
    { 0.46194f, 0.0f, -0.191342f },
    { 0.0f, -0.999999f, 0.0f },
    { 0.5f, -0.999999f, 0.0f },
    { 0.46194f, -0.999999f, -0.191342f },
};

void SimpleShadow_CreateManager(void) {
    HSD_GObj* gobj;
    int i;
    memset(&simpleShadowSys, 0, 0xCC);
    for (i = 0; i < 8; i++) {
        simpleShadowSys.layer_a[i] = 7;
        simpleShadowSys.layer_b[i] = 6;
    }
    simpleShadowSys.shadow_color.r = 0;
    simpleShadowSys.shadow_color.g = 0;
    simpleShadowSys.shadow_color.b = 0;
    simpleShadowSys.shadow_color.a = 0;
    simpleShadowSys.shadow_blend_src = 0;
    simpleShadowSys.shadow_blend_dst = 6;
    simpleShadowSys.draw_enabled = 1;
    HSD_ObjAllocInit(&simpleShadowSys.pool, sizeof(SimpleShadow), 4);
    gobj = (void*)GObj_Create(0x18, 0xF, 0);
    GObj_SetupGXLink(gobj, SimpleShadow_GX, 2, 1);
    HSD_GObj_SetupProc(gobj, fn_SimpleShadow_ManagerProc, 0x15);
    simpleShadowSys.gobj = gobj;
    SimpleShadow_InitPlanes();
    SimpleShadow_BuildPlanes(var_simpleShadowVolumeDL, var_simpleShadowVolumeVerts);
}

void SimpleShadow_DestroyAll(void) {
    HSD_GObj* p;
    for (p = HSD_GObjPLinkHead[15]; p != NULL; p = HSD_GObjPLinkHead[15]) {
        HSD_GObjFree(p);
    }
}

s32 SimpleShadow_GetDrawEnabled(void) {
    return simpleShadowSys.draw_enabled;
}

s32 fn_SimpleShadow_GetPrimaryPass(void) {
    return simpleShadowSys.primary_pass;
}

s32 fn_SimpleShadow_GetSecondaryPass(void) {
    return simpleShadowSys.secondary_pass;
}

/* the default model: one white column over the vertices of the point test's box */
HSD_PEDesc var_simpleShadowPEDesc = { 0x1A, 0, 0, 0, 1, 6, 1, 5, 3, 7, 0, 7 };
HSD_Material var_simpleShadowMaterial = {
    { 0x80, 0x80, 0x80, 0xFF }, { 0xB3, 0xB3, 0xB3, 0xFF }, { 0xFF, 0xFF, 0xFF, 0xFF }, 1.0f, 50.0f,
};
HSD_MObjDesc var_simpleShadowMObjDesc = { NULL, 0x2001, NULL, &var_simpleShadowMaterial, NULL, &var_simpleShadowPEDesc };
HSD_VtxDescList var_simpleShadowVtxDesc[2] = {
    { 9, 2, 1, 4, 0, sizeof(Vec3), var_simpleShadowVolumeVerts }, /* position, u8 index, XYZ, f32 */
    { 0xFF, 2, 0, 4, 0, 0, NULL },
};
/* a triangle strip of 0x5D vertices */
u8 var_simpleShadowDisplayList[0x80] = {
    152, 0, 93, 31, 32, 33, 30, 33, 26, 33, 27, 31, 27, 25, 27, 24,
    26, 28, 30, 29, 32, 1, 31, 1, 3, 1, 0, 29, 0, 28, 0, 2,
    3, 5, 31, 5, 7, 5, 4, 2, 4, 28, 4, 6, 7, 9, 31, 9,
    11, 9, 8, 6, 8, 28, 8, 10, 11, 13, 31, 13, 15, 13, 12, 10,
    12, 28, 12, 14, 15, 17, 31, 17, 19, 17, 16, 14, 16, 28, 16, 18,
    19, 21, 31, 23, 25, 22, 24, 22, 28, 20, 18, 20, 21, 20, 23, 22,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
HSD_PObjDesc var_simpleShadowPObjDesc = {
    NULL, NULL, var_simpleShadowVtxDesc, 0x4000, sizeof(var_simpleShadowDisplayList) / 32, var_simpleShadowDisplayList, NULL,
};
HSD_DObjDesc var_simpleShadowDObjDesc = { NULL, NULL, &var_simpleShadowMObjDesc, &var_simpleShadowPObjDesc };
HSD_Joint var_simpleShadowJointDesc = {
    NULL, 0x10040000, NULL, NULL, &var_simpleShadowDObjDesc,
    { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, NULL, NULL,
};

/* the volume template */
SimpleShadow var_simpleShadowInit = {
    { 0.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 1.0f }, 1, 0, 0, 0, 1, NULL, 8,
};

struct HSD_GObj* SimpleShadow_CreateGObj(void* desc) {
    HSD_GObj* gobj = (void*)GObj_Create(0x18, 0xF, 0);
    void* jobj;
    SimpleShadow* ud;
    if (desc == NULL) {
        jobj = SimpleShadow_CreateJoint(&var_simpleShadowJointDesc);
    } else {
        jobj = SimpleShadow_CreateJoint(desc);
    }
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    ud = HSD_ObjAlloc(&simpleShadowSys.pool);
    *ud = var_simpleShadowInit;
    GObj_InitUserData(gobj, 0x18, SimpleShadow_FreeUserData, ud);
    HSD_GObj_SetupProc(gobj, SimpleShadow_UpdateTransform, 0x15);
    return gobj;
}

void SimpleShadow_DestroyGObj(struct HSD_GObj* gobj) {
    HSD_GObjFree(gobj);
}

void SimpleShadow_SetRenderEnable(HSD_GObj* gobj) {
    ((SimpleShadow*)gobj->user_data)->visible = 1;
}

void SimpleShadow_SetRenderDisable(HSD_GObj* gobj) {
    ((SimpleShadow*)gobj->user_data)->visible = 0;
}

s32 SimpleShadow_GetRenderFlag(HSD_GObj* gobj)
{
    return ((SimpleShadow*)gobj->user_data)->visible;
}

s32 SimpleShadow_GetPrimaryPassOverride(HSD_GObj* gobj)
{
    return ((SimpleShadow*)gobj->user_data)->primary_pass;
}

s32 SimpleShadow_GetSecondaryPassOverride(HSD_GObj* gobj)
{
    return ((SimpleShadow*)gobj->user_data)->secondary_pass;
}

void SimpleShadow_SetExtents(HSD_GObj* gobj, Vec3* v) {
    ((SimpleShadow*)gobj->user_data)->extents = *v;
}

void SimpleShadow_SetUp(HSD_GObj* gobj, Vec3* in) {
    ((SimpleShadow*)gobj->user_data)->up = *in;
}

void SimpleShadow_SetEndpoints(HSD_GObj* gobj, Vec3* a, Vec3* b) {
    SimpleShadow* v = gobj->user_data;
    v->pos = *a;
    v->end = *b;
}

void SimpleShadow_EnablePointTest(HSD_GObj* gobj) {
    ((SimpleShadow*)gobj->user_data)->point_test = 1;
}

void SimpleShadow_DisablePointTest(HSD_GObj* gobj) {
    ((SimpleShadow*)gobj->user_data)->point_test = 0;
}

/* the unit box -> the volume: its axes are dir x up, dir and up, each scaled by the extents */
static inline void makeBoxMtx(SimpleShadow* ud, Vec3* dir, Vec3* up, Mtx m) {
    Vec3 side;

    lbvector_CrossNormalize(dir, up, &side);
    m[0][0] = side.x * ud->extents.x;
    m[1][0] = side.y * ud->extents.x;
    m[2][0] = side.z * ud->extents.x;
    m[0][1] = dir->x * ud->extents.y;
    m[1][1] = dir->y * ud->extents.y;
    m[2][1] = dir->z * ud->extents.y;
    m[0][2] = up->x * ud->extents.z;
    m[1][2] = up->y * ud->extents.z;
    m[2][2] = up->z * ud->extents.z;
    m[0][3] = ud->pos.x;
    m[1][3] = ud->pos.y;
    m[2][3] = ud->pos.z;
}

BOOL SimpleShadow_ContainsPoint(HSD_GObj* gobj, Vec3* p) {
    SimpleShadow* ud = gobj->user_data;
    Vec3 dir;
    Vec3 up;
    f32 m[3][4];
    if (ud->point_test != 0) {
        dir.x = ud->pos.x - ud->end.x;
        dir.y = ud->pos.y - ud->end.y;
        dir.z = ud->pos.z - ud->end.z;
        up = ud->up;
        lbvector_NormalizeWithAxisFallback(&up, &up);
        lbvector_NormalizeWithAxisFallback(&dir, &dir);
        makeBoxMtx(ud, &dir, &up, m);
        if (ud->plane_cache == NULL) {
            ud->plane_cache = SimpleShadow_AllocPlaneCache();
        }
        if (ud->cache_dirty != 0) {
            SimpleShadow_RebuildPlaneCache(ud->plane_cache, m);
            ud->cache_dirty = 0;
        }
        if (SimpleShadow_IsPointInsidePlanes(ud->plane_cache, p)) {
            return TRUE;
        }
    }
    return FALSE;
}

u8 SimpleShadow_GetEraseAlphaAt(Vec3* p) {
    HSD_GObj* g;
    for (g = HSD_GObjPLinkHead[15]; g != NULL; g = g->next) {
        if (g != simpleShadowSys.gobj && SimpleShadow_GetGroup(g) == 8 && SimpleShadow_ContainsPoint(g, p)) {
            return 0x7F;
        }
    }
    return 0xFF;
}

void SimpleShadow_SetGroupColor(s32 i, GXColor w) {
    simpleShadowSys.color[i] = w;
}

void SimpleShadow_SetGroupBlend(s32 i, s32 a, s32 b) {
    simpleShadowSys.layer_a[i] = a;
    simpleShadowSys.layer_b[i] = b;
}

void SimpleShadow_SetGroup(HSD_GObj* gobj, s32 group) {
    SimpleShadow* shadow = gobj->user_data;
    shadow->group = group;
}

s32 SimpleShadow_GetGroup(HSD_GObj* gobj)
{
    return ((SimpleShadow*)gobj->user_data)->group;
}

void SimpleShadow_AppendToGroup(HSD_GObj* gobj, HSD_GObj** group) {
    s32 i;
    for (i = 0; i < 12; i++) {
        if (group[i] == NULL) {
            group[i] = gobj;
            return;
        }
    }
}

/* SimpleShadow_ContainsPoint once more; as a call of it, itemVisible's o and the list pointer swap registers */
static inline s32 itemVisible(SimpleShadow* o, Vec3* eye) {
    Vec3 cross;
    Vec3 dir;
    Vec3 up;
    f32 m[3][4];

    if (o->point_test != 0) {
        dir.x = o->pos.x - o->end.x;
        dir.y = o->pos.y - o->end.y;
        dir.z = o->pos.z - o->end.z;
        up = o->up;
        lbvector_NormalizeWithAxisFallback(&up, &up);
        lbvector_NormalizeWithAxisFallback(&dir, &dir);
        lbvector_CrossNormalize(&dir, &up, &cross);
        m[0][0] = cross.x * o->extents.x;
        m[1][0] = cross.y * o->extents.x;
        m[2][0] = cross.z * o->extents.x;
        m[0][1] = dir.x * o->extents.y;
        m[1][1] = dir.y * o->extents.y;
        m[2][1] = dir.z * o->extents.y;
        m[0][2] = up.x * o->extents.z;
        m[1][2] = up.y * o->extents.z;
        m[2][2] = up.z * o->extents.z;
        m[0][3] = o->pos.x;
        m[1][3] = o->pos.y;
        m[2][3] = o->pos.z;
        if (o->plane_cache == NULL) {
            o->plane_cache = SimpleShadow_AllocPlaneCache();
        }
        if (o->cache_dirty != 0) {
            SimpleShadow_RebuildPlaneCache(o->plane_cache, m);
            o->cache_dirty = 0;
        }
        if (SimpleShadow_IsPointInsidePlanes(o->plane_cache, eye) != 0) {
            return 1;
        }
    }
    return 0;
}

static inline s32 anyVisible(HSD_GObj** list, Vec3* eye) {
    HSD_GObj** p;
    SimpleShadow* o;
    s32 j;
    for (j = 0, p = list; j < 8; j++, p++) {
        if (*p == NULL) {
            break;
        }
        o = (*p)->user_data;
        if (itemVisible(o, eye)) {
            return 1;
        }
    }
    return 0;
}

static inline void* idPtr(void* v) { return v; }
static inline s32 idS32(s32 v) { return v; }
static inline GXColor getColor(SimpleShadowSys* g, s32 i) {
    return g->color[i];
}

void SimpleShadow_DrawGroups(HSD_GObj* lists[][12]) {
    SimpleShadowSys* g = &simpleShadowSys;
    s32 i;
    s32 j;
    HSD_GObj* it;
    void* jobj;
    HSD_CObj* cobj;
    s32 a;
    s32 b;
    GXColor erase;
    GXColor col;
    Vec3 eye;

    for (i = 0; i < 8; i++) {
        if (lists[i][0] == NULL) {
            continue;
        }
        cobj = HSD_CObjGetCurrent();
        col = getColor(g, i);
        a = idS32(g->layer_a[i]);
        b = idS32(g->layer_b[i]);
        erase = HSD_JObjGetSPtclColor();
        HSD_CObjGetEyePosition(HSD_CObjGetCurrent(), &eye);
        if (anyVisible(lists[i], &eye)) {
            erase.a = 0x7F;
        } else {
            erase.a = 0xFF;
        }
        HSD_SetEraseColor(erase.r, erase.g, erase.b, erase.a);
        HSD_CObjEraseScreen(cobj, 0, 1, 0);
        for (j = 0; j < 12; j++) {
            it = lists[i][j];
            if (it == NULL) {
                break;
            }
            simpleShadowSys.in_primary_pass = 1;
            jobj = idPtr(it->hsd_obj);
            if (fn_SimpleShadow_GetPrimaryPass() != 0 || SimpleShadow_GetPrimaryPassOverride(it) != 0) {
                SimpleShadow_SetColorUpdate(1);
            } else {
                SimpleShadow_SetColorUpdate(0);
            }
            HSD_JObjDispAll(jobj, 0, 1, 0);
            SimpleShadow_ResetVtxCache();
            simpleShadowSys.in_primary_pass = 0;
            if (fn_SimpleShadow_GetSecondaryPass() != 0 || SimpleShadow_GetSecondaryPassOverride(it) != 0) {
                SimpleShadow_SetColorUpdate(1);
            } else {
                SimpleShadow_SetColorUpdate(0);
            }
            HSD_JObjDispAll(jobj, 0, 1, 0);
            SimpleShadow_ResetVtxCache();
        }
        SimpleShadow_DrawScreenQuad(cobj, col, a, b);
    }
}
