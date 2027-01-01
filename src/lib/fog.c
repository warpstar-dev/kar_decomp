/* HSD_Fog / HSD_FogAdj (types in fog.h; KAR layouts differ from Melee's) */
#include "types.h"
#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx.h"
#include "dolphin/mtxtypes.h"
#include "msl/string.h"
#include "sysdolphin/baselib/forward.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/object.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/fog.h"

void FogInfoInit(void);
void FogAdjInfoInit(void);

HSD_FogInfo hsdFog = { FogInfoInit };
HSD_FogAdjInfo hsdFogAdj = { FogAdjInfoInit };

HSD_Fog* FogCurrent;

void fog_SetCurrent(HSD_Fog* fog)
{
    FogCurrent = fog;
    HSD_FogSet(fog);
}

HSD_Fog* fog_GetCurrent(void)
{
    return FogCurrent;
}

void HSD_FogSet(HSD_Fog* fog) {
    HSD_FogAdj* fog_adj;
    HSD_CObj* cobj;
    u32 flags;
    GXFogAdjTable tbl;
    f32 v[6];
    s32 range;
    s32 width;
    f32(*mtx)[4];

    if (fog == NULL) {
        GXColor color = { 0, 0, 0, 0 };
        GXSetFog(0, 0.0f, 0.0f, 0.0f, 0.0f, color);
        return;
    }

    cobj = HSD_CObjGetCurrent();
    if (cobj == NULL) {
        HSD_PANIC(0x8B, "You must specify CObj first.\n");
    }

    GXSetFog(fog->type, fog->start, fog->end * fog->end_scale,
                HSD_CObjGetNear(cobj), HSD_CObjGetFar(cobj), fog->color);

    fog_adj = (fog != NULL) ? fog->fog_adj : NULL;
    flags = HSD_FogAdjGetFlags(fog_adj);
    if (fog_adj != NULL && (flags & 7) != 0) {

        GXGetViewportv(v);

        if (flags & 1) {
            s32 center = (fog_adj != NULL) ? fog_adj->center : -1;
            range = v[0] + v[2] * (center + 320) / 640.0f;
        } else {
            range = v[0] + v[2] / 2.0f;
        }

        if (flags & 2) {
            width = (fog_adj != NULL) ? fog_adj->width : -1;
        } else {
            width = (s32) v[2];
        }

        if (flags & 4) {
            mtx = (fog_adj != NULL) ? fog_adj->mtx : NULL;
        } else {
            Mtx44 local_mtx;
            struct {
                f32 type;
                f32 v[6];
            } proj;

            mtx = local_mtx;
            memset(mtx, 0, sizeof(Mtx44));
            GXGetProjectionv((f32*) &proj);
            switch ((s32) proj.type) {
            case 0:
                local_mtx[0][0] = proj.v[0];
                local_mtx[0][2] = proj.v[1];
                local_mtx[1][1] = proj.v[2];
                local_mtx[1][2] = proj.v[3];
                local_mtx[2][2] = proj.v[4];
                local_mtx[2][3] = proj.v[5];
                local_mtx[3][2] = -1.0f;
                break;
            default:
                local_mtx[0][0] = proj.v[0];
                local_mtx[0][3] = proj.v[1];
                local_mtx[1][1] = proj.v[2];
                local_mtx[1][3] = proj.v[3];
                local_mtx[2][2] = proj.v[4];
                local_mtx[2][3] = proj.v[5];
                local_mtx[3][3] = 1.0f;
                break;
            }
        }
        GXInitFogAdjTable(&tbl, (u16) width, mtx);
        GXSetFogRangeAdj(1, (u16) range, &tbl);
    } else {
        GXSetFogRangeAdj(0, 0, NULL);
    }
}

static inline HSD_Fog* HSD_FogAlloc(void)
{
    HSD_Fog* fog = hsdNew(&hsdFog.parent.parent);
    HSD_ASSERT(0xD4, fog);
    return fog;
}

HSD_Fog* HSD_FogLoadDesc(HSD_FogDesc* desc)
{
    HSD_Fog* fog = HSD_FogAlloc();
    HSD_ASSERT(0xE1, fog);
    HSD_FogInit(fog, desc);
    if (desc->fogadjdesc != NULL) {
        fog->fog_adj = HSD_FogAdjLoadDesc(desc->fogadjdesc);
    }
    return fog;
}

void HSD_FogInit(HSD_Fog* fog, HSD_FogDesc* desc)
{
    if (fog != NULL) {
        if (desc != NULL) {
            fog->type = desc->type;
            fog->start = desc->start;
            fog->end = desc->end;
            fog->color = desc->color;
        } else {
            f32 v[6];
            GXGetViewportv(v);
            fog->type = 2;
            fog->start = v[4];
            fog->end = v[5];
            fog->color.r = 0xFF;
            fog->color.g = 0xFF;
            fog->color.b = 0xFF;
            fog->color.a = 0xFF;
        }
        fog->end_scale = 1.0f;
    }
}

GXColor HSD_FogGetColor(HSD_Fog* fog)
{
    static GXColor zero = { 0, 0, 0, 0 };
    GXColor c;
    if (fog != NULL) {
        c = fog->color;
    } else {
        c = zero;
    }
    return c;
}

static inline HSD_FogAdj* HSD_FogAdjAlloc(void)
{
    HSD_FogAdj* adj = hsdNew(&hsdFogAdj.parent.parent);
    HSD_ASSERT(0x12D, adj);
    return adj;
}

HSD_FogAdj* HSD_FogAdjLoadDesc(HSD_FogAdjDesc* desc)
{
    HSD_FogAdj* adj = HSD_FogAdjAlloc();
    HSD_ASSERT(0x13D, adj);
    HSD_FogAdjInit(adj, desc);
    return adj;
}

void HSD_FogAdjInit(HSD_FogAdj* adj, HSD_FogAdjDesc* desc)
{
    if (adj != NULL) {
        if (desc != NULL) {
            adj->flags = desc->flags;
            adj->width = desc->width;
            adj->center = desc->center;
            memcpy(adj->mtx, desc->mtx, sizeof(Mtx44));
        } else {
            adj->flags = 0;
            adj->width = 0;
            adj->center = 0;
            memset(adj->mtx, 0, sizeof(Mtx44));
        }
    }
}

u32 HSD_FogAdjGetFlags(HSD_FogAdj* adj)
{
    return adj ? adj->flags : 0;
}

void FogUpdateFunc(HSD_Fog* fog, u32 type, HSD_ObjData* val)
{
    if (fog != NULL) {
        switch (type) {
        case 1:
            fog->start = val->fv;
            break;
        case 2:
            fog->end = val->fv;
            break;
        case 5:
            fog->color.r = (u8) (255.0f *
                (val->fv <= 0.0f ? 0.0f :
                 val->fv >= 1.0f ? 1.0f : val->fv));
            break;
        case 6:
            fog->color.g = (u8) (255.0f *
                (val->fv <= 0.0f ? 0.0f :
                 val->fv >= 1.0f ? 1.0f : val->fv));
            break;
        case 7:
            fog->color.b = (u8) (255.0f *
                (val->fv <= 0.0f ? 0.0f :
                 val->fv >= 1.0f ? 1.0f : val->fv));
            break;
        case 8:
            fog->color.a = (u8) (255.0f *
                (val->fv <= 0.0f ? 0.0f :
                 val->fv >= 1.0f ? 1.0f : val->fv));
            break;
        case 20: {
            s32 v = (s32) val->fv;
            HSD_FogAdj* adj = (fog != NULL) ? fog->fog_adj : NULL;
            if (adj != NULL) {
                if (v <= -0x140) {
                    adj->center = -0x140;
                } else if (v >= 0x140) {
                    adj->center = 0x140;
                } else {
                    adj->center = v;
                }
            }
            break;
        }
        case 21: {
            s32 v = (s32) val->fv;
            HSD_FogAdj* adj = (fog != NULL) ? fog->fog_adj : NULL;
            if (adj != NULL) {
                if (v <= 0) {
                    adj->width = 0;
                } else if (v >= 0x280) {
                    adj->width = 0x280;
                } else {
                    adj->width = v;
                }
            }
            break;
        }
        }
    }
}

static void FogRelease(HSD_Fog* fog)
{
    if (fog->fog_adj != NULL) {
        HSD_FogAdj* adj = fog->fog_adj;
        if (ref_DEC(adj)) {
            if (adj != NULL) {
                HSD_CLASS_METHOD(adj)->release((HSD_Class*) adj);
                HSD_CLASS_METHOD(adj)->destroy((HSD_Class*) adj);
            }
        }
    }
    HSD_AObjRemove(fog->aobj);
    HSD_OBJECT_PARENT_INFO(&hsdFog)->release((HSD_Class*) fog);
}

void FogInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&hsdFog), HSD_CLASS_INFO(&hsdObj), "sysdolphin_base_library", "hsd_fog",
                     sizeof(HSD_FogInfo), sizeof(HSD_Fog));
    HSD_CLASS_INFO(&hsdFog)->release = (void (*)(HSD_Class*)) FogRelease;
    hsdFog.update = (HSD_ObjUpdateFunc) FogUpdateFunc;
}

void FogAdjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&hsdFogAdj), HSD_CLASS_INFO(&hsdObj), "sysdolphin_base_library", "hsd_fogadj",
                     sizeof(HSD_FogAdjInfo), sizeof(HSD_FogAdj));
}
