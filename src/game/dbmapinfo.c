#include "types.h"
#include "dolphin/gxcolor.h"
#include "game/grcoursespline.h"
#include "game/dbmap.h"
#include "game/dbtext.h"
#include "game/plclearchecker.h"
#include "game/grglobal.h"

void dbMapInfoPrint(s32 w)
{
    CoursePos info;
    u8 v;
    DbMap* p;
    GrGlobal* g = grGlobalP;

    if (g->disp_info) {
        plGetCoursePos(0, &info);
        dbEraseAllText((DbgWin*)w);
        dbSetCursor((DbgWin*)w, 0, 0);
        if (info.id == -1) {
            info.t = 0.0f;
            info.rate = 0.0f;
        }
        v = g->disp_preset;
        p = &dbMap;
        dbPutString((DbgWin*)w, "%2d : %1.3f %2d %1.3f : %5d", v + 1, info.rate, info.id, info.t, p->selFace, v);
    }
}

void dbMapInfoInit(void)
{
    DbgWin* m;

    m = dbCreateTextWindow(0, 5, 5, 0x1E, 1, dbMapInfoPrint);
    dbMap.infoWin = m;
    if (m != NULL) {
        GXColor c1 = { 0xC0, 0x80, 0xFF, 0x80 };
        GXColor c2 = { 0x40, 0x00, 0xC0, 0xFF };
        m->flags &= ~0x10;
        dbSetBGColor(m, c1);
        dbSetTextColor(m, c2);
        dbSetCellSize(m, 12.0f, 16.0f);
        m->flags |= 0x40;
        m->flags |= 0x80;
    }
}

void dbMapInfoInput(s32 port)
{
}

void dbMapInfoUpdateVisible(void)
{
    DbgWin* f = dbMap.infoWin;
    if (!grGlobalP->disp_info) {
        f->flags |= 0x40;
        f->flags |= 0x80;
    } else {
        f->flags &= ~0x40;
        f->flags &= ~0x80;
    }
}
