#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/dbmap.h"
#include "game/grglobal.h"
#include "game/lbdebug.h"
#include "game/greventgenerator.h"
#include "game/dbmapspline.h"
#include "game/grnullpos.h"

void dbMapDeadInit(void)
{
    DbMap* p = &dbMap;
    p->dead_sel = 0;
}

void dbMapDeadInput(s32 port)
{
    GrGlobal* g = grGetGlobalP();
    if (g->disp_dead) {
        if (db_ButtonsPressed(port) & 0x20) {
            DbMap* p = &dbMap;
            p->dead_sel++;
            if (p->dead_sel >= grglobaldead_GetConfiguredCount(g)) {
                p->dead_sel = 0;
            }
        }
    }
}

void dbMapDeadDraw(HSD_GObj* gobj, s32 pass)
{
    Vec3 a;
    Vec3 b;
    Vec3 c;
    GrDeadData* tbl;
    GrGlobal* g;
    s32 idx;
    GrData* data;

    g = gobj->user_data;
    data = g->data;
    idx = dbMap.dead_sel;
    tbl = data->dead;
    if (data->postbl->globaldead != NULL) {
        grGetGlobalDeadPos(idx, &a, &b, &c);
        dbMapDrawAxes(pass, &a, &b, &c);
    }
    if (tbl != NULL) {
        dbMapSplineDraw(g, 0, tbl->ids[idx], pass);
    }
}
