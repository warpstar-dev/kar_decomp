#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/efrequest.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "game/lbairride.h"
#include "game/wnlib.h"
#include "game/wneffect.h"
void wnRequestAnimlistEffect(WnWork* p, s32 id, s32 part, s32 flag, Vec3* pos, Vec3* range, f32 f) {
    u16 h;
    Vec3 world;
    if (flag != 0) {
        h = p->ef_group[1];
    } else {
        h = p->ef_group[0];
    }
    JObj_GetWorldPosition(((void**)p->joints)[part], pos, &world);
    switch (id) {
    case EfKind_P_1_WpnCrackerSmoke:
        efRequest(p->gobj, id, h, 0xCA, ((void**)p->joints)[part]);
        break;
    default:
        OSReport("no effect from animlist %d\n", id);
        __assert("wneffect.c", 0x54, "0");
        break;
    }
}
