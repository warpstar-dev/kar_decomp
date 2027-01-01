#include "types.h"
#include "game/dbmap.h"
#include "game/dbmapspline.h"
#include "game/grglobal.h"
#include "game/lbdebug.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/lobj.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/cobj.h"
#include "dolphin/gx/GXVert.h"
#include "game/mpcoll.h"
#include "game/lbvector.h"
#include "dolphin/gx.h"
#include "game/dbcamera.h"
#include "game/dbmapgravity.h"
#include "msl/trig_inline.h"
#include "game/vecinline.h"

DbMap dbMap;

void dbMapInit(void) {
    dbMap.reset_hold_frames = 0;
    dbMapCollInit();
    dbKdtreeInit();
    dbMapSplineInit();
    dbMapGravityInit();
    dbMapDispBBoxInit();
    dbMapRailInit();
    fn_800A98DC();
    dbMapDeadInit();
    dbMapInfoInit();
    dbGroundInit();
}

/* the stage display-flag presets (GrGlobal disp_preset / disp_cycle index them) */
u32 dbMapDispPresetFlags[29] = {
    0x3, 0x40000, 0x100000B, 0x100000F, 0x100000C, 0x1000843, 0x100084C, 0x1000883, 0x100088C, 0x1000103,
    0x1000203, 0x1000403, 0x1001013, 0x100101C, 0x1001018, 0x1002000, 0x100400B, 0x1004008, 0x100102C, 0x1000028,
    0x1008000, 0x1010000, 0x1020003, 0x1080003, 0x108000C, 0x1100003, 0x1100000, 0x1800003, 0x3000003,
};
u32 dbMapDispCycleFlags[7] = { 0x3, 0x200003, 0x200003, 0x400003, 0x400003, 0x3, 0x0 };

static inline void updateStage(s32 port) {
    GrGlobal* gp = grGlobalP;

    if (gp->disp_preset >= 0x1D) {
        gp->disp_preset = 0;
    }
    gp->dbg_disp_flags &= 0xF8600000;
    gp->dbg_disp_flags |= dbMapDispPresetFlags[gp->disp_preset];
    if ((!dbMap.menuShown && (gp->disp_bbox_sel | (gp->disp_bbox_cull | (gp->disp_kdtree | gp->disp_kdcoll))) != 0) ||
        (dbMap.menuShown && (gp->disp_bbox_sel | (gp->disp_bbox_cull | (gp->disp_kdtree | gp->disp_kdcoll))) == 0))
    {
        dbMapToggleMenu();
    }
    dbMapInfoUpdateVisible();
    dbMapCollReset(port);
}

void dbMapInput(s32 port) {
    GrGlobal* gp;

    if ((db_ButtonsDown(port) & 0x400) && ((u32)db_ButtonsPressed(port) & 4)) {
        grGlobalP->disp_preset++;
        updateStage(port);
    }
    if (port == 0) {
        if ((db_ButtonsDown(port) & 0x400) && (db_ButtonsDown(port) & 4)) {
            if (++dbMap.reset_hold_frames == 60) {
                grGlobalP->disp_preset = 0;
                updateStage(port);
                dbMap.reset_hold_frames = 0;
            }
        } else {
            dbMap.reset_hold_frames = 0;
        }
    }
    if ((db_ButtonsDown(port) & 0x400) && ((u32)db_ButtonsPressed(port) & 2)) {
        gp = grGlobalP;
        gp->disp_cycle++;
        if (gp->disp_cycle >= 6) {
            gp->disp_cycle = 0;
        }
        gp->dbg_disp_flags &= 0xFF9FFFFC;
        gp->dbg_disp_flags |= dbMapDispCycleFlags[gp->disp_cycle];
    }
    dbMapModelInput(port);
    dbMapCollInput(port);
    dbMapSplineInput(port);
    dbKdtreeUpdate(port);
    dbMapDispBBoxUpdate(port);
    dbMapGravityInput(port);
    dbMapRailInput(port);
    dbMapDeadInput(port);
    dbMapInfoInput(port);
    dbGroundInput(port);
}

static inline void setupRender(s32 blend, s32 lit) {
    u8 z_update;

    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetBlendMode(blend == 2, 4, 5, 5);
    GXSetAlphaCompare(4, 0, 0, 4, 0);
    if (blend != 2) {
        z_update = 1;
    } else {
        z_update = 0;
    }
    GXSetZMode(1, 3, z_update);
    GXSetZCompLoc(0);
    GXSetNumTexGens(0);
    GXSetTevClampMode(0, 0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetTevOp(0, 4);
    {
        GXColor mat = { 0x80, 0x80, 0x80, 0x80 };
        GXColor amb = mat;

        GXSetChanMatColor(4, mat);
        GXSetChanAmbColor(4, amb);
    }
    if (lit) {
        GXSetChanCtrl(4, 1, 0, 0, HSD_LObjGetLightMaskDiffuse(), 2, 2);
    } else {
        GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
    }
    GXSetNumChans(1);
    GXSetCullMode(2);
}

void dbMapSetupRender(s32 blend) {
    setupRender(blend, 1);
}

void dbMapSetupRenderUnlit(s32 blend) {
    setupRender(blend, 0);
}

/* the args pass straight through (callers: dbmapzone, dbmapgravity, dbMapMpCollDraw, ..) */
void dbMapDrawAxes(s32 kind, Vec3* center, Vec3* dirA, Vec3* dirB) {
    dbDrawAxes(kind, center, dirA, dirB);
}

void dbMapDrawSphere(Vec3* pos, GXColor* color, u32 pass, f32 scale) {
    Mtx tmp;
    Mtx m;
    GXColor c;
    s32 blend = (color->a == 0xFF) ? 0 : 2;

    if (pass == blend) {
        setupRender(blend, 1);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        PSMTXTrans(tmp, pos->x, pos->y, pos->z);
        PSMTXConcat(m, tmp, m);
        PSMTXScale(tmp, scale, scale, scale);
        PSMTXConcat(m, tmp, m);
        GXLoadPosMtxImm(m, 0);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXSetCurrentMtx(0);
        c = *color;
        GXSetChanMatColor(4, c);
        GXDrawSphere1(2);
    }
}

#define GXNormal3f32(x, y, z) \
    do {                        \
        GXWGFifo.f32 = x;       \
        GXWGFifo.f32 = y;       \
        GXWGFifo.f32 = z;       \
    } while (0)

void dbMapDrawTriangle(Vec3* p0, Vec3* p1, Vec3* p2, GXColor* color, u32 pass) {
    Mtx m;
    Vec3 n;
    f32 nx, ny, nz;
    GXColor c;
    s32 blend = (color->a == 0xFF) ? 0 : 2;

    if (pass == blend) {
        setupRender(blend, 1);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(10, 1);
        GXSetVtxAttrFmt(0, 10, 0, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXSetCurrentMtx(0);
        mpCalcTriangleNormal(p0, p1, p2, &n);
        c = *color;
        GXSetChanMatColor(4, c);
        GXBegin(0x90, 0, 3);
        GXPosition3f32(p0->x, p0->y, p0->z);
        nx = n.x;
        GXWGFifo.f32 = nx;
        ny = n.y;
        GXWGFifo.f32 = ny;
        nz = n.z;
        GXWGFifo.f32 = nz;
        GXPosition3f32(p1->x, p1->y, p1->z);
        GXNormal3f32(nx, ny, nz);
        GXPosition3f32(p2->x, p2->y, p2->z);
        GXNormal3f32(nx, ny, nz);
    }
}

#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)

#define W(v) (GXWGFifo.f32 = (v))
#define TRI(c0, s0, c1, s1, z)                                 \
    do {                                                       \
        W(0.0f); W(0.0f); W(0.0f);                             \
        W(0.0f); W(0.0f); W(1.0f);                             \
        W(c1); W(s1); W(z);                                    \
        W(0.0f); W(0.0f); W(1.0f);                             \
        W(c0); W(s0); W(z);                                    \
        W(0.0f); W(0.0f); W(1.0f);                             \
    } while (0)

void dbMapDrawDisc(Vec3* pos, Vec3* dir, GXColor* color, u32 pass, f32 scale) {
    f32 x;
    f32 s0, c0, s1, c1;
    Mtx view;
    GXColor c;
    s32 blend = (color->a == 0xFF) ? 0 : 2;
    s32 i;
    Mtx m;
    f32 a0, a1;
    f32 zero;
    Vec3 axis;
    Vec3 c2;

    if (pass == blend) {
        x = dir->x;
        if (!lbEqZero(x) || !lbEqZero(dir->y)) {
            axis.x = -dir->y;
            axis.y = x;
            axis.z = 0.0f;
            lbvector_NormalizeWithAxisFallback(&axis, &axis);
        } else {
            axis.x = -dir->z;
            axis.z = axis.y = 0.0f;
            lbvector_NormalizeWithAxisFallback(&axis, &axis);
        }
        lbvector_CrossNormalize(&axis, dir, &c2);
        axis.x *= scale;
        axis.y *= scale;
        axis.z *= scale;
        c2.x *= scale;
        c2.y *= scale;
        c2.z *= scale;
        m[0][0] = c2.x;
        m[1][0] = c2.y;
        m[2][0] = c2.z;
        m[0][1] = axis.x;
        m[1][1] = axis.y;
        m[2][1] = axis.z;
        m[0][2] = dir->x;
        m[1][2] = dir->y;
        m[2][2] = dir->z;
        m[0][3] = pos->x;
        m[1][3] = pos->y;
        m[2][3] = pos->z;
        setupRender(blend, 1);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(10, 1);
        GXSetVtxAttrFmt(0, 10, 0, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), view);
        PSMTXConcat(view, m, view);
        GXLoadPosMtxImm(view, 0);
        PSMTXInvXpose(view, view);
        GXLoadNrmMtxImm(view, 0);
        GXSetCurrentMtx(0);
        c = *color;
        GXSetChanMatColor(4, c);
        GXBegin(0x90, 0, 90);
        zero = 0.0f;
        for (i = 0; i < 29; i++) {
            a0 = 0.20943951023931953 * i;
            a1 = 0.20943951023931953 * (i + 1);
            s0 = dbMap_sin(a0);
            c0 = dbMap_cos(a0);
            s1 = dbMap_sin(a1);
            c1 = dbMap_cos(a1);
            TRI(c0, s0, c1, s1, zero);
        }
        s0 = dbMap_sin(6.0737457f);
        c0 = dbMap_cos(6.0737457f);
        s1 = dbMap_sin(0.0f);
        c1 = dbMap_cos(0.0f);
        TRI(c0, s0, c1, s1, zero);
    }
}

f32 dbMap_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

f32 dbMap_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

BOOL dbMapIsColorPass(GXColor* c, u32 pass) {
    BOOL r = FALSE;
    if ((c->a == 0xFF && pass == 0) || (c->a != 0xFF && pass == 2)) {
        r = TRUE;
    }
    return r;
}

void dbRotateLightDir(Vec3* dir, f32 dx, f32 dy) {
    Vec3 a;
    Vec3 b;

    a.x = 0.0f;
    a.y = 0.0f;
    a.z = 0.0f;
    b.x = 0.0f;
    b.y = 1.0f;
    b.z = 0.0f;
    dbCameraOrbit(dir, &a, &b, dx, dy);
    lbvector_NormalizeWithAxisFallback(dir, dir);
}

void dbMapDrawCylinder(Vec3* a, Vec3* b, GXColor* c, u32 pass, f32 f) {
    if (dbMapIsColorPass(c, pass)) {
        dbMapSetupVertexRender(pass, c, 1);
        dbMapGravityDrawCylinder(a, b, f);
    }
}

void dbMapModelInput(s32 port) {
    GrGlobal* gp = grGlobalP;

    if (gp->var_disp_model_input) {
        if ((u32)db_ButtonsPressed(port) & 0x40) {
            gp->disp_model = 1;
            gp->disp_anim = 1;
        } else if ((u32)db_ButtonsPressed(port) & 0x20) {
            gp->disp_model = 1;
            gp->disp_anim = 0;
        } else if ((u32)db_ButtonsPressed(port) & 0x400) {
            gp->disp_model = 0;
            gp->disp_anim = 1;
        } else if ((u32)db_ButtonsPressed(port) & 0x200) {
            gp->disp_model = 0;
            gp->disp_anim = 0;
        }
    }
}
