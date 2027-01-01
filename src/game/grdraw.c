#include "types.h"
#include "msl/math.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/fog.h"
#include "sysdolphin/baselib/pobj.h"
#include "game/grglobal.h"
#include "game/grcoll.h"
#include "game/grlib.h"
#include "game/grfog.h"
#include "game/dbmapspline.h"
#include "game/dbmap.h"
#include "game/dbmapgravity.h"
#include "game/cmlib.h"
#include "game/dbtext.h"
#include "game/gryakuanim.h"

void grDrawRootModel(HSD_GObj* gobj, HSD_CObj* cobj, s32 player, GrDispBBoxCameraState* view, u32 pass)
{
    GrGlobal* d = gobj->user_data;
    if (d->data->root_model != NULL) {
        if (pass == 0) {
            if (d->dispbbox_dirty) {
                grdispbbox_UpdateJobjBoundsRecords(d);
            }
            grdispbbox_UpdateVisiblePartsForCamera(d, cobj, player, view);
        }
        {
            HSD_JObj* obj = gobj->hsd_obj;
            HSD_JObjDispAll(obj, 0, HSD_GObj_GetRenderMask(pass), 0);
        }
    }
}

extern Mtx HSD_IdentityMtx;

void grDrawTintQuad(HSD_CObj* cobj, GXColor* color)
{
    f32 nw;
    f32 w;
    f32 h;
    f32 nh;
    f32 z;
    f32 nz;
    f32 t;

    if (color->a == 0) {
        return;
    }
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
    GXLoadPosMtxImm(HSD_IdentityMtx, 0);
    GXSetCurrentMtx(0);
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(0xB, 1);
    GXSetZMode(0, 1, 0);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetBlendMode(1, 4, 5, 0xF);
    HSD_FogSet(NULL);
    GXBegin(0x80, 0, 4);
    GXPosition3f32(nw, h, nz);
    GXColor4u8(color->r, color->g, color->b, color->a);
    GXPosition3f32(w, h, nz);
    GXColor4u8(color->r, color->g, color->b, color->a);
    GXPosition3f32(w, nh, nz);
    GXColor4u8(color->r, color->g, color->b, color->a);
    GXPosition3f32(nw, nh, nz);
    GXColor4u8(color->r, color->g, color->b, color->a);
    HSD_StateInvalidate(-1);
}

void grDrawAnimModel(HSD_GObj* gobj, u32 pass)
{
    GXColor buf;
    GrGlobal* d = gobj->user_data;
    if (d->anim_jobj != NULL) {
        if (fn_grIsAnimModelFogOn() == 0) {
            grDisableFog();
        }
        HSD_JObjDispAll(d->anim_jobj, 0, HSD_GObj_GetRenderMask(pass), 0);
        if (pass == 0) {
            grfog_GetSkyColor(d, &buf);
            grDrawTintQuad(HSD_CObjGetCurrent(), &buf);
        }
        if (fn_grIsAnimModelFogOn() == 0) {
            grEnableFog();
        }
    }
}

static inline void drawModel(HSD_GObj* gobj, HSD_CObj* cobj, s32 player, GrDispBBoxCameraState* view, u32 pass, void** objp)
{
    GrGlobal* d = gobj->user_data;
    if (d->data->root_model != NULL) {
        if (pass == 0) {
            if (d->dispbbox_dirty) {
                grdispbbox_UpdateJobjBoundsRecords(d);
            }
            grdispbbox_UpdateVisiblePartsForCamera(d, cobj, player, view);
        }
        *objp = gobj->hsd_obj;
        HSD_JObjDispAll(*objp, 0, HSD_GObj_GetRenderMask(pass), 0);
    }
}

static inline void drawSM(HSD_GObj* gobj, GrGlobal* d, GrDispBBoxCameraState* m, u32 pass, void** objp)
{
    if (!d->var_anim_hidden && d->disp_anim) {
        grDrawAnimModel(gobj, pass);
    }
    if (d->disp_model) {
        drawModel(gobj, HSD_CObjGetCurrent(), camGetCObjPlayer(HSD_CObjGetCurrent()), m, pass, objp);
    }
}
static inline void drawAll(HSD_GObj* gobj, GrGlobal* d, GrDispBBoxCameraState* m, u32 pass, void** objp)
{
    HSD_GObj* o;
    if (!d->var_anim_hidden && d->disp_anim) {
        grDrawAnimModel(gobj, pass);
    }
    if (d->disp_model) {
        drawModel(gobj, HSD_CObjGetCurrent(), camGetCObjPlayer(HSD_CObjGetCurrent()), m, pass, objp);
    }
    for (o = HSD_GObjPLinkHead[8]; o != NULL; o = o->next) {
        grYakuGX(o, HSD_CObjGetCurrent(), m, pass);
    }
}

void grGX(HSD_GObj* gobj, u32 pass)
{
    GrDispBBoxCameraState m;
    GrGlobal* d0;
    GrGlobal* d;
    s32 drew;
    HSD_GObj* o;
    void* obj;

    d0 = gobj->user_data;
    drew = 0;
    if (pass == 0) {
        grdispbbox_CaptureCameraState(HSD_CObjGetCurrent(), &m);
    }
    d = gobj->user_data;
    if (pass != 1) {
        drawAll(gobj, d, &m, pass, &obj);
    }
    if (pass == 0) {
        drawSM(gobj, d, &m, 1, &obj);
        for (o = HSD_GObjPLinkHead[8]; o != NULL; o = o->next) {
            grYakuGX(o, HSD_CObjGetCurrent(), &m, 1);
        }
    }
    if (d0->disp_coll) {
        grDisableFog();
        dbMapCollDraw(gobj, pass);
        drew = 1;
    }
    if (d0->var_disp_mpcoll) {
        grDisableFog();
        dbMapMpCollDrawAll(d0->dbg_disp_flags, pass);
        drew = 1;
    }
    if (d0->disp_coll_bbox) {
        grDisableFog();
        dbMapCollBBoxDraw(gobj, pass);
        drew = 1;
    }
    if (d0->disp_spline_all) {
        grDisableFog();
        dbMapSplineDrawAll(gobj, pass);
        drew = 1;
    }
    if (d0->disp_spline) {
        grDisableFog();
        dbMapSplineDrawSelected(gobj, pass);
        drew = 1;
    }
    if (d0->disp_range) {
        grDisableFog();
        dbMapSplineDrawRanges(gobj, pass);
        drew = 1;
    }
    if (d0->disp_range_ct) {
        grDisableFog();
        dbMapSplineDrawCtPoint(gobj, pass);
        drew = 1;
    }
    if (d0->disp_range_group) {
        grDisableFog();
        dbMapSplineDrawRangeGroup(gobj, pass);
        drew = 1;
    }
    if (d0->disp_pos) {
        grDisableFog();
        dbMapPositionDrawAll(gobj, pass);
        drew = 1;
    }
    if (d0->disp_zone) {
        grDisableFog();
        dbMapZoneDrawAll(gobj, pass);
        dbMapRoughDrawAll(gobj, pass);
        drew = 1;
    }
    if (d0->disp_kdtree) {
        grDisableFog();
        dbKdtreeDraw(gobj, pass);
        drew = 1;
    }
    if (d0->disp_kdcoll) {
        grDisableFog();
        dbKdtreeDrawQueries(gobj, pass);
        drew = 1;
    }
    if (d0->disp_bbox_cull) {
        dbMapDispBBoxDrawCull(gobj, pass);
        drew = 1;
    }
    if (d0->disp_bbox_sel) {
        grDisableFog();
        dbMapDispBBoxDrawSelected(gobj, pass);
        drew = 1;
    }
    if (d0->disp_gravity) {
        dbMapGravityDraw(gobj, pass);
        drew = 1;
    }
    if (d0->disp_rail_all) {
        grDisableFog();
        dbMapRailDrawAll(gobj, pass);
        drew = 1;
    }
    if (d0->disp_rail) {
        grDisableFog();
        dbMapRailDrawSelected(gobj, pass);
        drew = 1;
    }
    if (d0->disp_dead) {
        dbMapDeadDraw(gobj, pass);
        drew = 1;
    }
    if (d0->disp_area_light) {
        dbMapAreaLightDraw(gobj, pass);
        drew = 1;
    }
    if (d0->disp_range_route) {
        dbGroundRangeRouteDraw(gobj, pass);
        drew = 1;
    }
    if (drew != 0) {
        HSD_StateInvalidate(-1);
        HSD_StateInitTev();
        HSD_ClearVtxDesc();
        grEnableFog();
    }
    d0->dispbbox_dirty = 0;
}
