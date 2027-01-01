#include "types.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbdebug.h"
#include "game/wnwork.h"
#include "game/wnlib.h"

typedef struct Skip {
    u8 x0;
    u8 x1;
    u8 x2;
    DrawSwitch dbg_draw_flags;
} Skip;

Skip SkipAddress_68;

void dbWeaponInit(void) {
    ((u8*)&SkipAddress_68)[3] = 0;
    SkipAddress_68.x0 = 0;
    SkipAddress_68.x1 = 0;
    SkipAddress_68.x2 = 0;
    SkipAddress_68.dbg_draw_flags.model = 1;
}

void dbWeaponSetDrawFlags(HSD_GObj* owner, u8 val) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[14]; n != NULL; n = n->next) {
        if (owner == WeaponGObj_GetOwner(n)) {
            ((WnWork*)n->user_data)->dbg_draw_u8 = val;
        }
    }
}

void dbWeaponInput(s32 port) {
}

s32 dbWeaponDrawAxes(HSD_GObj* gobj, u32 pass) {
    WnWork* d = gobj->user_data;
    return dbDrawAxes(pass, &d->pos, &d->forward, &d->up);
}

s32 dbWeaponDrawVelocity(HSD_GObj* gobj, s32 pass) {
    WnWork* d = gobj->user_data;
    return dbDrawVelocity(pass, &d->pos, &d->vel);
}
