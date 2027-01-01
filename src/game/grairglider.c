#include "types.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/debug.h"
#include "game/gryaku.h"
#include "game/grairglider.h"

static inline s32 isValid(GrStadiumData* u)
{
    s32 ok = 0;
    if (u != NULL && u->kind == GrSDK_AirGlider) {
        ok = 1;
    }
    return ok;
}

void fn_grAirGlider_CreateMarker(GrGlobal* g, Vec3* pos)
{
    GrStadiumData* stadium_data = g->data->stadium_data;
    if (!isValid(stadium_data)) {
        __assert("grairglider.c", 0x18, "stadium_data && stadium_data->kind == GrSDK_AirGlider");
    }
    fn_grYakuAirGliderMarker_Create((s32)g->main, stadium_data->airGlider->data_kind, pos);
}
