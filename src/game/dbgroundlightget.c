#include "types.h"
#include "game/dbmap.h"
#include "game/gmmain.h"

s32 dbGroundLightIsEditing(void)
{
    if (DbLevel >= 3) {
        DbMap* p = &dbMap;
        s32 r = 0;
        if (p->page == 1 && p->lightState != 0) {
            r = 1;
        }
        return r;
    }
    return 0;
}

void dbGroundLightGetAmbDif(GXColor* amb, GXColor* dif, Vec3* difPos)
{
    DbMap* p = &dbMap;
    *amb = p->light.amb;
    *dif = p->light.dif;
    *difPos = p->light.difPos;
}

s32 dbGroundLightGetDifA(GXColor* difa, Vec3* difaPos)
{
    if (dbGroundLightIsEditing() && dbMap.difaEnable) {
        DbMap* p = &dbMap;
        *difa = p->light.difa;
        *difaPos = p->light.difaPos;
        return 1;
    }
    return 0;
}
