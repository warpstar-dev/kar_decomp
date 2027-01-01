#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/archive.h"
#include "sysdolphin/baselib/particle.h"
#include "game/lbarchive.h"
#include "game/dbeffect.h"
#include "game/efglobal.h"
#include "game/efrequest.h"
#include "msl/string.h"
#include "game/lbdebug.h"
#include "game/dbtext.h"
#include "game/plwork.h"
#include "game/lbnet.h"
#include "game/plclearchecker.h"
#include "game/efdata.h"
#include "game/dbcamera.h"

static DbEffect dbEffect;

/* the effect debug menu: dbEffectInit, dbEffectInput, dbEffectPrint */

static char* var_dbEffectModeNames[10] = {
    "pos     ", "pos 000 ", "pos sc10", "jobj_d  ", "jobj_s  ",
    "AppT    ", "AppTR   ", "AppTRS  ", "AppTSc10", "AppTUF  ",
};

static inline void sortEntries(DbEffectData** ptbl) {
    s32 i;
    s32 j;
    s32 ja;
    s32 lo;
    s32 jlo;
    s32 a;
    s32 hi;
    DbEffectEntry tmp;
    s32 jhi;

    for (i = 0; i < (*ptbl)->count - 1; i++) {
        a = (s32)(*ptbl)->data[i].bank;
        lo = (*ptbl)->data[i].id % 10000;
        hi = (*ptbl)->data[i].id / 10000;
        for (j = i + 1; j < (*ptbl)->count; j++) {
            ja = (s32)(*ptbl)->data[j].bank;
            jlo = (*ptbl)->data[j].id % 10000;
            jhi = (*ptbl)->data[j].id / 10000;
            if (hi > jhi || (hi == jhi && a > ja) || (hi == jhi && a == ja && lo > jlo)) {
                tmp = (*ptbl)->data[i];
                (*ptbl)->data[i] = (*ptbl)->data[j];
                (*ptbl)->data[j] = tmp;
                a = ja;
                lo = jlo;
                hi = jhi;
            }
        }
    }
}

void dbEffectInit(void) {
    DbEffect* st = &dbEffect;
    DbEffectData** ptbl;
    HSD_Archive* arch;

    st->active = 0;
    st->menu = NULL;
    st->sel = 0;
    st->mode = 0;
    st->sortKey = 1;
    st->holdTimer = 0;
    st->handle = 0;
    st->data = NULL;
    ptbl = &st->data;
    if (st->data == NULL) {
        lbArchive_LoadGameFile(&arch, "EfDebug.dat");
        if (arch != NULL) {
            lbArchive_LoadSections(arch, ptbl, "dbEffectData", NULL);
        }
        sortEntries(ptbl);
    }
    dbEffectCreateWindow();
}

#define G dbEffect

static inline void sortByKey(DbEffect* info2)
{
    s32 i;
    s32 j;
    DbEffectEntry tmpA;

    for (i = 0; i < info2->data->count - 1; i++) {
        s32 rA = info2->data->data[i].id % 10000;
        s32 idA = (s32)info2->data->data[i].bank;
        s32 qA = info2->data->data[i].id / 10000;
        for (j = i + 1; j < info2->data->count; j++) {
            s32 rB = info2->data->data[j].id % 10000;
            s32 idB = (s32)info2->data->data[j].bank;
            s32 qB = info2->data->data[j].id / 10000;
            if (qA > qB || (qA == qB && idA > idB) || (qA == qB && idA == idB && rA > rB)) {
                tmpA = info2->data->data[i];
                info2->data->data[i] = info2->data->data[j];
                info2->data->data[j] = tmpA;
                idA = idB;
                rA = rB;
                qA = qB;
            }
        }
    }
}

static inline void sortByName(DbEffect* info2)
{
    s32 i;
    s32 j;
    DbEffectEntry tmp;

    for (i = 0; i < info2->data->count - 1; i++) {
        for (j = i + 1; j < info2->data->count; j++) {
            if ((s32)strcmp(info2->data->data[i].name, info2->data->data[j].name) > 0) {
                tmp = info2->data->data[i];
                info2->data->data[i] = info2->data->data[j];
                info2->data->data[j] = tmp;
            }
        }
    }
}

static inline void findCur(DbEffect* p, s32 cur)
{
    for (p->sel = 0; p->sel < p->data->count; p->sel++) {
        if (cur == p->data->data[p->sel].id) {
            return;
        }
    }
}

void dbEffectInput(s32 port)
{
    s32 trig;
    s32 rep;
    s32 btn;
    s32 cur;
    s32 i;
    s32 j;
    DbEffectEntry tmpA;
    DbEffectEntry tmp;
    DbEffect* info;

    if (dbIsModeEffect()) {
        trig = db_ButtonsPressed(port);
        rep = db_ButtonsRepeat(port);
        btn = db_ButtonsDown(port);
        info = &G;
        if (info->active == 0) {
            info->active = 1;
            if (info->menu != NULL) {
                info->menu->flags &= ~0x40;
                info->menu->flags &= ~0x80;
            }
        }
        if (btn & 0x40) {
            if (trig & 0x400) {
                if (efIsModelHidden() && efIsPtclHidden()) {
                    efSetModelHidden(0);
                    efSetPtclHidden(0);
                } else if (efIsModelHidden()) {
                    efSetModelHidden(0);
                    efSetPtclHidden(1);
                } else {
                    efSetModelHidden(1);
                }
            }
            if (btn & 0x200) {
                DbEffect* const info2 = &G;
                if (info2->holdTimer < 60 && ++info2->holdTimer == 60) {
                    cur = info2->data->data[info2->sel].id;
                    info2->sortKey = !info2->sortKey;
                    if (info2->sortKey) {
                        sortByKey(info2);
                    } else {
                        sortByName(info2);
                    }
                    findCur(info2, cur);
                    if (info2->sel == info2->data->count) {
                        info2->sel = 0;
                    }
                }
            } else {
                G.holdTimer = 0;
            }
            if (trig & 0x10000) {
                DbEffect* const p = &G;
                s32 id = (s32)p->data->data[p->sel].bank;
                s32 q = p->data->data[p->sel].id / 10000;
                while (id == (s32)p->data->data[p->sel].bank && q == p->data->data[p->sel].id / 10000) {
                    if (++p->sel == p->data->count) {
                        p->sel = 0;
                    }
                }
            } else if (trig & 0x20000) {
                DbEffect* const p = &G;
                s32 id = (s32)p->data->data[p->sel].bank;
                s32 q = p->data->data[p->sel].id / 10000;
                while (id == (s32)p->data->data[p->sel].bank && q == p->data->data[p->sel].id / 10000) {
                    if (--p->sel < 0) {
                        p->sel = p->data->count - 1;
                    }
                }
            }
            if (rep & 0x8) {
                if (++G.sel == G.data->count) {
                    G.sel = 0;
                    return;
                }
            }
            if (rep & 0x4) {
                if (--G.sel < 0) {
                    G.sel = G.data->count - 1;
                    return;
                }
            }
            if (trig & 0x2) {
                if (++G.mode == 10u) {
                    G.mode = 0;
                    return;
                }
            }
            if (trig & 0x1) {
                if (--G.mode < 0) {
                    G.mode = 9;
                    return;
                }
            }
            if (trig & 0x200) {
                efKillGroup(1);
            } else if (trig & 0x100) {
                DbEffect* const p = &G;
                s32 idx = p->sel;
                s32 value = p->data->data[idx].id;
                u64 r;
                struct HSD_GObj* obj;
                s32 s;
                if (value != -1) {
                    r = 0;
                    s = plGetFromControllerIndex(port);
                    if (s != 5) {
                        obj = plGetRiderGObj(s);
                    } else {
                        obj = NULL;
                    }
                    if (obj == NULL) {
                        for (i = 0; i < 5; i++) {
                            if ((obj = plGetRiderGObj(i)) != NULL) {
                                break;
                            }
                        }
                    }
                    if (value / 10000 < 24) {
                        switch (G.mode) {
                        case 0:
                            r = efRequest(obj, value, 1, 0x3E9);
                            break;
                        case 1:
                            r = efRequest(obj, value, 1, 0x3EA);
                            break;
                        case 2:
                            r = efRequest(obj, value, 1, 0x3EB);
                            break;
                        case 3:
                            r = efRequest(obj, value, 1, 0x3ED);
                            break;
                        case 4:
                            r = efRequest(obj, value, 1, 0x3EC);
                            break;
                        case 5:
                            r = efRequest(obj, value, 1, 0x3EE);
                            break;
                        case 6:
                            r = efRequest(obj, value, 1, 0x3EF);
                            break;
                        case 7:
                            r = efRequest(obj, value, 1, 0x3F0);
                            break;
                        case 8:
                            efRequest(obj, value, 1, 0x3F1);
                        case 9:
                            r = efRequest(obj, value, 1, 0x3F2);
                            break;
                        }
                    } else if (p->data->data[idx].callback != NULL) {
                        r = efRequest(obj, value, 1, 1, p->data->data[idx].callback);
                    } else {
                        r = efRequest(obj, value, 1, 0x3E8);
                    }
                    G.handle = r;
                }
            }
        }
    } else {
        DbEffect* p = &G;
        if (p->active != 0) {
            p->active = 0;
            if (p->menu != NULL) {
                p->menu->flags |= 0x40;
                p->menu->flags |= 0x80;
            }
        }
    }
}

extern u16 numGenerators;
extern u16 numAppSRT;
static char* var_dbEffectNoModeName = "------";

void dbEffectPrint(DbgWin* menu)
{
    DbEffect* g = &G;
    s32 val = g->data->data[g->sel].id;
    s32 kind = val / 10000;
    s32 a, b, c, e, f, d, h;
    s32 n;
    char* name;

    dbEraseAllText(menu);
    dbSetCursor(menu, 0, 0);
    dbPutString(menu, "effect");
    dbSetCursor(menu, 1, 1);
    if (kind >= 0 && kind < 0x18) {
        name = var_dbEffectModeNames[G.mode];
    } else {
        name = var_dbEffectNoModeName;
    }
    dbPutString(menu, "%s ", name);
    dbPutString(menu, "%8s ", g->data->data[g->sel].bank);
    if (G.sortKey != 0) {
        dbPutString(menu, "%06d %s", val, g->data->data[g->sel].name);
    } else {
        dbPutString(menu, "%s %06d", g->data->data[g->sel].name, val);
    }
    if (efIsModelHidden() && efIsPtclHidden()) {
        dbSetCursor(menu, 1, 2);
        dbPutString(menu, "all disp off");
    } else if (efIsModelHidden()) {
        dbSetCursor(menu, 1, 2);
        dbPutString(menu, "model disp off");
    } else if (efIsPtclHidden()) {
        dbSetCursor(menu, 1, 2);
        dbPutString(menu, "ptcl disp off");
    }
    dbSetCursor(menu, 0x10, 2);
    g = &G;
    if (efIsEffectKeyActive(g->handle)) {
        dbPutString(menu, "(exist)");
    }
    if (efIsKeyAlive(g->handle)) {
        dbPutString(menu, "(life)");
    }
    e = numParticles;
    f = numGenerators;
    a = efGlobal.gobj_data_alloc.used;
    b = efGlobal.obj_alloc.used;
    c = efGlobal.alt_obj_alloc.used;
    d = numAppSRT;
    h = efGlobal.group_count;
    n = 0;
    if (a > 9) {
        n++;
    }
    if (a > 99) {
        n++;
    }
    if (a > 999) {
        n++;
    }
    if (b > 9) {
        n++;
    }
    if (b > 99) {
        n++;
    }
    if (b > 999) {
        n++;
    }
    if (c > 9) {
        n++;
    }
    if (c > 99) {
        n++;
    }
    if (c > 999) {
        n++;
    }
    if (e > 9) {
        n++;
    }
    if (e > 99) {
        n++;
    }
    if (e > 999) {
        n++;
    }
    if (f > 9) {
        n++;
    }
    if (f > 99) {
        n++;
    }
    if (f > 999) {
        n++;
    }
    if (d > 9) {
        n++;
    }
    if (d > 99) {
        n++;
    }
    if (d > 999) {
        n++;
    }
    if (h > 9) {
        n++;
    }
    if (h > 99) {
        n++;
    }
    if (h > 999) {
        n++;
    }
    dbSetCursor(menu, 0x2A - n, 2);
    dbPutString(menu, "gr%d u%d e%d s%d p%d g%d a%d", h, a, b, c, e, f, d);
}

void dbEffectCreateWindow(void) {
    GXColor fg = {0,0,0,0x80};
    GXColor bg = {0xff,0xff,0xff,0xff};
    DbgWin* menu;

    if (dbEffect.menu == NULL) {
        menu = dbCreateTextWindow(0, 0, 0x14, 0x40, 3, dbEffectPrint);
        dbEffect.menu = menu;
        if (menu != NULL) {
            menu->flags &= ~0x10;
            dbSetBGColor(dbEffect.menu, fg);
            dbSetTextColor(dbEffect.menu, bg);
            dbSetCellSize(dbEffect.menu, 10.0f, 14.0f);
            dbEffect.menu->flags |= 0x40;
            dbEffect.menu->flags |= 0x80;
        }
    }
}
