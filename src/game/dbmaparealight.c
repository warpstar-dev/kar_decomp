#include "types.h"
#include "dolphin/gxcolor.h"
#include "game/lbarealight.h"
#include "game/lbarealightzone.h"
#include "game/dbmap.h"

GXColor dbMapAreaLightSphereColor = { 255, 0, 0, 128 };  /* the type-1 (sphere) lights' marker colour */
GXColor dbMapAreaLightLineColor = { 0, 255, 0, 128 };  /* the type-2 (line) lights' marker colour */

/* the map viewer's area-light markers: each sphere light at its position, each line light from a to b */
void dbMapAreaLightDraw(struct HSD_GObj* gobj, u32 pass)
{
    Vec3 b;
    Vec3 a;
    Vec3 pos;
    LbAreaLight* n;

    for (n = lbAreaLightRoot->list; n != NULL; n = n->next) {
        switch (n->type) {
        case 3:
        case 0:
            break;
        case 1:
            lbarealight_GetSpherePos(n, &pos);
            dbMapDrawSphere(&pos, &dbMapAreaLightSphereColor, pass, lbarealight_GetSphereRadius(n));
            break;
        case 2:
            lbarealight_GetLinePos(n, &a, &b);
            dbMapDrawCylinder(&a, &b, &dbMapAreaLightLineColor, pass, lbarealight_GetLineRadius(n));
            break;
        }
    }
}
