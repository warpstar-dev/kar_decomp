#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/dbcamera.h"
#include "game/rider.h"
#include "game/lbdebug.h"
#include "game/rdwork.h"
#include "game/dbtext.h"
#include "game/plstats.h"
#include "game/machine.h"

void dbRiderToggleFreeMove(HSD_GObj* gobj) {
    u8* d = gobj->user_data;
    if (RiderGObj_ToggleFreeMove(gobj) != 0) {
        dbCameraStartFree(d[9]);
    } else {
        dbCameraStop(d[9]);
    }
}

u8 dbRiderDrawCycleAFlags[6] = { 0x01, 0x09, 0x08, 0x21, 0x20, 0x00 };

void dbRiderDrawCycleA(HSD_GObj* gobj) {
    RdWork* d = gobj->user_data;
    d->draw_cycle_a++;
    if (d->draw_cycle_a >= 6) {
        d->draw_cycle_a = 0;
    }
    d->dbg_draw_flags &= ~0x29;
    d->dbg_draw_flags |= dbRiderDrawCycleAFlags[d->draw_cycle_a];
    if (RiderGObj_IsOnMachine(gobj) != 0) {
        dbMachineDrawCycleA(d->machine_gobj, d->draw_cycle_a);
    }
    dbWeaponSetDrawFlags(gobj, d->dbg_draw_flags);
}

u16 dbRiderDrawCycleBFlags[] = { 0, 384, 64, 2, 4, 6, 16, 0 };

void dbRiderDrawCycleB(HSD_GObj* gobj) {
    RdWork* d = gobj->user_data;
    d->draw_cycle_b++;
    if (d->draw_cycle_b >= 14) {
        d->draw_cycle_b = 0;
    }
    d->dbg_draw_flags &= ~0x1D6;
    d->dbg_draw_flags |= dbRiderDrawCycleBFlags[d->draw_cycle_b];
    if (RiderGObj_IsOnMachine(gobj) != 0) {
        dbMachineDrawCycleB(d->machine_gobj, d->draw_cycle_b);
    } else {
        Rider_UpdateShadowActive(d);
    }
    dbWeaponSetDrawFlags(gobj, d->dbg_draw_flags);
}

s32 dbRiderDrawAxes(HSD_GObj* gobj, u32 pass) {
    RdWork* d = gobj->user_data;
    return dbDrawAxes(pass, &d->pos, &d->forward, &d->up);
}

static LbDbgInfoWin dbRiderInfo;

s32 dbRiderDrawVelocity(HSD_GObj* gobj, s32 pass) {
    Vec3 v;
    f32 scale = 3.0f;
    RdWork* d = gobj->user_data;
    v.x = d->vel.x * scale;
    v.y = d->vel.y * scale;
    v.z = d->vel.z * scale;
    return dbDrawVelocity(pass, &d->pos, &v);
}

s32 dbRiderDrawInhaleAxes(HSD_GObj* gobj, s32 pass) {
    RdWork* d = gobj->user_data;
    return dbDrawAxes(pass, &d->center, &d->kv.kirby.draw.basis[0], &d->kv.kirby.draw.basis[1]);
}

s32 dbRiderDrawStickDir(HSD_GObj* gobj, s32 pass) {
    Vec3 v;
    RdWork* d = gobj->user_data;
    f32 len = PSVECMag(&d->mv.co.last_stick_dir);
    if (len) {
        v.x = d->mv.co.last_stick_dir.x * (1.0f / len);
        v.y = d->mv.co.last_stick_dir.y * (1.0f / len);
        v.z = d->mv.co.last_stick_dir.z * (1.0f / len);
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
    return dbDrawDirection(pass, &d->pos, &v);
}

void dbRiderInfoPrintRider(RdWork* p, HSD_GObj* gobj, struct DbgWin* con, LbDbgInfoTable* l)
{
    s32 k;
    dbPutString(con, "\n");
    switch (dbRiderInfo.lvl) {
    case 0: {
        DbNameTable* a;
        DbNameTable* b;
        char* name;
        Vec3 v;
        dbSetCursorColumn(con, l->entries[0].space);
        dbPutString(con, "%d", p->player);
        a = dbGetRiderStateNames();
        b = dbGetRiderMotionNames();
        k = p->state;
        if (k < 0x1D) {
            name = a->common[k];
        } else {
            name = a->kind[p->kind][k - 0x1D];
        }
        dbSetCursorColumn(con, l->entries[1].space);
        dbPutString(con, "%s", name);
        if (p->motion_id == -1) {
            name = NULL;
        } else if (p->motion_id < 100) {
            name = b->common[p->motion_id];
        } else {
            name = b->kind[p->kind][p->motion_id - 100];
        }
        if (name) {
            dbSetCursorColumn(con, l->entries[2].space);
            dbPutString(con, "%s", name);
            dbSetCursorColumn(con, l->entries[3].space);
            dbPutString(con, "%03.2f", p->anim_frame);
        }
        v = p->vel;
        v.y = 0.0f;
        dbSetCursorColumn(con, l->entries[4].space);
        dbPutString(con, "%03.2f", PSVECMag(&v) / 0.0405f);
        if (RiderGObj_IsOnMachine(gobj) == 0) {
            dbSetCursorColumn(con, l->entries[5].space);
            dbPutString(con, " %s%s%s%s",
                           p->mv.co.flying ? "FY" : "-",
                           p->mv.co.jumping ? "JP" : "-",
                           p->mv.co.landing ? "LG" : "-",
                           p->mv.co.falling ? "FL" : "-");
        }
        break;
    }
    case 1:
        dbSetCursorColumn(con, l->entries[0].space);
        dbPutString(con, "%d", p->player);
        dbSetCursorColumn(con, l->entries[1].space);
        dbPutString(con, "%d", p->colanim.s[0].id);
        dbSetCursorColumn(con, l->entries[2].space);
        dbPutString(con, "%d", p->colanim.s[0].prio);
        dbSetCursorColumn(con, l->entries[3].space);
        dbPutString(con, "%d", p->colanim.s[1].id);
        dbSetCursorColumn(con, l->entries[4].space);
        dbPutString(con, "%d", p->colanim.s[1].prio);
        break;
    case 4: {
        u8 id = p->player;
        PlBlk24 stats;
        PlBlk24 bonus;
        s32 i;
        dbSetCursorColumn(con, l->entries[0].space);
        dbPutString(con, "%d", id);
        if (p->machine_gobj) {
            MachineGObj_GetStats(p->machine_gobj, &stats);
            MachineGObj_GetStatBonus(p->machine_gobj, &bonus);
        } else {
            RiderGObj_GetStats(gobj, &stats);
            bonus.a[0] = 0.0f;
            bonus.a[1] = 0.0f;
            bonus.a[2] = 0.0f;
            bonus.a[3] = 0.0f;
            bonus.a[4] = 0.0f;
            bonus.a[5] = 0.0f;
            bonus.a[6] = 0.0f;
            bonus.a[7] = 0.0f;
            bonus.a[8] = 0.0f;
        }
        for (i = 0; i < 9; i++) {
            dbSetCursorColumn(con, l->entries[i + 1].space);
            dbPutString(con, "%2.1f", stats.a[i] + bonus.a[i]);
        }
        break;
    }
    }
}

void dbRiderInfoPrint(struct DbgWin* menu) {
    LbDbgInfoTable* tbl;
    HSD_GObj* g;
    s32 i;

    dbEraseAllText(menu);
    dbSetCursor(menu, 0, 0);
    tbl = dbGetRiderInfoTables()[dbRiderInfo.lvl];
    for (i = 0; i < tbl->count; i++) {
        LbDbgInfoEntry* e = &tbl->entries[i];
        dbSetCursorColumn(menu, e->space);
        dbPutString(menu, "%s", e->str);
    }
    for (g = HSD_GObjPLinkHead[10]; g != NULL; g = g->next) {
        dbRiderInfoPrintRider(g->user_data, g, menu, tbl);
    }
    for (g = HSD_GObjPLinkHead[32]; g != NULL; g = g->next) {
        if (HSD_GObjGetId(g) == 0x11 && ((RdWork*)g->user_data)->in_visual_scene) {
            dbRiderInfoPrintRider(g->user_data, g, menu, tbl);
        }
    }
}

void dbRiderInfoInput(s32 port) {
    if ((db_ButtonsDown(port) & 0x20) && ((u32)db_ButtonsPressed(port) & 1)) {
        dbRiderInfo.lvl++;
        if (dbRiderInfo.lvl >= 5) {
            dbRiderInfo.lvl = -1;
        }
        if (dbRiderInfo.lvl == -1) {
            dbRiderInfo.win->flags |= 0x40;
            dbRiderInfo.win->flags |= 0x80;
        } else {
            dbRiderInfo.win->flags &= ~0x40;
            dbRiderInfo.win->flags &= ~0x80;
        }
        dbMachineInfoNextLevel();
    }
}

void fn_dbRiderInfoUpdate(void) {
}

static inline void setupWindow(DbgWin* menu) {
    GXColor bg = { 0, 0, 0, 0 };
    GXColor text = { 0, 0, 0, 255 };

    menu->flags &= ~0x10;
    dbSetBGColor(dbRiderInfo.win, bg);
    dbSetTextColor(dbRiderInfo.win, text);
    dbSetCellSize(dbRiderInfo.win, 9.0f, 12.0f);
}

void dbRiderInfoInit(void) {
    DbgWin* menu;

    dbRiderInfo.lvl = -1;
    menu = dbCreateTextWindow(0, 0x14, 0x28, 0x46, 6, dbRiderInfoPrint);
    dbRiderInfo.win = menu;
    if (menu != NULL) {
        setupWindow(menu);
        dbRiderInfo.win->flags |= 0x40;
        dbRiderInfo.win->flags |= 0x80;
    }
}

void dbRiderStartCopyShuffle(HSD_GObj* gobj) {
    Rider_StartCopyShuffle(gobj->user_data);
}
