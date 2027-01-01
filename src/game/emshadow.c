#include "types.h"
#include "game/emwork.h"
#include "game/simpleshadow.h"

void Enemy_CreateSimpleShadowGObj(EmWork* p) {
    s32 x = p->kind;
    if ((x > -1 && x < 0x48) || (x >= 0x4C && x < 0x4F)) {
        if (p->shadow_gobj == NULL) {
            if ((p->shadow_gobj = SimpleShadow_CreateGObj(0)) != NULL) {
                switch (p->kind) {
                case 0x4C:
                case 0x4D:
                case 0x4E:
                    SimpleShadow_EnablePointTest(p->shadow_gobj);
                    break;
                default:
                    SimpleShadow_DisablePointTest(p->shadow_gobj);
                    break;
                }
                EventActor_ClearShadowActive(p);
                Enemy_UpdateShadowSizeAndVis(p);
            }
        }
    }
}

void EventActor_SetShadowActive(EmWork* p) {
    p->shadow_active = 1;
}

void EventActor_ClearShadowActive(EmWork* p) {
    p->shadow_active = 0;
}

void Enemy_CreateShadow(EmWork* p) {
    if (p->shadow_gobj == NULL) {
        p->shadow_gobj = SimpleShadow_CreateGObj(0);
    }
    p->shadow_active = 0;
    Enemy_UpdateShadowSizeAndVis(p);
}

void Enemy_UpdateSimpleShadowRender(EmWork* p) {
    struct HSD_GObj* h = p->shadow_gobj;
    if (h != NULL) {
        if (p->shadow_active && p->in_view) {
            SimpleShadow_SetRenderEnable(h);
        } else {
            SimpleShadow_SetRenderDisable(h);
        }
    }
}

void Enemy_SetShadowRender(EmWork* p, s32 on) {
    struct HSD_GObj* h = p->shadow_gobj;
    if (h != NULL) {
        if (on) {
            SimpleShadow_SetRenderEnable(h);
        } else {
            SimpleShadow_SetRenderDisable(h);
        }
    }
}

void Enemy_FreeShadow(EmWork* p) {
    struct HSD_GObj* h = p->shadow_gobj;
    if (h != NULL) {
        SimpleShadow_DestroyGObj(h);
        p->shadow_gobj = NULL;
        p->shadow_placed = 0;
    }
}
