#include "types.h"
#include "game/vcwork.h"
#include "game/lbarealight.h"
#include "game/machine.h"
#include "game/lbarealightuser.h"

void vcCreateLightUser(VcWork* p) {
    p->light_user = lbarealight_CreateUser();
}

void vcInitLightUserPos(VcWork* p) {
    fn_lbarealightuser_Update(p->light_user, &p->center);
}

void vcUpdateLightUser(VcWork* p) {
    lbarealight_UpdateUser(p->light_user, &p->center);
}

void vcFreeLightUser(VcWork* g) {
    lbarealight_FreeUser(g->light_user);
}
