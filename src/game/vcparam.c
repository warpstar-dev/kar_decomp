#include "types.h"
#include "game/machine.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/vcdata.h"

void vcAllocAttrStruct(VcWork* d) {
    d->attr = HSD_ObjAlloc(&vc_attr_alloc_data);
}

void vcInitParam(VcWork* d) {
    d->param = *d->data->param;
    if (d->desc_hp_max) {
        d->param.hp_max = d->desc_hp_max;
    }
    if (!d->hp) {
        d->hp = d->desc_hp_max;
    }
    if (vcKindDescTable[d->kind]->attr != NULL) {
        vcKindDescTable[d->kind]->attr(d);
    }
}

void vcUpdateParam(VcWork* p) {
    f32 old = p->param.hp_max;
    f32 diff;
    p->param = *p->data->param;
    if (p->desc_hp_max) {
        p->param.hp_max = p->desc_hp_max;
    }
    if (!p->hp) {
        p->hp = p->desc_hp_max;
    }
    if (vcKindDescTable[p->kind]->attr != NULL) {
        vcKindDescTable[p->kind]->attr(p);
    }
    if (vcKindDescTable[p->kind]->patch_stats != NULL) {
        vcKindDescTable[p->kind]->patch_stats(p);
    }
    if (p->ground_or_air == 0) {
        p->top_speed_current = p->param.top_speed_ground;
    } else {
        p->top_speed_current = p->param.top_speed_air;
    }
    if (p->param.defense > stc_vcCommonParam->defense_max) {
        p->param.defense = stc_vcCommonParam->defense_max;
    }
    vcApplyOffenseDefense(p);
    diff = p->param.hp_max - old;
    if (diff > 0.0f) {
        p->hp += diff;
    }
    if (p->hp > p->param.hp_max) {
        p->hp = p->param.hp_max;
    }
}

void vcReloadParam(VcWork* d) {
    d->param = *d->data->param;
    if (d->desc_hp_max) {
        d->param.hp_max = d->desc_hp_max;
    }
    if (!d->hp) {
        d->hp = d->desc_hp_max;
    }
    if (vcKindDescTable[d->kind]->attr != NULL) {
        vcKindDescTable[d->kind]->attr(d);
    }
    if (vcKindDescTable[d->kind]->patch_stats != NULL) {
        vcKindDescTable[d->kind]->patch_stats(d);
    }
    if (d->ground_or_air == 0) {
        d->top_speed_current = d->param.top_speed_ground;
    } else {
        d->top_speed_current = d->param.top_speed_air;
    }
    if (d->param.defense > stc_vcCommonParam->defense_max) {
        d->param.defense = stc_vcCommonParam->defense_max;
    }
    vcApplyOffenseDefense(d);
}
s32 vcAttrSizeTable[2] = { 420, 292 };

void vcInitAttrPool(void) {
    s32 max = 0;
    s32 i;
    for (i = 0; i < 2; i++) {
        if (max < vcAttrSizeTable[i]) {
            max = vcAttrSizeTable[i];
        }
    }
    HSD_ObjAllocInit(&vc_attr_alloc_data, max, 4);
}
