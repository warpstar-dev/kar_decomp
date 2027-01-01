#include "types.h"
#include "game/itwork.h"
#include "game/itmap.h"
#include "game/lbcamera.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/efdata.h"
#include "game/itdata.h"
#include "game/efrequest.h"

s32 Item_IsInView(ItWork* p, struct HSD_CObj* a) {
    return lbcamera_IsSphereVisible(a, &p->pos, p->attr.cam_sphere_radius, 5.0f);
}

void Item_AllocEfGroups(HSD_GObj* g) {
    ItWork* p = g->user_data;
    p->ef_group[0] = efAllocGroup();
    p->ef_group[1] = efAllocGroup();
    p->effect_key = 0;
}

void Item_FreeEfGroups(HSD_GObj* g) {
    ItWork* p = g->user_data;
    if (p->ef_group[0] != 0) {
        efKillGroup(p->ef_group[0]);
        efKillGroup(p->ef_group[1]);
        efFreeGroup(p->ef_group[0]);
        efFreeGroup(p->ef_group[1]);
        p->ef_group[0] = 0;
        p->ef_group[1] = 0;
    }
}

void Item_RequestEffect(HSD_GObj* g, s32 id, s32 part, s32 flag, Vec3* pos, f32 f) {
    ItWork* p = g->user_data;
    if (p->effect_key == 0) {
        u16 group;
        if (flag != 0) {
            group = p->ef_group[1];
        } else {
            group = p->ef_group[0];
        }
        p->effect_key = efRequest(g, id, group, 0xCF, p->joints[part]);
    }
}
