#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/cobj.h"
#include "dolphin/gx.h"
#include "game/dbmap.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/lbairride.h"
#include "game/vecinline.h"

/* The unit cube of the collision box view: corner positions, face normals and the indexed display list */
Vec3 dbMapBoxVerts[8] = {
    { 1.0f, 1.0f, -1.0f }, { 1.0f, -1.0f, -1.0f }, { 1.0f, 1.0f, 1.0f }, { 1.0f, -1.0f, 1.0f },
    { -1.0f, 1.0f, -1.0f }, { -1.0f, 1.0f, 1.0f }, { -1.0f, -1.0f, 1.0f }, { -1.0f, -1.0f, -1.0f },
};
Vec3 dbMapBoxNormals[6] = {
    { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f }, { -1.0f, 0.0f, 0.0f },
};
u8 dbMapBoxDispList[0x40] __attribute__((aligned(32))) = {
    0x80, 0x00, 0x18, 0x07, 0x05, 0x04, 0x05, 0x05, 0x05, 0x06, 0x05, 0x06, 0x04, 0x05, 0x04, 0x02,
    0x04, 0x03, 0x04, 0x03, 0x03, 0x02, 0x03, 0x00, 0x03, 0x01, 0x03, 0x01, 0x02, 0x00, 0x02, 0x04,
    0x02, 0x07, 0x02, 0x01, 0x01, 0x07, 0x01, 0x06, 0x01, 0x03, 0x01, 0x04, 0x00, 0x00, 0x00, 0x02,
    0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

/* vertex setup of the box view in one colour (dbMapSetupBoxRender is its out-of-line copy) */
static inline void setup(GXColor* color) {
    dbMapSetupRender(color->a == 0xFF ? 0 : 2);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 2);
    GXSetArray(9, dbMapBoxVerts, 0xC);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxDesc(0xA, 2);
    GXSetArray(0xA, dbMapBoxNormals, 0xC);
    GXSetVtxAttrFmt(0, 0xA, 0, 4, 0);
    GXSetChanMatColor(4, *color);
}

void dbMapSetupBoxRender(GXColor* color) {
    setup(color);
}

/* dbMapDrawBox passes a fifth argument (0.0f in f1) that dbMapDrawOrientedBox never reads; dbMapDrawColorBox calls it with four
   (dbmap.h's form), so this one call goes through the five-argument type. */
typedef void (*DrawBoxFn5)(Vec3* a, Vec3* b, Vec3* front, Vec3* up, f32 unused);

void dbMapDrawBox(f32* min, f32* max) {
    Vec3 a;
    Vec3 b;

    a.x = 0.0f;
    a.y = 0.0f;
    a.z = 1.0f;
    b.x = 0.0f;
    b.y = 1.0f;
    b.z = 0.0f;
    ((DrawBoxFn5)dbMapDrawOrientedBox)((Vec3*)min, (Vec3*)max, &a, &b, 0.0f);
}

void dbMapDrawOrientedBox(Vec3* arg0, Vec3* arg1, Vec3* fwd, Vec3* up) {
    Mtx view;
    Mtx m;
    Vec3 pos;
    Vec3 d;

    vecSub(&d, arg1, arg0);
    vecScaleBy(&d, 0.5f);
    vecAdd(&pos, arg0, &d);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), view);
    lbMakeOrientationMtx(m, fwd, up, &pos, &d);
    PSMTXConcat(view, m, view);
    GXLoadPosMtxImm(view, 0);
    PSMTXInvXpose(view, view);
    GXLoadNrmMtxImm(view, 0);
    GXSetCurrentMtx(0);
    GXCallDisplayList(dbMapBoxDispList, 0x40);
}

/* one bounding box as the scaled unit cube */
static inline void drawBox(MpCollAabb* box) {
    Mtx m;
    Mtx tmp;
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    PSMTXTrans(tmp, box->center.x, box->center.y, box->center.z);
    PSMTXConcat(m, tmp, m);
    PSMTXScale(tmp, box->extents.x, box->extents.y, box->extents.z);
    PSMTXConcat(m, tmp, m);
    GXLoadPosMtxImm(m, 0);
    PSMTXInvXpose(m, m);
    GXLoadNrmMtxImm(m, 0);
    GXSetCurrentMtx(0);
    GXCallDisplayList(dbMapBoxDispList, 0x40);
}

/* debug view: the bounding boxes of the stage collision (faces, zones, rough groups, moving joints), translucent pass
   only. */
void dbMapCollBBoxDraw(HSD_GObj* gobj, u32 pass)
{
    GXColor faceColor = { 0x80, 0x80, 0x80, 0x40 };
    GXColor zoneColor = { 0xFF, 0xFF, 0xFF, 0x40 };
    GXColor roughColor = { 0x00, 0xFF, 0x00, 0x40 };
    GXColor jointColor = { 0x00, 0x00, 0xFF, 0x40 };
    GrColl* coll = &((GrGlobal*)gobj->user_data)->coll;
    s32 i;

    if (pass == 2) {
        setup(&faceColor);
        for (i = 0; i < coll->face_num; i++) {
            drawBox(&coll->face[i].aabb);
        }
        setup(&zoneColor);
        for (i = 0; i < coll->zone_num; i++) {
            drawBox(&coll->zone[i].aabb);
        }
        setup(&roughColor);
        for (i = 0; i < coll->roughNum; i++) {
            drawBox(&coll->rough[i].aabb);
        }
        setup(&jointColor);
        for (i = 0; i < coll->move_joint_num; i++) {
            drawBox(&coll->moveJoint[i]->aabb);
        }
    }
}
