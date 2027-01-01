#include "types.h"
#include "msl/string.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/vcwork.h"
#include "game/lbdebug.h"
#include "game/machine.h"
#include "game/dbtext.h"
#include "game/dbmenu.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"

u8 dbMachineDrawCycleAFlags[6] = { 0x01, 0x09, 0x08, 0x21, 0x20, 0x00 };

void dbMachineDrawCycleA(HSD_GObj* gobj, u8 idx) {
    VcWork* d = gobj->user_data;
    d->dbg_draw_flags &= ~0x29;
    d->dbg_draw_flags |= dbMachineDrawCycleAFlags[idx];
    dbWeaponSetDrawFlags(gobj, d->dbg_draw_flags);
}

u16 dbMachineDrawCycleBFlags[] = { 0, 384, 64, 2, 4, 6, 16, 0 };

void dbMachineDrawCycleB(HSD_GObj* gobj, u8 idx) {
    VcWork* d = gobj->user_data;
    d->dbg_draw_flags &= ~0x1D6;
    d->dbg_draw_flags |= dbMachineDrawCycleBFlags[idx];
    vcUpdateShadowActive(d);
    dbWeaponSetDrawFlags(gobj, d->dbg_draw_flags);
}

s32 dbMachineDrawAxes(HSD_GObj* gobj, u32 pass) {
    VcWork* d = gobj->user_data;
    return dbDrawAxes(pass, &d->pos, &d->forward, &d->up);
}

s32 dbMachineDrawVelocity(HSD_GObj* gobj, s32 pass) {
    VcWork* d = gobj->user_data;
    return dbDrawVelocity(pass, &d->pos, &d->vel);
}

/* dbMachineInfoInit's pool slots stay named: written as the GXColor initializer { 0, 0, 0, 0xFF } they pool right but its two
 * colour copies swap stack slots. */
GXColor var_dbMachineSpeedGraphColors[] = {
    { 255, 0, 0, 255 },
    { 0, 0, 255, 255 },
    { 255, 255, 0, 255 },
    { 0, 255, 0, 255 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
};
LbDbgInfoWin dbMachineInfo;

void dbMachineInfoPrint(struct DbgWin* menu) {
    HSD_GObj* g;
    Vec2 pos;
    LbDbgInfoTable* tbl;
    VcWork* ud;
    PlBlk24 stats;
    PlBlk24 bonus;
    s32 i;
    s32 j;

    dbEraseAllText(menu);
    dbSetCursor(menu, 0, 0);
    tbl = dbGetMachineInfoTables()[dbMachineInfo.lvl];
    for (i = 0; i < tbl->count; i++) {
        LbDbgInfoEntry* e = &tbl->entries[i];
        dbSetCursorColumn(menu, e->space);
        dbPutString(menu, "%s", e->str);
    }
    for (g = HSD_GObjPLinkHead[9]; g != NULL; g = g->next) {
        ud = g->user_data;
        dbPutString(menu, "\n");
        switch (dbMachineInfo.lvl) {
        case 0: {
            DbNameTable* a;
            DbNameTable* b;
            DbNameTable* c;
            char* s;

            dbSetCursorColumn(menu, tbl->entries[0].space);
            dbPutString(menu, "%d", MachineGObj_GetRiderPly(ud->gobj));
            a = dbGetMachineStateNames();
            b = dbGetMachineActionNames();
            c = dbGetMachineMotionNames();
            if (ud->state < 8) {
                s = a->common[ud->state];
            } else {
                s = a->kind[ud->kind][ud->state - 8];
            }
            dbSetCursorColumn(menu, tbl->entries[1].space);
            dbPutString(menu, "%s", s);
            if (ud->motion.id == -1) {
                s = NULL;
            } else if (ud->motion.id < 0x55) {
                s = c->common[ud->motion.id];
            } else {
                s = c->kind[ud->kind][ud->motion.id - 0x55];
            }
            if (s != NULL) {
                dbSetCursorColumn(menu, tbl->entries[2].space);
                dbPutString(menu, "%s", s);
                dbSetCursorColumn(menu, tbl->entries[3].space);
                dbPutString(menu, "%03.1f", ud->motion.frame);
            }
            if (ud->action < 0xE) {
                s = b->common[ud->action];
            } else {
                s = b->kind[ud->kind][ud->action - 0xE];
            }
            dbSetCursorColumn(menu, tbl->entries[4].space);
            dbPutString(menu, "%s", s);
            if (ud->motion2.id == -1) {
                s = NULL;
            } else if (ud->motion2.id < 0x55) {
                s = c->common[ud->motion2.id];
            } else {
                s = c->kind[ud->kind][ud->motion2.id - 0x55];
            }
            if (s != NULL) {
                dbSetCursorColumn(menu, tbl->entries[5].space);
                dbPutString(menu, "%s", s);
                dbSetCursorColumn(menu, tbl->entries[6].space);
                dbPutString(menu, "%03.1f", ud->motion2.frame);
            }
            break;
        }
        case 1:
            dbSetCursorColumn(menu, tbl->entries[0].space);
            dbPutString(menu, "%d", MachineGObj_GetRiderPly(ud->gobj));
            dbSetCursorColumn(menu, tbl->entries[1].space);
            dbPutString(menu, "%d", ud->colanim.s[0].id);
            dbSetCursorColumn(menu, tbl->entries[2].space);
            dbPutString(menu, "%d", ud->colanim.s[0].prio);
            dbSetCursorColumn(menu, tbl->entries[3].space);
            dbPutString(menu, "%d", ud->colanim.s[1].id);
            dbSetCursorColumn(menu, tbl->entries[4].space);
            dbPutString(menu, "%d", ud->colanim.s[1].prio);
            dbSetCursorColumn(menu, tbl->entries[5].space);
            dbPutString(menu, "%d", ud->colanim.s[2].id);
            dbSetCursorColumn(menu, tbl->entries[6].space);
            dbPutString(menu, "%d", ud->colanim.s[2].prio);
            break;
        case 2:
            dbSetCursorColumn(menu, tbl->entries[0].space);
            dbPutString(menu, "%d", MachineGObj_GetRiderPly(ud->gobj));
            for (j = 0; j < 6; j++) {
                dbSetCursorColumn(menu, tbl->entries[j + 1].space);
                dbPutString(menu, "%03.2f", (&ud->slip)[j]);
            }
            break;
        case 3: {
            s32 n;
            f32 f;

            dbSetCursorColumn(menu, tbl->entries[0].space);
            dbPutString(menu, "%d", MachineGObj_GetRiderPly(ud->gobj));
            if (!ud->on_rail) {
                f = 0.0f;
                n = -1;
            } else {
                n = ud->mv.rail.rail_id;
                f = ud->mv.rail.param;
            }
            dbSetCursorColumn(menu, tbl->entries[1].space);
            dbPutString(menu, "%d", n);
            dbSetCursorColumn(menu, tbl->entries[2].space);
            dbPutString(menu, "%f", f);
            break;
        }
        case 4: {
            s32 kind;
            s32 k;
            s32 m;
            kind = MachineGObj_GetRiderPly(g);
            dbSetCursorColumn(menu, tbl->entries[0].space);
            dbPutString(menu, "%d", kind);
            MachineGObj_GetStats(g, &stats);
            MachineGObj_GetStatBonus(g, &bonus);
            for (k = 0; k < 9; k++) {
                dbSetCursorColumn(menu, tbl->entries[k + 1].space);
                dbPutString(menu, "%2.1f", stats.a[k] + bonus.a[k]);
            }
            if (kind != 5) {
                f32 t = 0.0f;
                pos.x = t;
                dbSetPointSize(1.0f);
                for (m = 0; m < 600; m++) {
                    f32 dt = MachineGObj_CalcGroundAccel(g, t);
                    pos.y = 400.0f - 100.0f * t;
                    dbDrawPoint(&pos, &var_dbMachineSpeedGraphColors[kind]);
                    t += dt;
                    pos.x += 1.0f;
                }
            }
            break;
        }
        }
    }
}

void dbMachineInfoNextLevel(void) {
    dbMachineInfo.lvl++;
    if (dbMachineInfo.lvl >= 5) {
        dbMachineInfo.lvl = -1;
    }
    if (dbMachineInfo.lvl == -1) {
        dbMachineInfo.win->flags |= 0x40;
        dbMachineInfo.win->flags |= 0x80;
    } else {
        dbMachineInfo.win->flags &= ~0x40;
        dbMachineInfo.win->flags &= ~0x80;
    }
}

void fn_8008108C(void) {
}

static inline void setupWindow(DbgWin* menu) {
    GXColor bg = { 0, 0, 0, 0 };
    GXColor text = { 0, 0, 0, 255 };

    menu->flags &= ~0x10;
    dbSetBGColor(dbMachineInfo.win, bg);
    dbSetTextColor(dbMachineInfo.win, text);
    dbSetCellSize(dbMachineInfo.win, 9.0f, 12.0f);
}

void dbMachineInfoInit(void) {
    DbgWin* menu;

    dbMachineInfo.lvl = -1;
    menu = dbCreateTextWindow(0, 0x14, 0x8C, 0x46, 0x18, dbMachineInfoPrint);
    dbMachineInfo.win = menu;
    if (menu != NULL) {
        setupWindow(menu);
        dbMachineInfo.win->flags |= 0x40;
        dbMachineInfo.win->flags |= 0x80;
    }
}

void dbSpawnMachine(s32 player, s32 kind) {
    Vec3 pos;
    Vec3 b;
    Vec3 a;

    plGetForwardAndUpVector(player, &b, &a);
    plGetPosition(player, &pos);
    vcGeneratorCreateMachine(kind, &pos, &b, &a, -1, -1, 0, 1.0f);
}

void dbCopyMachineKindNames(void* dst) {
    memcpy(dst, dbGetMachineKindNames(), 0x68);
}

void dbMachineStartLegendaryAssembly(HSD_GObj* gobj, s32 machine, s32 player) {
    vcStartLegendaryAssembly(gobj->user_data, machine, player);
}
