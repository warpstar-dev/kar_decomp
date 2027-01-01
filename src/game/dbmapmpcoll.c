#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/mpcoll.h"

#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)

/* game/dbmap.h was not in scope here: drawPoints calls dbMapDrawAxes without its prototype (with it, the pass is copied first) */
void dbMapSetupRender(s32 blend);
void dbMapDrawSphere(Vec3* pos, GXColor* color, u32 pass, f32 scale);

static inline void setup(void)
{
    GXColor c;

    dbMapSetupRender(0);
    c.r = 0;
    c.g = 0;
    c.b = 0xFF;
    c.a = 0xFF;
    GXSetChanMatColor(4, c);
    GXSetPointSize(0x40, 0);
    GXSetLineWidth(0x10, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
}

static inline void drawBoxes(MpCollSphere* mp)
{
    s32 i;

    for (i = 0; i < mp->ctrlSeg->num; i++) {
        MpCollCtrlSegEntry* b = &mp->ctrlSeg->seg[i];
        f32 z, y, x;

        x = b->start.x + b->d.x;
        y = b->start.y + b->d.y;
        z = b->start.z + b->d.z;

        GXBegin(0xA8, 0, 2);
        b = &mp->ctrlSeg->seg[i];
        GXPosition3f32(b->start.x, b->start.y, b->start.z);
        GXPosition3f32(x, y, z);
    }
}

/* a plain static: its assert's strings take their .data slots ahead of the tables below */
static MpCollSphere* getSphere(MpColl* mcp)
{
    return mpCollGetSphere(mcp);
}

static inline void drawPoints(s32 i, Mtx m, u32 mode, MpCollSphere* mp)
{
    do {
        Vec3 p;

        PSMTXMultVec((MtxPtr)m, &mp->rough[i].pos, (Vec3*)&p);
        dbMapDrawAxes(mode, &p, mp, &mp->cur.b);
        i++;
    } while (i < 3);
}

void dbMapMpCollDraw(MpColl* o, u32 flags, u32 mode)
{
    s32 kind = o->shape_kind;

    if (kind != 0) {
        __assert("dbmapmpcoll.c", 0x7B, "kind == Mp_CollShapeKind_Sphere");
    }
    if (kind != 0) {
        return;
    }
    {
    u32 md = mode;

    if (flags & 8) {
        MpCollSphere* mp;

        {
            MpCollSphere* a = getSphere(o);
            GXColor red = { 0xFF, 0x00, 0x00, 0xFF };
            dbMapDrawSphere(&o->pos, &red, md, a->radius_start);
        }
        mp = getSphere(o);
        if (mpCollChkCtrlSegChk(o, Mp_CollKind_All) && md == 0) {
            Mtx view;
            Mtx m;

            setup();
            HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), view);
            mpBuildBasisMtx(&o->pos, &mp->cur.a, &mp->cur.b, m);
            PSMTXConcat(view, m, view);
            GXLoadPosMtxImm(view, 0);
            GXSetCurrentMtx(0);
            drawBoxes(mp);
        }
    }
    if (flags & 0x10) {
        MpCollSphere* mp;

        mp = getSphere(o);
        if (mpCollChkRoughChk(o, Mp_CollKind_All)) {
            s32 i;
            Mtx m;
            u32 md2 = md;

            mpBuildBasisMtx(&o->pos, &mp->cur.a, &mp->cur.b, m);
            i = 0;
            drawPoints(i, m, md2, mp);
        }
    }
    }
}

void dbMapMpCollDrawAll(u32 flags, u32 pass) {
    MpColl* p;
    for (p = mpcoll_GetFirstCollObj(); p != NULL; p = p->next) {
        dbMapMpCollDraw(p, flags, pass);
    }
}
