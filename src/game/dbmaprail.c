#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/dbmap.h"
#include "game/lbdebug.h"
#include "game/grglobal.h"
#include "game/grrail.h"
#include "game/grcommon.h"
#include "game/dbmapspline.h"

void dbMapRailInit(void)
{
    DbMap* p = &dbMap;
    p->rail_draw_mode = 0;
    p->rail_sel = 0;
}

static inline s32 getCount(GrGlobal* obj)
{
    s32 r;
    GrRailData* t = obj->rail_all.data;
    if (t != NULL) {
        r = t->num;
    } else {
        r = 0;
    }
    return r;
}

static inline void wrap(s32* v, s32 num)
{
    if (*v >= num) {
        *v = 0;
    }
}

static inline void inc(GrGlobal* g)
{
    DbMap* p = &dbMap;
    p->rail_sel += 1;
    wrap(&p->rail_sel, getCount(g));
}

void dbMapRailInput(s32 port)
{
    GrGlobal* g = grGlobalP;

    if (g->disp_rail_all) {
        if (db_ButtonsPressed(port) & 0x40) {
            DbMap* p = &dbMap;
            if (++p->rail_draw_mode >= 4) {
                p->rail_draw_mode = 0;
            }
        }
    }
    if (g->disp_rail) {
        if (db_ButtonsPressed(port) & 0x40) {
            DbMap* p = &dbMap;
            if (++p->rail_draw_mode >= 4) {
                p->rail_draw_mode = 0;
            }
            dbMap.rail_sel = 0;
        }
        if (db_ButtonsPressed(port) & 0x20) {
            inc(g);
        }
    }
}

static inline void draw(GrRailAll* s, s32 i, s32 j)
{
    Vec3 a;
    Vec3 b;
    f32 scale = grRailGetCollSegment(s, i, j, &a, &b);

    dbDrawCapsule(a, b, &var_dbMapRailColor.color, &var_dbMapRailColor.amb, scale);
}

/* dbmap draw callback (dbkdtree.c table dbKdtreeDrawObjFuncs): rail segment pair `id` of the stage's k-d tree objects */
void dbKdtreeDrawRailSeg(HSD_GObj* gobj, s32 id, u32 pass)
{
    GrGlobal* gp = gobj->user_data;
    GrRailAll* s = &gp->rail_all;
    GrRailPair* e = s->pairs;
    u16 a = e[id].i;
    u16 b = e[id].j;

    if (pass == 0) {
        draw(s, a, b);
    }
}

/* dbmaprail draw file: dbMapRailDrawSpline .. dbMapRailDrawSelected. Its .data starts with the draw table that
 * dbMapRailDrawAll / dbMapRailDrawSelected index by dbMap.rail_draw_mode (the four draw functions defined here), then
 * the grcommon.h rail getter assert texts their inlines create, which the target reads off the table's address. */
typedef void (*Func)(void*, s32, s32);
void dbMapRailDrawSpline(GrGlobal* gp, s32 rail_id, u32 pass);
void dbMapRailDrawKeys(GrGlobal* gp, s32 rail_id, s32 pass);
void dbMapRailDrawDashKeys(GrGlobal* gp, s32 rail_id, s32 pass);
void dbMapRailDrawMaterialKeys(GrGlobal* gp, s32 rail_id, s32 pass);
Func dbMapRailDrawFuncs[4] = {(Func)dbMapRailDrawSpline, (Func)dbMapRailDrawKeys, (Func)dbMapRailDrawDashKeys, (Func)dbMapRailDrawMaterialKeys};

void dbMapRailDrawSpline(GrGlobal* gp, s32 rail_id, u32 pass)
{
    GrRailAll* s = &gp->rail_all;
    GrRailItem* e;
    s32 i;

    e = fn_grGetRailItem(s, rail_id);
    if (gp->data->spline_data->rail != NULL) {
        dbMapSplineDraw(gp, 9, e->coll_spline, pass);
        dbMapSplineDraw(gp, 9, e->var_path_spline, pass);
    }
    for (i = 0; i < grGetRailSplineNumCV(s, rail_id); i++) {
        if (pass == 0) {
            draw(s, rail_id, i);
        }
    }
}

LbDbgDrawColor var_dbMapRailColor = { { 0, 0, 128, 255 }, { 0, 0, 64, 255 } };

GXColor var_dbMapRailKeyColors[2] = {
    { 0, 255, 0, 255 },
    { 0, 0, 255, 255 },
};
GXColor var_dbMapDashKeyNoneColor = { 80, 80, 0, 255 };
GXColor var_dbMapDashKeyColors[1] = {
    { 255, 0, 0, 128 },
};

static inline HSD_Spline* getRailSpline(GrData1C* spline_data, s32 no)
{
    return spline_data->rail->data[no];
}

void dbMapRailDrawKeys(GrGlobal* gp, s32 rail_id, s32 pass)
{
    GrData1C* spline_data;
    HSD_Spline* id;
    s32 n;
    GrRailDesc* path;
    s32 r;
    s32 i;
    GrRailItem* e;
    s32 flip;

    e = fn_grGetRailItem(&gp->rail_all, rail_id);
    path = e->desc;
    spline_data = fn_grGetRailPathSplineData();
    id = getRailSpline(spline_data, fn_grGetRailItem(&gp->rail_all, rail_id)->var_path_spline);
    r = dbMapSplineGetBuffId(gp, 9, e->var_path_spline);
    flip = 0;
    dbMapSetupLineRender();
    for (i = 0; i < (n = path->keyNum - 1); i++) {
        s32 j = i + 1;
        dbMapSplineDrawSpline(id, &var_dbMapRailKeyColors[flip], r, pass, path->data[i].param, path->data[j].param);
        flip ^= 1;
    }
    dbMapSplineDrawSpline(id, &var_dbMapRailKeyColors[flip], r, pass, path->data[n].param, 1.0f);
}

void dbMapRailDrawDashKeys(GrGlobal* gp, s32 rail_id, s32 pass)
{
    GrData1C* spline_data;
    HSD_Spline* id;
    s32 n;
    GrRailDesc* path;
    s32 r;
    s32 i;
    GrRailItem* e;

    e = fn_grGetRailItem(&gp->rail_all, rail_id);
    path = e->desc;
    spline_data = fn_grGetRailPathSplineData();
    id = getRailSpline(spline_data, fn_grGetRailItem(&gp->rail_all, rail_id)->var_path_spline);
    r = dbMapSplineGetBuffId(gp, 9, e->var_path_spline);
    dbMapSetupLineRender();
    for (i = 0; i < (n = path->idKeyNum - 1); i++) {
        GrRailIdKey* pts = path->dash_data;
        s32 j = i + 1;
        GrRailIdKey* pt = &pts[i];
        GrRailIdKey* nx = &pts[j];
        if (pt->id == -1) {
            dbMapSplineDrawSpline(id, &var_dbMapDashKeyNoneColor, r, pass, pt->param, nx->param);
        } else {
            dbMapSplineDrawSpline(id, &var_dbMapDashKeyColors[pt->id], r, pass, pt->param, nx->param);
        }
    }
    {
        GrRailIdKey* pt = &path->dash_data[n];
        if (pt->id == -1) {
            dbMapSplineDrawSpline(id, &var_dbMapDashKeyNoneColor, r, pass, pt->param, 1.0f);
        } else {
            dbMapSplineDrawSpline(id, &var_dbMapDashKeyColors[pt->id], r, pass, pt->param, 1.0f);
        }
    }
}

extern GXColor var_dbMapCollMaterialColors[];

void dbMapRailDrawMaterialKeys(GrGlobal* gp, s32 rail_id, s32 pass)
{
    GrData1C* spline_data;
    HSD_Spline* id;
    s32 n;
    GrRailDesc* path;
    s32 r;
    s32 i;
    GrRailItem* e;

    e = fn_grGetRailItem(&gp->rail_all, rail_id);
    path = e->desc;
    spline_data = fn_grGetRailPathSplineData();
    id = getRailSpline(spline_data, fn_grGetRailItem(&gp->rail_all, rail_id)->var_path_spline);
    r = dbMapSplineGetBuffId(gp, 9, e->var_path_spline);
    dbMapSetupLineRender();
    for (i = 0; i < (n = path->idKeyNum2 - 1); i++) {
        GrRailIdKey* pts = path->idKeys2;
        s32 j = i + 1;
        GrRailIdKey* pt = &pts[i];
        GrRailIdKey* nx = &pts[j];
        dbMapSplineDrawSpline(id, &var_dbMapCollMaterialColors[pt->id], r, pass, pt->param, nx->param);
    }
    {
        GrRailIdKey* pt = &path->idKeys2[n];
        dbMapSplineDrawSpline(id, &var_dbMapCollMaterialColors[pt->id], r, pass, pt->param, 1.0f);
    }
}

static inline s32 railNum(GrGlobal* gp)
{
    GrRailData* t = gp->rail_all.data;
    if (t != NULL) {
        return t->num;
    }
    return 0;
}

void dbMapRailDrawAll(HSD_GObj* gobj, s32 pass)
{
    GrGlobal* obj = gobj->user_data;
    s32 i;

    for (i = 0; i < railNum(obj); i++) {
        dbMapRailDrawFuncs[dbMap.rail_draw_mode](obj, i, pass);
    }
}

void dbMapRailDrawSelected(HSD_GObj* gobj, s32 pass)
{
    GrGlobal* obj = gobj->user_data;

    if (railNum(obj) != 0) {
        dbMapRailDrawFuncs[dbMap.rail_draw_mode](obj, dbMap.rail_sel, pass);
    }
}
