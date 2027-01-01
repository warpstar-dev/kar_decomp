#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/grnullpos.h"
#include "game/grlib.h"
#include "game/dbmap.h"
#include "game/grglobal.h"

void dbMapPositionDrawAll(struct HSD_GObj* gobj, s32 pass) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    s32 i;
    GrGlobal* g = grGlobalP;

    for (i = 0; i < grGetStartposNum(); i++) {
        grGetStartpos(i, &a, &b, &c);
        dbMapDrawAxes(pass, &a, &b, &c);
    }
    for (i = 0; i < grGetEnemyposNum(); i++) {
        grGetEnemypos(i, &a, &b, &c);
        dbMapDrawAxes(pass, &a, &b, &c);
    }
    if (g->data->postbl->gravity != NULL) {
        for (i = 0; i < grGetGravityposNum(); i++) {
            grGetGravitypos(i, &a, &b, &c);
            dbMapDrawAxes(pass, &a, &b, &c);
        }
    }
    if (g->data->postbl->airflow != NULL) {
        for (i = 0; i < grGetAirflowposNum(); i++) {
            grGetAirflowpos(i, &a, &b, &c);
            dbMapDrawAxes(pass, &a, &b, &c);
        }
    }
    if (g->data->postbl->conveyer != NULL) {
        for (i = 0; i < grGetConveyerposNum(); i++) {
            grGetConveyerpos(i, &a, &b, &c);
            dbMapDrawAxes(pass, &a, &b, &c);
        }
    }
    if (g->data->postbl->item != NULL) {
        for (i = 0; i < grGetItemposNum(); i++) {
            grGetItempos(i, &a, &b, &c);
            dbMapDrawAxes(pass, &a, &b, &c);
        }
    }
    if (g->data->postbl->event != NULL) {
        for (i = 0; i < grGetEventposNum(); i++) {
            grGetEventpos(i, &a, &b, &c);
            dbMapDrawAxes(pass, &a, &b, &c);
        }
    }
    if (g->data->postbl->vehicle != NULL) {
        for (i = 0; i < grGetVehicleposNum(); i++) {
            grGetVehiclepos(i, &a, &b, &c);
            dbMapDrawAxes(pass, &a, &b, &c);
        }
    }
    if (g->data->postbl->globaldead != NULL) {
        for (i = 0; i < grGetGlobalDeadPosNum(); i++) {
            grGetGlobalDeadPos(i, &a, &b, &c);
            dbMapDrawAxes(pass, &a, &b, &c);
        }
    }
    if (g->data->postbl->localdead != NULL) {
        for (i = 0; i < grGetLocalDeadPosNum(); i++) {
            grGetLocalDeadPos(i, &a, &b, &c);
            dbMapDrawAxes(pass, &a, &b, &c);
        }
    }
}
