#include "types.h"
#include "game/itdata.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/itwork.h"
#include "game/itmap.h"
#include "game/greventgenerator.h"

s32 itIsEventActive(s32 mask) {
    return itdataManager->event_flags & mask;
}

void itBeginDynabladeEvent(void) {
    itdataManager->event_flags |= 1;
}

void itEndDynabladeEvent(void) {
    if (itdataManager->event_flags & 1) {
        itdataManager->event_flags ^= 1;
    }
}

void itBeginMeteorEvent(void) {
    itdataManager->event_flags |= 2;
}

void itEndMeteorEvent(void) {
    if (itdataManager->event_flags & 2) {
        itdataManager->event_flags ^= 2;
    }
}

void itBeginRubberyItemsEvent(f32 gravity, f32 max_fall_speed, f32 bounce_normal_scale, f32 bounce_min_speed, f32 bounce_dir_share) {
    HSD_GObj* g;
    for (g = HSD_GObjPLinkHead[13]; g != NULL; g = g->next) {
        ItWork* o = g->user_data;
        if (o->coll_mode == 0 && o->lifetime > 0) {
            o->lifetime = 1;
        }
    }
    itdataManager->gravity = gravity;
    itdataManager->max_fall_speed = max_fall_speed;
    itdataManager->bounce_normal_scale = bounce_normal_scale;
    itdataManager->bounce_min_speed = bounce_min_speed;
    itdataManager->bounce_dir_share = bounce_dir_share;
    itdataManager->event_flags |= 4;
}

void itEndRubberyItemsEvent(void) {
    if (itdataManager->event_flags & 4) {
        itdataManager->event_flags ^= 4;
    }
}

void itBeginFakeItemsEvent(void* event_param) {
    HSD_GObj* g;
    for (g = HSD_GObjPLinkHead[13]; g != NULL; g = g->next) {
        ItWork* o = g->user_data;
        if (o->coll_mode == 0 && o->lifetime > 0) {
            o->lifetime = 1;
        }
    }
    itdataManager->event_param = event_param;
    itdataManager->event_flags |= 8;
}

void itEndFakeItemsEvent(void) {
    if (itdataManager->event_flags & 8) {
        itdataManager->event_flags ^= 8;
    }
}

void itBeginSameItemsEvent(void) {
    itdataManager->event_flags |= 0x10;
}

void itEndSameItemsEvent(void) {
    if (itdataManager->event_flags & 0x10) {
        itdataManager->event_flags ^= 0x10;
    }
}

s32 Item_GetFakeItemHitInit(struct HSD_GObj* gobj, struct HitInit* out) {
    s32 r = 0;
    if (itdataManager->event_param != NULL) {
        grEventFakeItems_FillHitInit(itdataManager->event_param, out);
        r = 1;
    }
    return r;
}
