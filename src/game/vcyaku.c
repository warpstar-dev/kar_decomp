#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/grlib.h"
#include "game/gryakulib.h"

void vcReleaseFromYaku(VcWork* p, Vec3* v) {
    p->vel = *v;
    if (p->yaku_gobj != NULL) {
        p->yaku_gobj = NULL;
    }
    vcEnterDefaultState(p);
}

s32 vcCheckYakuEnter(VcWork* p) {
    VcWorkFn f;
    if (!p->wait_stop && !p->no_zones && !p->riding_yaku && p->yaku_gobj != NULL) {
        switch (grYakuGetKind(p->yaku_gobj)) {
        case 0x2E:
            f = vcKindDescTable[p->kind]->gondola_enter;
            break;
        case 0x30:
            f = vcKindDescTable[p->kind]->cannon_enter;
            break;
        default:
            f = NULL;
            break;
        }
        if (f != NULL && grYakuStartRide(p->yaku_gobj, p->gobj) != 0) {
            f(p);
            return 1;
        }
    }
    return 0;
}
