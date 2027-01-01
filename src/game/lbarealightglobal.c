#include "types.h"
#include "game/lbarealight.h"

struct LbAreaLight* lbarealight_CreateGlobal(LbAreaLightGlobalDesc* desc) {
    return lbarealight_Create(0, desc, 0);
}

void lbarealight_FreeGlobal(LbAreaLight* a) {
    lbarealight_Free(a);
}

void lbarealight_AddGlobalLight(LbAreaLightUser* o, LbAreaLight* src) {
    lbarealight_AddUserLight(&o->list, src, NULL, 1.0f);
}

void lbarealight_GetGlobalParam(LbAreaLightUser* o, LbAreaLightEntry* e, LbAreaLightParam* out) {
    *out = e->light->param;
}

void fn_lbarealight_LerpGlobal(LbAreaLightGlobalDesc* a, LbAreaLightGlobalDesc* b, LbAreaLight* c, f32 t) {
    lbarealight_Lerp(a, b, c, t);
}
