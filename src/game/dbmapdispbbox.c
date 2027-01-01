/* The ground display's bounding boxes. The data: the box colours (dbMapDispBBoxDrawCull cycles through
 * dbMapDispBBoxColorNum of them, dbMapDispBBoxDrawEntry draws with the first), the debug camera desc dbMapDispBBoxInit loads
 * and the three objects it points to. */
#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/ground.h"
#include "game/lbcamera.h"
#include "game/dbmap.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/dbtext.h"
#include "game/lbairride.h"
#include "game/cmlib.h"
#include "game/gryakuanim.h"
#include "game/lbdebug.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/state.h"
#include "game/grlib.h"
#include "sysdolphin/baselib/pobj.h"
#include "game/grdispbbox.h"

GXColor dbMapDispBBoxColors[6] = {{0xFF, 0x00, 0x00, 0x40}, {0x00, 0xFF, 0x00, 0x40}, {0x00, 0x00, 0xFF, 0x40}, {0xFF, 0xFF, 0x00, 0x40}, {0x00, 0xFF, 0xFF, 0x40}, {0xFF, 0x00, 0xFF, 0x40}};
HSD_WObjDesc dbMapDispBBoxEyeDesc = { NULL, { 0.0F, 40.241424560546875F, 300.2409973144531F }, NULL };
HSD_WObjDesc dbMapDispBBoxInterestDesc = { NULL, { 0.0F, 10.0F, 0.0F }, NULL };
Vec3 dbMapDispBBoxUp = { 0.0F, 1.0F, 0.0F };
HSD_CameraDescPerspective dbMapDispBBoxCObjDesc = {
    NULL, 1, PROJ_PERSPECTIVE, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &dbMapDispBBoxEyeDesc, &dbMapDispBBoxInterestDesc, 0.0F, &dbMapDispBBoxUp,
    0.1F, 32768.0F, 30.0F, 1.2553750276565552F,
};

void* dbMapDispBBoxCObj;

void dbMapDispBBoxInit(void) {
    DbMap* p;
    dbMapDispBBoxCObj = lbcamera_LoadDescUpdateAspect(&dbMapDispBBoxCObjDesc);
    p = &dbMap;
    p->bbox_mode = 0;
    p->bbox_sel = 0;
    p->yakuId = -1;
    p->var_bbox_draw_all = 0;
    p->var_bbox_show_dobjs = 1;
}

/* .sdata 0x805D5B70: the box colour count and the frustum colour, defined ahead of the "0" assert literal */
s32 dbMapDispBBoxColorNum = 6;
GXColor dbMapDispBBoxFrustumColor = { 0x00, 0x00, 0xFF, 0xFF };

/* The yaku GObj id (ground.h's grGetYakuGObj with this file's range assert). A plain static: compiled here, so its
 * three assert texts take their .data slots ahead of dbMapDispBBoxPrintCullStats's formats; auto-inlined into its
 * callers, the copy stripped by mwld. */
static HSD_GObj* getGObj(GrGlobal* gp, s32 id) {
    BOOL ok;
    HSD_GObj* gobj;
    s32 i;
    ok = (id >= 0 && id < grGetYakuNum(gp)) ? TRUE : FALSE;
    if (!ok) {
        __assert("dbmapdispbbox.c", 0x70, "0 <= id && id < grGetYakuNum(gp)");
    }
    i = 0;
    for (gobj = HSD_GObjPLinkHead[8]; gobj != NULL; gobj = gobj->next) {
        if (id == i) {
            return gobj;
        }
        i++;
    }
    __assert("ground.h", 0x96C, "0");
    return NULL;
}

#include "sysdolphin/baselib/dobj.h"

/* gryakuanim.h declares the definition's (GroundYaku*, s32, s32): passing the camera and the buffer as s32 here
 * makes the buffer's address a common subexpression of both calls */

static inline s32 mainNum(GrGlobal* p) { return p->data->root_model->disp->dobj_num; }
static inline s32 otherNum(GroundYaku* q) { return (*q->data->model_data)->dobj_num; }

static inline void cvMain(GrGlobal* p, s32* vis) {
    s32 n;
    HSD_DObj** d;
    s32 i;
    n = p->data->root_model->disp->dobj_num;
    d = p->partsAll.dobjs;
    for (i = 0; i < n; i++) {
        if (!(HSD_DObjGetFlags(*d) & 1)) {
            (*vis)++;
        }
        d++;
    }
}

static inline void cvOther(GroundYaku* q, s32* vis) {
    HSD_DObj** d;
    s32 n;
    s32 i;
    n = (*q->data->model_data)->dobj_num;
    d = q->partsAll.dobjs;
    for (i = 0; i < n; i++) {
        if (!(HSD_DObjGetFlags(*d) & 1)) {
            (*vis)++;
        }
        d++;
    }
}

static inline void countVisible(GrGlobal* p, s32* outVis, s32* outTotal) {
    s32 vis = 0;
    s32 v;
    s32 t;
    HSD_GObj* gobj;
    s32 total;
    JObj_CountVertsTris(p->main->hsd_obj, 1, &v, &t);
    total = t;
    cvMain(p, &vis);
    for (gobj = HSD_GObjPLinkHead[8]; gobj != NULL; gobj = gobj->next) {
        GroundYaku* q = gobj->user_data;
        if (q->data->model_data != NULL) {
            JObj_CountVertsTris(q->gobj->hsd_obj, 1, &v, &t);
            total += t;
            cvOther(q, &vis);
        }
    }
    if (outVis != NULL) {
        *outVis = vis;
    }
    if (outTotal != NULL) {
        *outTotal = total;
    }
}

static inline void cvMain2(GrGlobal* p, s32* vis) {
    s32 n;
    s32 i;
    HSD_DObj** d;
    n = p->data->root_model->disp->dobj_num;
    d = p->partsAll.dobjs;
    for (i = 0; i < n; i++) {
        if (!(HSD_DObjGetFlags(*d) & 1)) {
            (*vis)++;
        }
        d++;
    }
}

static inline void cvOther2(GroundYaku* q, s32* vis) {
    s32 n;
    s32 i;
    HSD_DObj** d;
    n = (*q->data->model_data)->dobj_num;
    d = q->partsAll.dobjs;
    for (i = 0; i < n; i++) {
        if (!(HSD_DObjGetFlags(*d) & 1)) {
            (*vis)++;
        }
        d++;
    }
}

static inline void countVisible2(GrGlobal* p, s32* outVis, s32* outTotal) {
    s32 vis = 0;
    s32 v;
    s32 t;
    HSD_GObj* gobj;
    s32 total;
    JObj_CountVertsTris(p->main->hsd_obj, 1, &v, &t);
    total = t;
    cvMain2(p, &vis);
    for (gobj = HSD_GObjPLinkHead[8]; gobj != NULL; gobj = gobj->next) {
        GroundYaku* q = gobj->user_data;
        if (q->data->model_data != NULL) {
            JObj_CountVertsTris(q->gobj->hsd_obj, 1, &v, &t);
            total += t;
            cvOther2(q, &vis);
        }
    }
    if (outVis != NULL) {
        *outVis = vis;
    }
    if (outTotal != NULL) {
        *outTotal = total;
    }
}

static inline void countAll(GrGlobal* p, s32* outCount, s32* outTotal) {
    s32 v;
    s32 t;
    s32 total;
    s32 count;
    HSD_GObj* gobj;
    JObj_CountVertsTris(p->main->hsd_obj, 0, &v, &t);
    total = t;
    count = mainNum(p);
    for (gobj = HSD_GObjPLinkHead[8]; gobj != NULL; gobj = gobj->next) {
        GroundYaku* q = gobj->user_data;
        if (q->data->model_data != NULL) {
            JObj_CountVertsTris(q->gobj->hsd_obj, 0, &v, &t);
            total += t;
            count += otherNum(q);
        }
    }
    if (outCount != NULL) {
        *outCount = count;
    }
    if (outTotal != NULL) {
        *outTotal = total;
    }
}

static inline void clearMain(GrGlobal* p) {
    s32 i;
    s32 n;
    HSD_DObj** d;
    n = p->data->root_model->disp->dobj_num;
    d = p->partsAll.dobjs;
    for (i = 0; i < n; i++) {
        HSD_DObjClearFlags(*d, 1);
        d++;
    }
}

static inline void clearOthers(void) {
    HSD_GObj* gobj;
    s32 i;
    s32 n;
    HSD_DObj** d;
    for (gobj = HSD_GObjPLinkHead[8]; gobj != NULL; gobj = gobj->next) {
        GroundYaku* q = gobj->user_data;
        GrDataCEnt** o = q->data->model_data;
        if (o != NULL) {
            n = (*o)->dobj_num;
            d = q->partsAll.dobjs;
            for (i = 0; i < n; i++) {
                HSD_DObjClearFlags(*d, 1);
                d++;
            }
        }
    }
}

static inline void clearAll(GrGlobal* p, s32 player) {
    clearMain(p);
    grdispbbox_ApplyCourseVisibility(&p->course_vis, player, p->partsAll.dobjs);
    grdispbbox_ApplyPositionGroupVisibility(&p->pos_group_vis, player, p->partsAll.dobjs);
    clearOthers();
}

static inline void setupCam(s32 player) {
    Vec3 eye;
    Vec3 interest;
    Vec3 up;
    f32 fov;
    f32 aspect;
    HSD_CObj* cobj = dbMapDispBBoxCObj;
    camGetKindEye(player, &eye);
    HSD_CObjSetEyePosition(cobj, &eye);
    camGetKindInterest(player, &interest);
    HSD_CObjSetInterest(cobj, &interest);
    camGetKindUp(player, &up);
    HSD_CObjSetUpVector(cobj, &up);
    camGetKindFov(player, &fov);
    HSD_CObjSetFov(cobj, fov);
    camGetAspect(player, &aspect);
    HSD_CObjSetAspect(cobj, aspect);
    HSD_CObjSetFlags(cobj, 0x40000000);
    HSD_CObjSetupViewingMtx(cobj);
}

static inline void cullAll(GrGlobal* p, s32 player) {
    GrDispBBoxCameraState buf;
    void* cobj;
    HSD_GObj* gobj;
    grdispbbox_CaptureCameraState(dbMapDispBBoxCObj, &buf);
    cobj = dbMapDispBBoxCObj;
    grdispbbox_UpdateVisiblePartsForCamera(p, cobj, player, &buf);
    for (gobj = HSD_GObjPLinkHead[8]; gobj != NULL; gobj = gobj->next) {
        GroundYaku* q = gobj->user_data;
        if (q->data->model_data != NULL) {
            gryakuanim_UpdateVisibleModelParts(q, cobj, &buf);
        }
    }
}

void dbMapDispBBoxPrintCullStats(HSD_GObj* gobj, s32 player) {
    GrGlobal* p;
    s32 vis1;
    s32 vis2;
    s32 cnt;
    s32 tot1;
    s32 tot3;
    s32 tot2;
    Vec3 eye;
    Vec3 interest;
    Vec3 up;
    f32 fov;
    f32 aspect;
    DbgWin* menu;

    if (dbMap.menuShown) {
        p = gobj->user_data;
        setupCam(player);
        cullAll(p, player);
        countVisible(p, &vis1, &tot1);
        countAll(p, &cnt, &tot2);
        clearAll(p, player);
        countVisible2(p, &vis2, &tot3);
        menu = dbMap.menu;
        dbEraseAllText(menu);
        dbSetCursor(menu, 0, 0);
        dbPutString(menu, "dobj %d / %d / %d\n", vis1, vis2, cnt);
        dbPutString(menu, "tri %d / %d / %d\n", tot1, tot3, tot2);
        HSD_CObjGetEyePosition(dbMapDispBBoxCObj, &eye);
        HSD_CObjGetInterest(dbMapDispBBoxCObj, &interest);
        HSD_CObjGetUpVector(dbMapDispBBoxCObj, &up);
        fov = HSD_CObjGetFov(dbMapDispBBoxCObj);
        aspect = HSD_CObjGetAspect(dbMapDispBBoxCObj);
        dbPutString(menu, "eyepos %f %f %f\n", eye.x, eye.y, eye.z);
        dbPutString(menu, "interest %f %f %f\n", interest.x, interest.y, interest.z);
        dbPutString(menu, "up %f %f %f\n", up.x, up.y, up.z);
        dbPutString(menu, "fov = %f: aspect = %f", fov, aspect);
    }
}

static inline void countTotal(GrGlobal* p, s32* out)
{
    s32 v;
    s32 t;
    s32 sum;
    HSD_GObj* gobj;
    GroundYaku* ud;

    JObj_CountVertsTris(p->main->hsd_obj, 0, &v, &t);
    sum = t;
    for (gobj = HSD_GObjPLinkHead[8]; gobj != NULL; gobj = gobj->next) {
        ud = gobj->user_data;
        if (ud->data->model_data != NULL) {
            JObj_CountVertsTris(ud->gobj->hsd_obj, 0, &v, &t);
            sum += t;
        }
    }
    if (out != NULL) {
        *out = sum;
    }
}

static inline s32 getYakuId(void) { return dbMap.yakuId; }

void dbMapDispBBoxPrintSelected(HSD_GObj* pg0) {
    s32 total;
    GrDispBBoxData* g;
    s32 mode;
    GroundYaku* ud;
    HSD_DObj** dobjs;
    s32 i;
    s32 idx;
    GrGlobal* p;
    s32 sel;
    s32 count;
    GrGlobal* gg;
    GrDispBBoxData** pg;
    s32 n;

    p = pg0->user_data;
    if (dbMap.menuShown) {
        idx = getYakuId();
        gg = grGlobalP;
        if (idx == -1) {
            dobjs = gg->partsAll.dobjs;
            pg = &gg->dispBBox.data;
        } else {
            ud = getGObj(gg, idx)->user_data;
            pg = &ud->dispBBox.data;
            if (ud->data->model_data != NULL) {
                dobjs = ud->partsAll.dobjs;
            } else {
                dobjs = NULL;
            }
        }
        g = *pg;
        count = 0;
        mode = dbMap.bbox_mode;
        sel = dbMap.bbox_sel;
        if (g == NULL) {
            return;
        }
        switch (mode) {
        case 0:
            if (g->groupNum != 0) {
                GrDispBBoxGroup* gr = &g->groups[sel];
                for (i = 0; i < gr->dobjNum; i++) {
                    PObj_CountVertsTris(dobjs[gr->dobjs[i]]->pobj, 0, 0, &n);
                    count += n;
                }
            }
            break;
        case 1:
            if (g->partNum != 0) {
                GrDispBBoxPart* gr = &g->parts[sel];
                for (i = 0; i < gr->dobjNum; i++) {
                    PObj_CountVertsTris(dobjs[gr->dobjs[i]]->pobj, 0, 0, &n);
                    count += n;
                }
            }
            break;
        case 2:
            if (g->boxNum != 0) {
                PObj_CountVertsTris(dobjs[sel]->pobj, 0, 0, &n);
                count = n;
            }
            break;
        }
        countTotal(p, &total);
        {
        DbgWin* menu = dbMap.menu;
        dbEraseAllText(menu);
        dbSetCursor(menu, 0, 0);
        dbPutString(menu, "id = %d\n", sel);
        dbPutString(menu, "%d / %d\n", count, total);
        }
    }
}

static inline s32 getCount(GrDispBBoxData* g, s32 mode) {
    if (g == NULL) {
        return 0;
    }
    switch (mode) {
    case 0:
        return g->groupNum;
    case 1:
        return g->partNum;
    case 2:
        return g->boxNum;
    default:
        __assert("dbmapdispbbox.c", 0xBD, "0");
        return 0;
    }
}

void dbMapDispBBoxUpdate(s32 port) {
    GrGlobal* gg = grGlobalP;

    if (gg->disp_bbox_cull) {
        if (db_ButtonsPressed(port) & 0x400) {
            dbMapToggleMenu();
        }
        if (db_ButtonsPressed(port) & 0x200) {
            dbMap.var_bbox_draw_all ^= 1;
        }
        if (port == 0) {
            dbMapDispBBoxPrintCullStats(gg->main, port);
        }
    }
    if (gg->disp_bbox_sel) {
        if (db_ButtonsPressed(port) & 0x400) {
            dbMap.var_bbox_show_dobjs ^= 1;
        }
        if (db_ButtonsPressed(port) & 0x200) {
            s32 n; DbMap* lb = &dbMap; n = lb->yakuId; n++; if (n >= grGlobalP->yaku_num) { n = -1; } lb->yakuId = n;
        }
        if (db_ButtonsPressed(port) & 0x40) {
            if (++dbMap.bbox_mode >= 3) {
                dbMap.bbox_mode = 0;
            }
            dbMap.bbox_sel = 0;
        }
        if (db_ButtonsPressed(port) & 0x20) {
            GrDispBBoxData** pg;
            DbMap* lb;
            s32 idx = dbMap.yakuId;
            GrGlobal* g2 = grGlobalP;
            if (idx == -1) {
                pg = &g2->dispBBox.data;
            } else {
                pg = &((GroundYaku*)getGObj(g2, idx)->user_data)->dispBBox.data;
            }
            lb = &dbMap;
            lb->bbox_sel++;
            if (lb->bbox_sel >= getCount(*pg, lb->bbox_mode)) {
                lb->bbox_sel = 0;
            }
        }
        dbMapDispBBoxPrintSelected(gg->main);
    }
}

#include "dolphin/gx/GXVert.h"

static inline void drawFace(Vec3* eye, Vec3* a, Vec3* b, Vec3* n)
{
    GXPosition3f32(eye->x, eye->y, eye->z);
    GXNormal3f32(n->x, n->y, n->z);
    GXPosition3f32(a->x, a->y, a->z);
    GXNormal3f32(n->x, n->y, n->z);
    GXPosition3f32(b->x, b->y, b->z);
    GXNormal3f32(n->x, n->y, n->z);
}
static inline void farCorners(LbFrustum* f, Vec3* p)
{
    f32 ez;
    f32 ey;
    f32 ex;
    f32 len;
    s32 i;
    p[0].x = f->rel[0].x * (len = 5000.0f) + (ex = f->eye.x);
    p[0].y = f->rel[0].y * len + (ey = f->eye.y);
    p[0].z = f->rel[0].z * len + (ez = f->eye.z);
    for (i = 1; i < 4; i++) {
        Vec3* q = &p[i];
        q->x = f->rel[i].x * len + ex;
        q->y = f->rel[i].y * len + ey;
        q->z = f->rel[i].z * len + ez;
    }
}
void dbMapDispBBoxDrawFrustum(HSD_CObj* cobj, u32 pass)
{
    LbFrustum f;
    Mtx m;
    Vec3 p[4];
    GXColor c;

    if (pass != 0) {
        return;
    }
    lbcamera_GetFrustum(cobj, &f);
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
    dbMapSetupRender(0);
    c = dbMapDispBBoxFrustumColor;
    GXSetChanMatColor(4, c);
    farCorners(&f, p);
    GXBegin(0x90, 0, 12);
    drawFace(&f.eye, &p[0], &p[1], &f.planes[0].n);
    drawFace(&f.eye, &p[1], &p[2], &f.planes[1].n);
    drawFace(&f.eye, &p[2], &p[3], &f.planes[2].n);
    drawFace(&f.eye, &p[3], &p[0], &f.planes[3].n);
}

#include "game/grcoll.h"

static inline void drawInfo(GrDispBBox* info, u32 mode) {
    GrDispBBoxData* d = info->data;
    s32 i;

    if (mode == 2 && d != NULL) {
        for (i = 0; i < d->groupNum; i++) {
            GrDispBBoxGroup* a = &d->groups[i];
            dbMapSetupBoxRender(&dbMapDispBBoxColors[i % dbMapDispBBoxColorNum]);
            dbMapDrawBox(&a->min.x, &a->max.x);
        }
        for (i = 0; i < d->partNum; i++) {
            GrDispBBoxPartRec* t = &info->parts[i];
            dbMapSetupBoxRender(&dbMapDispBBoxColors[i % dbMapDispBBoxColorNum]);
            dbMapDrawBox(&t->min.x, &t->max.x);
        }
    }
}

static inline void setupCam2(s32 cam) {
    Vec3 eye;
    Vec3 interest;
    Vec3 up;
    f32 fov;
    f32 aspect;
    HSD_CObj* cobj;

    cobj = dbMapDispBBoxCObj;
    camGetKindEye(cam, &eye);
    HSD_CObjSetEyePosition(cobj, &eye);
    camGetKindInterest(cam, &interest);
    HSD_CObjSetInterest(cobj, &interest);
    camGetKindUp(cam, &up);
    HSD_CObjSetUpVector(cobj, &up);
    camGetKindFov(cam, &fov);
    HSD_CObjSetFov(cobj, fov);
    camGetAspect(cam, &aspect);
    HSD_CObjSetAspect(cobj, aspect);
    HSD_CObjSetFlags(cobj, 0x40000000);
    HSD_CObjSetupViewingMtx(cobj);
}

static inline void renderPass(HSD_GObj* gobj, s32 cam, GrDispBBoxCameraState* buf, u32 mode) {
    HSD_GObj* o;
    grDrawAnimModel(gobj, mode);
    grDrawRootModel(gobj, dbMapDispBBoxCObj, cam, buf, mode);
    for (o = HSD_GObjPLinkHead[8]; o != NULL; o = o->next) {
        fn_gryakuanim_RenderForDebugBbox(o, dbMapDispBBoxCObj, buf, mode);
    }
}

void dbMapDispBBoxDrawCull(HSD_GObj* gobj, u32 mode) {
    GrDispBBoxCameraState buf;
    GrGlobal* gr;
    s32 cam;
    HSD_GObj* o;

    gr = gobj->user_data;
    cam = camGetCObjPlayer(HSD_CObjGetCurrent());
    setupCam2(cam);
    HSD_StateInvalidate(-1);
    HSD_StateInitTev();
    HSD_ClearVtxDesc();
    if (mode == 0) {
        grdispbbox_CaptureCameraState(dbMapDispBBoxCObj, &buf);
    }
    if (mode != 1) {
        renderPass(gobj, cam, &buf, mode);
    }
    if (mode == 0) {
        grDrawAnimModel(gobj, 1);
        grDrawRootModel(gobj, dbMapDispBBoxCObj, cam, &buf, 1);
        for (o = HSD_GObjPLinkHead[8]; o != NULL; o = o->next) {
            fn_gryakuanim_RenderForDebugBbox(o, dbMapDispBBoxCObj, &buf, 1);
        }
    }
    if (dbMap.var_bbox_draw_all) {
        grDisableFog();
        drawInfo(&gr->dispBBox, mode);
        for (o = HSD_GObjPLinkHead[8]; o != NULL; o = o->next) {
            GroundYaku* p = o->user_data;
            if (p->data->model_data != NULL) {
                drawInfo(&p->dispBBox, mode);
            }
        }
        dbMapDispBBoxDrawFrustum(dbMapDispBBoxCObj, mode);
    }
}

#include "sysdolphin/baselib/jobj.h"

typedef struct HSD_DObj HSD_DObj;

void dbMapDispBBoxDrawEntry(GrDispBBox* info, s32 jobj, HSD_DObj** dobjs, s32 n, s32 type, s32 idx, u32 pass) {
    s32 i;
    GrDispBBoxData* d;
    f32* v0;
    f32* v1;
    void* v2;
    f32 scale;

    d = info->data;
    if (d != NULL) {
        if (dbMap.var_bbox_show_dobjs) {
            for (i = 0; i < n; i++) {
                HSD_DObjClearFlags(dobjs[i], 1);
            }
        } else {
            for (i = 0; i < n; i++) {
                HSD_DObjSetFlags(dobjs[i], 1);
            }
        }
        v2 = NULL;
        v1 = NULL;
        v0 = NULL;
        switch (type) {
        case 0:
            if (d->groupNum != 0) {
                GrDispBBoxGroup* a = &d->groups[idx];
                v0 = &a->min.x;
                v1 = &a->max.x;
                for (i = 0; i < a->dobjNum; i++) {
                    HSD_DObjClearFlags(dobjs[a->dobjs[i]], 1);
                }
            }
            break;
        case 1:
            if (d->partNum != 0) {
                GrDispBBoxPart* b;
                GrDispBBoxPartRec* t;
                HSD_CObjGetCurrent();
                b = &d->parts[idx];
                t = &info->parts[idx];
                grdispbbox_UpdateJobjBoundsRecord(t, b);
                scale = t->radius;
                v0 = &t->min.x;
                v1 = &t->max.x;
                v2 = &t->center;
                for (i = 0; i < b->dobjNum; i++) {
                    HSD_DObjClearFlags(dobjs[b->dobjs[i]], 1);
                }
            }
            break;
        case 2:
            if (d->boxNum != 0) {
                GrDispBBoxBoxRec* t;
                HSD_CObjGetCurrent();
                t = &info->boxes[idx];
                scale = t->radius;
                v2 = t;
                HSD_DObjClearFlags(dobjs[idx], 1);
            }
            break;
        }
        HSD_StateInvalidate(-1);
        HSD_StateInitTev();
        HSD_ClearVtxDesc();
        HSD_JObjDispAll((HSD_JObj*)jobj, 0, HSD_GObj_GetRenderMask(pass), 0);
        if (pass == 2) {
            if (v0 != NULL) {
                dbMapSetupBoxRender((GXColor*) dbMapDispBBoxColors);
                dbMapDrawBox(v0, v1);
            }
            if (v2 != NULL) {
                dbMapDrawSphere(v2, (GXColor*) dbMapDispBBoxColors, pass, scale);
            }
        }
    }
}

#pragma push
#pragma optimization_level 2
void dbMapDispBBoxDrawSelected(HSD_GObj* unused, u32 mode)
{
    s32 idx = dbMap.yakuId;
    GrGlobal* g = grGlobalP;
    GrDispBBox* sub;
    s32 a;
    s32 b;
    s32 c;

    if (idx == -1) {
        sub = &g->dispBBox;
        a = (s32)g->main->hsd_obj;
        b = (s32)g->partsAll.dobjs;
        c = g->data->root_model->disp->dobj_num;
    } else {
        BOOL ok;
        GroundYaku* p;
        ok = FALSE;
        if (0 <= idx && idx < grGetYakuNum(g)) {
            ok = TRUE;
        }
        if (!ok) {
            __assert("dbmapdispbbox.c", 0x70, "0 <= id && id < grGetYakuNum(gp)");
        }
        p = grGetYakuGObj(idx)->user_data;
        sub = &p->dispBBox;
        {
            GrDataCEnt** cb = p->data->model_data;
            if (cb != NULL) {
                a = (s32)p->gobj->hsd_obj;
                b = (s32)p->partsAll.dobjs;
                c = (*cb)->dobj_num;
            } else {
                c = b = a = 0;
            }
        }
    }
    dbMapDispBBoxDrawEntry(sub, a, (HSD_DObj**)b, c, dbMap.bbox_mode, dbMap.bbox_sel, mode);
}
#pragma pop

