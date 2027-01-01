#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/iflib.h"
#include "game/lbairride.h"
#include "game/ifwork.h"
#include "game/lbcamera.h"
#include "game/plclearchecker.h"
#include "game/gmglobal.h"

HSD_GObj* ifCreateGObjEx(HSD_Joint* desc, u8 p_link, u8 gx_link, u8 priority) {
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    gobj = GObj_Create(0x1B, p_link, 0);
    jobj = HSD_JObjLoadJoint(desc);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, ifRenderIfVisible, gx_link, priority);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    return gobj;
}

HSD_GObj* ifCreateGObj(HSD_Joint* desc) {
    return ifCreateGObjEx(desc, 0x1A, 0x15, 1);
}

HSD_GObj* ifCreatePlayerGObj(s32 idx, HSD_Joint* desc) {
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    gobj = (void*)GObj_Create(0x1B, 0x1A, 0);
    jobj = HSD_JObjLoadJoint(desc);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, ifRenderIfVisible, idx + 0x16, 1);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    return gobj;
}

HSD_GObj* ifCreateGObjCustomGX(s32 unused, void* desc, void* cb) {
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    gobj = (void*)GObj_Create(0x1B, 0x1A, 0);
    GObj_SetupGXLink(gobj, cb, 0x12, 1);
    if (desc != NULL) {
        jobj = HSD_JObjLoadJoint(desc);
        GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
        JObj_SetAllMOBJFlags(jobj, 0x28000000);
    }
    return gobj;
}

struct HSD_GObj* ifCreatePlayerElementAtPos(s32 player, HSD_Joint* desc, void* cb, u8 priority) {
    IfWork* const g = &ifWork;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* data;
    s32 i;

    gobj = GObj_Create(0x1B, 0x1A, 0);
    jobj = HSD_JObjLoadJoint(desc);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, cb, 0x15, priority);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    if (g->screen_split == 1) {
        return gobj;
    }
    data = g->gpos.gobj->user_data;
    i = plGetViewIndex(player);
    HSD_JObjSetTranslate(jobj, &data->u.gpos.pos[i]);
    return gobj;
}

static inline void* make(s32 player, HSD_Joint* desc) {
    IfWork* const g = &ifWork;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* data;
    Vec3* pos;

    gobj = (void*)GObj_Create(0x1B, 0x1A, 0);
    jobj = HSD_JObjLoadJoint(desc);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, ifRender, 0x15, 1);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    if (g->screen_split == 1) {
        return gobj;
    }
    data = g->gpos.gobj->user_data;
    pos = &data->u.gpos.pos[plGetViewIndex(player)];
    HSD_JObjSetTranslate(jobj, pos);
    return gobj;
}

HSD_GObj* ifCreatePlayerElement(s32 player, HSD_Joint* desc) {
    return make(player, desc);
}

void JObj_ReplaceAnimAll(HSD_JObj* jobj, s32 idx, DynamicModelDesc* set, f32 frame, f32 rate) {
    HSD_JObjRemoveAnimAll(jobj);
    JObj_AddAnimSet(jobj, idx, set);
    HSD_JObjReqAnimAll(jobj, frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, rate);
    HSD_JObjAnimAll(jobj);
}

void JObj_ReplaceMatAnimAll(HSD_JObj* jobj, DynamicModelDesc* matanim, f32 frame, f32 rate) {
    HSD_JObjRemoveAnimAll(jobj);
    JObj_AddAnimSet(jobj, 0, matanim);
    HSD_JObjReqAnimAll(jobj, frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, rate);
    HSD_JObjAnimAll(jobj);
}

IfData* ifAddData(HSD_GObj* gobj, s32 kind, s32 player, s32 view_player) {
    IfData* data = HSD_ObjAlloc(&ifData_alloc_data);
    if (data == NULL) {
        OSReport("info userdata error!\n");
        __assert("iflib.c", 0x9C4, "0");
    }
    memset(data, 0, 0xE4);
    GObj_InitUserData(gobj, 0x1B, ifFreeData, data);
    data->kind = kind;
    data->player = player;
    data->view_player = view_player;
    data->shown = 1;
    return data;
}

void ifSetVisible(HSD_GObj* gobj) {
    IfData* data = gobj->user_data;
    data->shown = 1;
}

void ifSetHidden(HSD_GObj* gobj) {
    IfData* data = gobj->user_data;
    data->shown = 0;
}

void ifRender(HSD_GObj* gobj, u32 pass) {
    HSD_Scissor r;
    IfData* data = gobj->user_data;
    if (data->shown) {
        s32 port = plGetViewIndex(data->view_player);
        switch (ifWork.screen_split) {
        case 2:
            PlyView_GetHalfScissor(port, &r);
            GXSetScissor(r.left, r.top, r.right - r.left, r.bottom - r.top);
            break;
        case 3:
        case 4:
            PlyView_GetQuarterScissor(port, &r);
            GXSetScissor(r.left, r.top, r.right - r.left, r.bottom - r.top);
            break;
        }
        HSD_GObj_JObjCallback(gobj, pass);
        PlyView_GetFullscreenScissor(&r);
        GXSetScissor(r.left, r.top, r.right - r.left, r.bottom - r.top);
    }
}

void ifRenderIfVisible(HSD_GObj* gobj, u32 pass) {
    IfData* data = gobj->user_data;
    if (data->shown) {
        HSD_GObj_JObjCallback(gobj, pass);
    }
}

void ifUpdateElement(HSD_JObj* jobj, s32 frame) {
    HSD_JObjReqAnimAll(jobj, frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 0.0f);
    HSD_JObjAnimAll(jobj);
}

void JObj_SetTOBJAnimFrameAndRate(HSD_JObj* jobj, s32 frame, f32 rate) {
    JObj_ReqAnimAllTOBJ(jobj, frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0x400, rate);
    HSD_JObjAnimAll(jobj);
}

void JObj_PauseTOBJAnimOnFrame(HSD_JObj* jobj, s32 frame) {
    JObj_ReqAnimAllTOBJ(jobj, frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0x400, 0.0f);
    HSD_JObjAnimAll(jobj);
}

void JObj_SetMObjAnimFrameAndRate(HSD_JObj* jobj, s32 frame, f32 rate) {
    JObj_ReqAnimAllMOBJ(jobj, frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0x80, rate);
    HSD_JObjAnimAll(jobj);
}

void ifFreeData(void* data) {
    HSD_ObjFree(&ifData_alloc_data, data);
}

f32 ifGetViewScale(void) {
    if (gmGetPlyViewNum() <= 1) {
        return 1.0f;
    }
    if (gmGetPlyViewNum() == 2) {
        return 0.85f;
    }
    return 0.7f;
}

void ifIndicatorInitScale(HSD_GObj* gobj) {
    IfData* data = gobj->user_data;
    data->scale = 1.0f;
    data->view_scale = ifGetViewScale();
}

void ifIndicatorUpdateScale(HSD_GObj* gobj, HSD_JObj* jobj) {
    Vec3 scale;
    IfData* data = gobj->user_data;
    f32 s;

    data->scale = 1.0f;
    s = data->view_scale * data->scale;
    scale.x = s;
    scale.y = s;
    scale.z = s;
    HSD_JObjSetScale(jobj, &scale);
}

void ifIndicatorScaleByDistance(HSD_GObj* gobj, HSD_JObj* jobj, f32 cur, f32 max) {
    Vec3 scale;
    IfData* data = gobj->user_data;
    f32 s;

    if (cur >= 0.001f) {
        data->scale = 0.4f + (1.0f - cur / max);
    } else {
        data->scale = 0.001f;
    }
    s = data->view_scale * data->scale;
    scale.x = s;
    scale.y = s;
    scale.z = s;
    HSD_JObjSetScale(jobj, &scale);
}

#define CHECK(ymin, ymax, xmin, xmax)   \
    if (pos->y < (ymin)) {              \
        return 0;                       \
    }                                   \
    if (pos->y > (ymax)) {              \
        return 0;                       \
    }                                   \
    if (pos->x < (xmin)) {              \
        return 0;                       \
    }                                   \
    if (pos->x > (xmax)) {              \
        return 0;                       \
    }

s32 ifIndicatorIsInView(u8 mode, s32 player, Vec3* pos, f32 top, f32 bottom, f32 left, f32 right) {
    s32 port = plGetViewIndex(player);

    switch (mode) {
    case 1:
        switch (port) {
        case 0:
            CHECK(top, 450.0f - bottom, left, 640.0f - right);
            break;
        }
        break;
    case 2:
        switch (port) {
        case 0:
            CHECK(top, 240.0f - bottom, left, 640.0f - right);
            break;
        case 1:
            CHECK(240.0f + top, 450.0f - bottom, left, 640.0f - right);
            break;
        }
        break;
    case 3:
        break;
    case 4:
        switch (port) {
        case 0:
            CHECK(top, 240.0f - bottom, left, 320.0f - right);
            break;
        case 1:
            CHECK(240.0f + top, 450.0f - bottom, left, 320.0f - right);
            break;
        case 2:
            CHECK(top, 240.0f - bottom, 320.0f + left, 640.0f - right);
            break;
        case 3:
            CHECK(240.0f + top, 450.0f - bottom, 320.0f + left, 640.0f - right);
            break;
        }
        break;
    }
    return 1;
}

void ifDestroyGObj(HSD_GObj* gobj) {
    HSD_GObjFree(gobj);
}

u8 ifMachineIconFrameTable[] = {0x01, 0x00, 0x09, 0x08, 0x10, 0x07, 0x04, 0x03, 0x0F, 0x06, 0x0B, 0x05, 0x02, 0x0A, 0x0D, 0x0E, 0x0C};

u8 ifGetMachineIconFrame(s8 a, s8 b) {
    return (ifMachineIconFrameTable + b)[a * 12];
}

/* the announcement text by event prediction kind; no code */
s32 ifEventTextIds[40] = {
    2, 3, 4, 5, 6, 7, 8, 9, 0xA, 0xB,
    0xC, 0xD, 0xE, 0xF, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15,
    0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29,
};
