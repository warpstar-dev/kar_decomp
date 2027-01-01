#include "types.h"
#include "sysdolphin/baselib/memory.h"
#include "game/gmglobal.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "game/plwork.h"
#include "sysdolphin/baselib/random.h"
#include "game/vcdata.h"

VcSlotEntry* vcSlots;

void vcAllocSlots(void) {
    int i;
    if (gmGetVehicleReq() != 0) {
        vcSlots = HSD_Alloc(0xB8);
        for (i = 0; i < 0x17; i++) {
            vcSlots[i].gobj = NULL;
            vcSlots[i].timer = -1;
        }
    } else {
        vcSlots = NULL;
    }
}

s32 vcGeneratorCreateMachine(s32 kind, Vec3* a, Vec3* b, Vec3* c, s32 x, s32 y, s32 flag, f32 scale) {
    VcDesc d;
    VcWork* vc;
    vcSplitKind(kind, &d.is_bike, &d.machine_kind);
    d.pos = *a;
    d.forward = *b;
    d.up = *c;
    d.replaced = 0;
    d.is_demo = 0;
    d.snap_to_ground = 0;
    d.model_scale = 1.0f;
    d.hp = 0.0f;
    d.hp_max = 0.0f;
    d.timed_vanish = flag;
    d.stats.a[0] = 0.0f;
    d.stats.a[1] = 0.0f;
    d.stats.a[2] = 0.0f;
    d.stats.a[3] = 0.0f;
    d.stats.a[4] = 0.0f;
    d.stats.a[5] = 0.0f;
    d.stats.a[6] = 0.0f;
    d.stats.a[7] = 0.0f;
    d.stats.a[8] = 0.0f;
    d.stats2.a[0] = 0.0f;
    d.stats2.a[1] = 0.0f;
    d.stats2.a[2] = 0.0f;
    d.stats2.a[3] = 0.0f;
    d.stats2.a[4] = 0.0f;
    d.stats2.a[5] = 0.0f;
    d.stats2.a[6] = 0.0f;
    d.stats2.a[7] = 0.0f;
    d.stats2.a[8] = 0.0f;
    d.matanim_frame = 0;
    vc = Machine_Create(&d)->user_data;
    vc->hp *= scale;
    vcAllocSlot(vc, x, y);
    vcApplyColAnim(vc, 0x32, 0);
    return 1;
}

void vcAllocSlot(VcWork* p, s32 gen_area, s32 gen_index) {
    s32 i;
    if (vcSlots != NULL) {
        for (i = 0; i < 0x17; i++) {
            if (vcSlots[i].gobj == NULL) {
                break;
            }
        }
        (p->slot) = i;
        p->model_scale = stc_vcCommonParam->slot_model_scale;
        vcSlots[(p->slot)].gobj = p->gobj;
        p->gen_area = gen_area;
        p->gen_index = gen_index;
        p->has_slot = 1;
        if (p->timed_vanish == 1) {
            s32 r = HSD_Randi(stc_vcCommonParam->vanish_frames_max - stc_vcCommonParam->vanish_frames_min);
            vcSlots[(p->slot)].timer = stc_vcCommonParam->vanish_frames_min + r;
        } else {
            vcSlots[(p->slot)].timer = -1;
        }
    }
}

s32 vcTickSlotTimer(VcWork* p) {
    VcSlotEntry* e;
    if (p->slot != 0x17) {
        e = &vcSlots[p->slot];
        if (e->timer > 0) {
            e->timer--;
        }
        return vcSlots[p->slot].timer;
    }
    return -1;
}

void vcFreeSlot(VcWork* p) {
    if ((p->slot) == 0x17) {
        return;
    }
    p->model_scale = p->model_scale_default;
    p->has_slot = 0;
    vcSlots[(p->slot)].gobj = NULL;
    vcSlots[(p->slot)].timer = -1;
}

struct HSD_GObj* vcGetSlotGObj(s32 i) {
    if (vcSlots != NULL) {
        return vcSlots[i].gobj;
    }
    return NULL;
}
