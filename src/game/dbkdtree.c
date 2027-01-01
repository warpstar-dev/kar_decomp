#include "types.h"
#include "game/dbmap.h"
#include "game/dbtext.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXEnum.h"
#include "dolphin/gx/GXVert.h"
#include "game/plclearchecker.h"
#include "sysdolphin/baselib/state.h"
#include "game/lbkdtree.h"
#include "game/lbkdcoll.h"
#include "game/mpcoll.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/dbmapspline.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "game/lbdebug.h"

/* The strings are literals and the callback table is an initialized static, so the compiler reads them all through one
 * hoisted .data base, as the target does; a tentative `static T x[];` forward declaration does not pool.
 * dbKdtreePrintQuery's six counters are inline locals zeroed by one chained `n0 = ... = n5 = 0` (li + mr chain).
 * dbKdtreeDrawBox: the SDK GXVert inlines take `const` parameters; without the const the write-gather base lands in
 * r6 instead of r9. */

/* data (target names) */
// .data size 0x1d0

__declspec(section ".sdata") GXColor dbKdtreeQueryColor = { 0xFF, 0x00, 0x00, 0x80 };
__declspec(section ".sdata") GXColor dbKdtreeBoxColor = { 0x00, 0x00, 0xFF, 0x80 };

LbKdtree* dbKdtreeCur;

/* named (non-const) .sdata2 colours: as locals or const objects mwcc hoists their loads (textlib.c idiom) */
__declspec(section ".sdata2") GXColor dbKdtreeMenuBGColor = { 0xC0, 0x80, 0xFF, 0x80 };
__declspec(section ".sdata2") GXColor dbKdtreeMenuTextColor = { 0x40, 0x00, 0xC0, 0xFF };

static inline void setMenuColors(void) {
    GXColor fg = dbKdtreeMenuBGColor;
    GXColor bg = dbKdtreeMenuTextColor;

    dbMap.menu->flags &= ~0x10;
    dbSetBGColor(dbMap.menu, fg);
    dbSetTextColor(dbMap.menu, bg);
}

void dbKdtreeInit(void) {
    dbMap.nodeId = 0;
    dbMap.menuShown = 0;
    dbMap.b02 = 0;
    dbMap.objKind = 0;
    dbMap.boxKind = 0;
    dbMap.b01 = 0;
    dbMap.menu = dbCreateTextWindow(0, 5, 0x12C, 0x3C, 6, NULL);
    if (dbMap.menu != NULL) {
        setMenuColors();
        dbSetCellSize(dbMap.menu, 12.0f, 16.0f);
        dbMap.menu->flags |= 0x40;
        dbMap.menu->flags |= 0x80;
    }
}

static void dbKdtreePrintNode(void* gobj) {
    s32 h0, h1, h2, h3, h4, h5;
    DbgWin* menu;
    LbKdNode* e;
    Vec3 pos;
    Vec3 rot;

    if (dbMap.menuShown) {
        menu = dbMap.menu;
        dbKdtreeCur = grGlobalP->tree;
        dbEraseAllText(menu);
        dbSetCursor(menu, 0, 0);
        dbPutString(menu, "nodeId %d: depth %d: obj%d: box %d\n", dbMap.nodeId,
                       dbKdtreeCur->node[dbMap.nodeId]->depth,
                       dbMap.objKind, dbMap.boxKind);
        e = dbKdtreeCur->node[dbMap.nodeId];
        pos = e->box.min;
        rot = e->box.max;
        dbPutString(menu, "min %5.2f %5.2f %5.2f\n", pos.x, pos.y, pos.z);
        dbPutString(menu, "max %5.2f %5.2f %5.2f\n", rot.x, rot.y, rot.z);
        e = dbKdtreeCur->node[dbMap.nodeId];
        h0 = lbKdtreeGetObjNum(dbKdtreeCur, 0, dbMap.nodeId);
        h2 = lbKdtreeGetObjNum(dbKdtreeCur, 2, dbMap.nodeId);
        h1 = lbKdtreeGetObjNum(dbKdtreeCur, 1, dbMap.nodeId);
        h3 = lbKdtreeGetObjNum(dbKdtreeCur, 3, dbMap.nodeId);
        h4 = lbKdtreeGetObjNum(dbKdtreeCur, 4, dbMap.nodeId);
        h5 = lbKdtreeGetObjNum(dbKdtreeCur, 5, dbMap.nodeId);
        dbPutString(menu, "nt %d: nr %d: nz %d: nrl %d: nc %d: nra %d\n", h0, h2, h1, h3, h4, h5);
        dbPutString(menu, "bn %d: bt %d: br %d: bz %d:", lbKdtreeCountNodes(dbKdtreeCur, dbMap.nodeId),
                       lbKdtreeCountObjs(dbKdtreeCur, 0, dbMap.nodeId),
                       lbKdtreeCountObjs(dbKdtreeCur, 2, dbMap.nodeId),
                       lbKdtreeCountObjs(dbKdtreeCur, 1, dbMap.nodeId));
        dbPutString(menu, "brl %d: bc %d: bra %d\n", lbKdtreeCountObjs(dbKdtreeCur, 3, dbMap.nodeId),
                       lbKdtreeCountObjs(dbKdtreeCur, 4, dbMap.nodeId),
                       lbKdtreeCountObjs(dbKdtreeCur, 5, dbMap.nodeId));
        dbPutString(menu, "ln %d: lt %d: lr %d: lz %d: lrl %d: lc %d: lra %d", lbKdtreeCountFilledLeaves(dbKdtreeCur, 0),
                       lbKdtreeCountLeafObjs(dbKdtreeCur, 0, 0),
                       lbKdtreeCountLeafObjs(dbKdtreeCur, 2, 0),
                       lbKdtreeCountLeafObjs(dbKdtreeCur, 1, 0),
                       lbKdtreeCountLeafObjs(dbKdtreeCur, 3, 0),
                       lbKdtreeCountLeafObjs(dbKdtreeCur, 4, 0),
                       lbKdtreeCountLeafObjs(dbKdtreeCur, 5, 0));
    }
}

static inline void* __ir1(void* v) { return v; }
static inline LbKdColl* __ir2(LbKdColl* v) { return v; }
static inline LbKdtree* __ir3(LbKdtree* v) { return v; }
static void dbKdtreePrintQuery(void* gobj)
{
    LbKdtree* t;
    LbKdColl* it;
    void* text;
    s32 i;
    s32 n0, n1, n2, n3, n4, n5;
    Vec3 v;

    if (dbMap.menuShown) {
        text = __ir1(dbMap.menu);
        t = __ir3(grGlobalP->tree);
        it = __ir2((LbKdColl*)(void*)mpcollKdColl);
        dbEraseAllText(text);
        dbSetCursor(text, 0, 0);
        dbPutString(text, "pos %d: pass %d\n", 0, it->nodeNum);
        dbPutString(text, "pi ");
        for (i = 0; i < it->nodeNum; i++) {
            s32 id = it->node[i];
            dbPutString(text, "%d %d: ", id, t->node[id]->depth);
        }
        dbPutString(text, "\n");
        n0 = n1 = n2 = n3 = n4 = n5 = 0;
        for (i = 0; i < it->nodeNum; i++) {
            n0 += lbKdtreeGetObjNum(t, 0, it->node[i]);
            n1 += lbKdtreeGetObjNum(t, 2, it->node[i]);
            n2 += lbKdtreeGetObjNum(t, 1, it->node[i]);
            n3 += lbKdtreeGetObjNum(t, 3, it->node[i]);
            n4 += lbKdtreeGetObjNum(t, 4, it->node[i]);
            n5 += lbKdtreeGetObjNum(t, 5, it->node[i]);
        }
        dbPutString(text, "it %d: ir %d: iz %d: irl %d: ic %d: ira %d\n", n0, n1, n2, n3, n4, n5);
        n0 = n1 = n2 = n3 = n4 = n5 = 0;
        lbKdCollReset(it, t);
        while (lbKdCollGetNextObjId(it, t, 0) != -1) {
            n0++;
        }
        lbKdCollReset(it, t);
        while (lbKdCollGetNextObjId(it, t, 2) != -1) {
            n1++;
        }
        lbKdCollReset(it, t);
        while (lbKdCollGetNextObjId(it, t, 1) != -1) {
            n2++;
        }
        lbKdCollReset(it, t);
        while (lbKdCollGetNextObjId(it, t, 3) != -1) {
            n3++;
        }
        lbKdCollReset(it, t);
        while (lbKdCollGetNextObjId(it, t, 4) != -1) {
            n4++;
        }
        lbKdCollReset(it, t);
        while (lbKdCollGetNextObjId(it, t, 5) != -1) {
            n5++;
        }
        dbPutString(text, "ct %d: cr %d: cz %d: crl %d: cc %d: cra %d\n", n0, n1, n2, n3, n4, n5);
        plGetPosition(0, &v);
        dbPutString(text, "gpos %f %f %f\n", v.x, v.y, v.z);
    }
}

void dbMapToggleMenu(void)
{
    DbMap* g = &dbMap;

    g->menuShown ^= 1;
    if (!g->menuShown) {
        g->menu->flags |= 0x40;
        g->menu->flags |= 0x80;
    } else {
        g->menu->flags &= ~0x40;
        g->menu->flags &= ~0x80;
    }
}

void dbKdtreeUpdate(s32 port)
{
    GrGlobal* gr = grGlobalP;

    if (gr->disp_kdtree) {
        u16 n = gr->tree->nodeNum;
        if (db_ButtonsPressed(port) & 0x400) {
            if (++dbMap.nodeId >= n) {
                dbMap.nodeId = 0;
            }
        }
        if (db_ButtonsPressed(port) & 0x200) {
            if (--dbMap.nodeId < 0) {
                dbMap.nodeId = n - 1;
            }
        }
        if (db_ButtonsPressed(port) & 0x40) {
            if (++dbMap.objKind == 3) {
                dbMap.objKind = 0;
            }
        }
        if (db_ButtonsPressed(port) & 0x20) {
            if (++dbMap.boxKind == 3) {
                dbMap.boxKind = 0;
            }
        }
        dbKdtreePrintNode(gr->main);
    }
    if (gr->disp_kdcoll) {
        dbKdtreePrintQuery(gr->main);
    }
}

typedef void (*B8Fn)(void* gobj, s32 id, s32 arg);
static B8Fn var_dbKdtreeDrawObjFuncs[7] = {
    (B8Fn)dbMapCollDrawIndexOpaque, (B8Fn)dbMapZoneDrawOpaque, (B8Fn)dbMapRoughDraw, (B8Fn)dbKdtreeDrawRailSeg,
    (B8Fn)dbKdtreeDrawSplineSeg, (B8Fn)dbKdtreeDrawRangeSeg, 0,
};
void dbKdtreeDrawNodeObjs(void* gobj, LbKdtree* o, int t, s32 idx, s32 pass)
{
    s32 count;
    s32 id;
    s32 i;
    count = lbKdtreeGetObjNum(o, idx, t);
    for (i = 0; i < count; i++) {
        id = lbKdtreeGetObjId(o, idx, t, i);
        if (!lbKdtreeIsVisited(o, id)) {
            var_dbKdtreeDrawObjFuncs[idx](gobj, id, pass);
            lbKdtreeSetVisited(o, id);
        }
    }
}

void dbKdtreeDrawSubtreeObjs(void* gobj, LbKdtree* kdtree, int nodeId, s32 objKind, s32 pass)
{
    s32 i;
    int child;

    dbKdtreeDrawNodeObjs(gobj, kdtree, nodeId, objKind, pass);
    for (i = 0; i < 2; i++) {
        child = lbKdtreeGetChild(kdtree, nodeId, i);
        if (child != 0xFFFF) {
            dbKdtreeDrawSubtreeObjs(gobj, kdtree, child, objKind, pass);
        }
    }
}

void dbKdtreeDrawLeafObjs(void* gobj, LbKdtree* kdtree, int nodeId, s32 objKind, s32 pass)
{
    s32 i;
    int child;

    if (lbKdtreeIsFilledLeaf(kdtree, nodeId)) {
        dbKdtreeDrawNodeObjs(gobj, kdtree, nodeId, objKind, pass);
    }
    for (i = 0; i < 2; i++) {
        if ((child = lbKdtreeGetChild(kdtree, nodeId, i)) != 0xFFFF) {
            dbKdtreeDrawLeafObjs(gobj, kdtree, child, objKind, pass);
        }
    }
}

/* Draws node sel's bounding box: the bottom and top rectangles as line strips, then the four uprights. */
void dbKdtreeDrawBox(void* gobj, void* o, s32 sel, GXColor* c, u8 width, s32 pass)
{
    LbKdNode* node = ((LbKdtree*)o)->node[sel];
    Vec3 a = node->box.min;
    Vec3 b = node->box.max;

    HSD_StateInvalidate(-1);
    HSD_StateInitDirect(0, 2);
    GXSetLineWidth(width, 0);

    GXBegin(GX_LINESTRIP, GX_VTXFMT0, 5);
    GXPosition3f32(a.x, a.y, a.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(b.x, a.y, a.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(b.x, a.y, b.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(a.x, a.y, b.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(a.x, a.y, a.z);
    GXColor4u8(c->r, c->g, c->b, c->a);

    GXBegin(GX_LINESTRIP, GX_VTXFMT0, 5);
    GXPosition3f32(a.x, b.y, a.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(b.x, b.y, a.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(b.x, b.y, b.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(a.x, b.y, b.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(a.x, b.y, a.z);
    GXColor4u8(c->r, c->g, c->b, c->a);

    GXBegin(GX_LINES, GX_VTXFMT0, 8);
    GXPosition3f32(a.x, a.y, a.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(a.x, b.y, a.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(b.x, a.y, a.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(b.x, b.y, a.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(b.x, a.y, b.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(b.x, b.y, b.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(a.x, a.y, b.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(a.x, b.y, b.z);
    GXColor4u8(c->r, c->g, c->b, c->a);
}

void dbKdtreeDrawSubtreeBoxes(void* gobj, LbKdtree* kdtree, int nodeId, GXColor* c, u8 width, s32 pass)
{
    s32 i;
    int child;

    dbKdtreeDrawBox(gobj, kdtree, nodeId, c, width, pass);
    for (i = 0; i < 2; i++) {
        if ((child = lbKdtreeGetChild(kdtree, nodeId, i)) != 0xFFFF) {
            dbKdtreeDrawSubtreeBoxes(gobj, kdtree, child, c, width, pass);
        }
    }
}

void dbKdtreeDrawLeafBoxes(void* gobj, LbKdtree* kdtree, int nodeId, GXColor* c, u8 width, s32 pass)
{
    s32 i;
    int child;

    if (lbKdtreeIsFilledLeaf(kdtree, nodeId)) {
        dbKdtreeDrawBox(gobj, kdtree, nodeId, c, width, pass);
    }
    for (i = 0; i < 2; i++) {
        if ((child = lbKdtreeGetChild(kdtree, nodeId, i)) != 0xFFFF) {
            dbKdtreeDrawLeafBoxes(gobj, kdtree, child, c, width, pass);
        }
    }
}

static inline LbKdtree* cdGetO(void) { return grGlobalP->tree; }
void dbKdtreeDrawObjs(void* gobj, s32 idx, s32 pass)
{
    LbKdtree* o = cdGetO();
    lbKdtreeClearVisited(o);
    switch (dbMap.objKind) {
    case 0:
        dbKdtreeDrawNodeObjs(gobj, o, dbMap.nodeId, idx, pass);
        break;
    case 1:
        dbKdtreeDrawSubtreeObjs(gobj, o, dbMap.nodeId, idx, pass);
        break;
    case 2:
        dbKdtreeDrawLeafObjs(gobj, o, 0, idx, pass);
        break;
    }
}

void dbKdtreeDraw(void* gobj, s32 pass)
{
    Mtx m;
    LbKdtree* data = grGlobalP->tree;

    dbKdtreeDrawObjs(gobj, 0, pass);
    dbKdtreeDrawObjs(gobj, 2, pass);
    dbKdtreeDrawObjs(gobj, 1, pass);
    dbKdtreeDrawObjs(gobj, 3, pass);
    dbKdtreeDrawObjs(gobj, 4, pass);
    dbKdtreeDrawObjs(gobj, 5, pass);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXLoadPosMtxImm(m, 0);
    switch (dbMap.boxKind) {
    case 0:
        dbKdtreeDrawBox(gobj, data, dbMap.nodeId, &dbKdtreeBoxColor, 0x10, pass);
        break;
    case 1:
        dbKdtreeDrawSubtreeBoxes(gobj, data, dbMap.nodeId, &dbKdtreeBoxColor, 0x10, pass);
        break;
    case 2:
        dbKdtreeDrawLeafBoxes(gobj, data, 0, &dbKdtreeBoxColor, 0x10, pass);
        break;
    }
}

static inline LbKdtree* d8Coll(void) { return grGlobalP->tree; }

static inline void d8DrawCat(void* gobj, s32 pass, LbKdColl* node, s32 k)
{
    LbKdtree* coll = d8Coll();
    s32 i;
    lbKdtreeClearVisited(coll);
    for (i = 0; i < node->nodeNum; i++) {
        dbKdtreeDrawNodeObjs(gobj, coll, node->node[i], k, pass);
    }
}

void dbKdtreeDrawQueries(void* gobj, s32 pass)
{
    LbKdtree* coll = d8Coll();
    LbKdColl* node;
    Mtx m;
    s32 i;

    node = lbKdCollGetList();
    for (; node != NULL; node = node->next) {
        if (node == grGlobalP->kdcoll) {
            continue;
        }
        d8DrawCat(gobj, pass, node, 0);
        d8DrawCat(gobj, pass, node, 2);
        d8DrawCat(gobj, pass, node, 1);
        d8DrawCat(gobj, pass, node, 3);
        d8DrawCat(gobj, pass, node, 4);
        d8DrawCat(gobj, pass, node, 5);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        for (i = 0; i < node->nodeNum; i++) {
            dbKdtreeDrawBox(gobj, coll, node->node[i], &dbKdtreeQueryColor, 8, pass);
        }
    }
}
