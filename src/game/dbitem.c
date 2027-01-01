#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "msl/string.h"
#include "game/dbtext.h"
#include "game/lbdebug.h"
#include "game/lbvector.h"
#include "game/itwork.h"
#include "game/stage.h"
#include "game/grlib.h"
#include "game/itdata.h"
#include "game/greventgenerator.h"
#include "game/itmap.h"
#include "game/grboxgenerator.h"
#include "game/lbnet.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"
#include "game/cmlib.h"

static LbDbgItemState lbDbgItemState;

u8 dbItemDrawCycleA[8] = { 1, 9, 8, 33, 32, 0, 0, 0 };
u8 dbItemDrawCycleB[8] = { 0, 64, 2, 4, 6, 16, 0, 0 };
GXColor dbItemWindowBGColor = { 0, 0, 0, 128 };
GXColor dbItemWindowTextColor = { 255, 255, 255, 255 };

static inline void setupWindow(DbgWin* menu) {
    menu->flags &= ~0x10;
    dbSetBGColor(lbDbgItemState.obj, dbItemWindowBGColor);
    dbSetTextColor(lbDbgItemState.obj, dbItemWindowTextColor);
    dbSetCellSize(lbDbgItemState.obj, 12.0f, 16.0f);
}

void dbItemInit(void) {
    LbDbgItemState* s = &lbDbgItemState;
    DbgWin* menu;

    s->dbg_draw_flags.byte = 0;
    s->shown = 0;
    s->prev_kind = -1;
    s->kind = 0;
    s->draw_cycle_a = 0;
    s->x31 = 0;
    s->draw_cycle_b = 0;
    s->dbg_draw_flags.bits.model = 1;
    s->print_req = 0;
    s->var_variant = 0;
    s->sel[0] = 0;
    memset(&s->sel[1], 0, 0x14);
    lbDbgItemState.obj = NULL;
    menu = dbCreateTextWindow(0, 0, 0x14, 0x14, 1, NULL);
    lbDbgItemState.obj = menu;
    if (menu != NULL) {
        setupWindow(menu);
        lbDbgItemState.obj->flags |= 0x40;
        lbDbgItemState.obj->flags |= 0x80;
    }
}

void dbItemPrint(void) {
    LbDbgItemState* p = &lbDbgItemState;
    char** names;
    s32 len;
    s32 pad;

    if (p->obj == NULL) {
        return;
    }
    if (p->kind == p->prev_kind && p->print_req == 0) {
        return;
    }
    names = dbGetItemNames();
    dbEraseAllText(p->obj);
    dbSetCursor(p->obj, 0, 0);
    if (lbDbgItemState.sel[0] == 0) {
        if (lbDbgItemState.print_req == 2) {
            dbPutString(p->obj, "Data not Loaded");
        } else {
            len = strlen(names[p->kind]);
            pad = 0x11 - len;
            dbPutString(p->obj, "%s", names[p->kind]);
            if (pad > 0) {
                dbSetCursor(p->obj, len + pad, 0);
                switch (lbDbgItemState.var_variant) {
                case 0:
                    dbPutString(p->obj, "--");
                    break;
                case 1:
                    dbPutString(p->obj, "G");
                    break;
                case 2:
                    dbPutString(p->obj, "GM");
                    break;
                case 3:
                    dbPutString(p->obj, "A");
                    break;
                case 4:
                    dbPutString(p->obj, "AM");
                    break;
                case 5:
                    dbPutString(p->obj, "Y");
                    break;
                }
            }
            lbDbgItemState.print_req = 0;
        }
    } else {
        switch (lbDbgItemState.sel[0]) {
        case 1:
            dbPutString(p->obj, "EVT: Gene");
            break;
        case 2:
            dbPutString(p->obj, "EVT: Patimon");
            break;
        case 3:
            dbPutString(p->obj, "EVT: Bound");
            break;
        case 4:
            dbPutString(p->obj, "EVT: Contents");
            break;
        }
        if (lbDbgItemState.sel[lbDbgItemState.sel[0]]) {
            dbSetCursor(p->obj, 0x11, 0);
            dbPutString(p->obj, "ON");
        } else {
            dbSetCursor(p->obj, 0x10, 0);
            dbPutString(p->obj, "OFF");
        }
        lbDbgItemState.print_req = 0;
    }
    p->prev_kind = p->kind;
}

static inline void setKind(ItemSpawn* s)
{
    switch (s->kind) {
    case 0:
        s->gene_group = 0;
        s->drop_tier = HSD_Randi(3);
        break;
    case 1:
        s->gene_group = 1;
        s->drop_tier = HSD_Randi(3);
        break;
    case 2:
        s->gene_group = 2;
        s->drop_tier = HSD_Randi(3);
        break;
    default:
        s->gene_group = -1;
        s->drop_tier = -1;
        break;
    }
}

static inline void setColor(ItemSpawn* s)
{
    switch (lbDbgItemState.var_variant) {
    case 1:
        s->is_airborne = 0;
        s->coll_kind = 2;
        break;
    case 2:
        s->is_airborne = 0;
        s->coll_kind = 1;
        break;
    case 3:
        s->is_airborne = 1;
        s->coll_kind = 2;
        break;
    case 4:
        s->is_airborne = 1;
        s->coll_kind = 1;
        break;
    case 5:
        s->is_airborne = 1;
        s->coll_kind = 3;
        break;
    default:
        s->is_airborne = -1;
        s->coll_kind = 0;
        break;
    }
}

/* The four spawn keys of the item debug menu (no event selected): spawn at the start position, in front of the port's
 * player, ahead of the camera, and an arced throw from the camera. Plain statics, auto-inlined into dbItemInput (copies
 * stripped by mwld); being compiled first, their literals and the throw's int-to-float magic take the .sdata2 slots
 * ahead of dbItemInput's own itBeginRubberyItemsEvent arguments. */
static void spawnAtStart(s32 port)
{
    Vec3 a, b, c;
    ItemSpawn sp;
    grGetStartpos(0, &a, &b, &c);
    Item_InitDesc(&sp, lbDbgItemState.kind, 0, &a, &c, &b, -1, -1, 1, 0, -1, -1, 1.0f);
    setKind(&sp);
    setColor(&sp);
    sp.lifetime = -1;
    sp.exist_index = sp.kind;
    if (Item_CheckIsLoaded() == 0) {
        lbDbgItemState.print_req = 2;
    } else {
        Item_Create(&sp);
    }
}

static void spawnInFrontOfPlayer(s32 port)
{
    s32 player;
    Vec3 a, b, c;
    ItemSpawn sp;
    player = plGetFromControllerIndex(port);
    sp.kind = lbDbgItemState.kind;
    plGetPosition(player, &a);
    plGetForwardAndUpVector(player, &b, &c);
    a.x += 30.0f * b.x;
    a.y += 30.0f * b.y;
    a.y += 1.0f;
    a.z += 30.0f * b.z;
    b.x *= -1.0f;
    b.y *= -1.0f;
    b.z *= -1.0f;
    Item_InitDesc(&sp, lbDbgItemState.kind, 0, &a, &c, &b, -1, -1, 1, 0, -1, -1, 1.0f);
    setKind(&sp);
    setColor(&sp);
    sp.lifetime = -1;
    sp.exist_index = sp.kind;
    if (Item_CheckIsLoaded() != 0) {
        Item_Create(&sp);
    }
}

static void spawnAtCamera(s32 port)
{
    HSD_CObj* cobj;
    Vec3 eye, at, upv, d, rgt;
    ItemSpawn sp;
    cobj = camGetCObj(camGetFromControllerIndex(port));
    HSD_CObjGetInterest(cobj, &at);
    HSD_CObjGetEyePosition(cobj, &eye);
    HSD_CObjGetUpVector(cobj, &upv);
    HSD_CObjGetLeftVector(cobj, &rgt);
    d.x = at.x - eye.x;
    d.y = at.y - eye.y;
    d.z = at.z - eye.z;
    lbvector_NormalizeWithAxisFallback(&d, &d);
    eye.x += 10.0f * d.x;
    eye.y += 10.0f * d.y;
    eye.z += 10.0f * d.z;
    Item_InitDesc(&sp, lbDbgItemState.kind, 0, &eye, &upv, &d, -1, -1, 1, 0, -1, -1, 1.0f);
    setColor(&sp);
    setKind(&sp);
    sp.lifetime = -1;
    sp.exist_index = sp.kind;
    if (Item_CheckIsLoaded() != 0) {
        Item_Create(&sp);
    }
}

static void throwFromCamera(s32 port)
{
    s32 r;
    HSD_CObj* cobj2;
    Vec3 eye, at, upv, d, rgt, p0, p1;
    cobj2 = camGetCObj(camGetFromControllerIndex(port));
    HSD_CObjGetInterest(cobj2, &at);
    HSD_CObjGetEyePosition(cobj2, &eye);
    HSD_CObjGetUpVector(cobj2, &upv);
    HSD_CObjGetLeftVector(cobj2, &rgt);
    d.x = at.x - eye.x;
    d.y = at.y - eye.y;
    d.z = at.z - eye.z;
    lbvector_NormalizeWithAxisFallback(&d, &d);
    eye.x += 10.0f * d.x;
    eye.y += 10.0f * d.y;
    eye.z += 10.0f * d.z;
    p0 = eye;
    r = HSD_Randi(16) + 1;
    p1.x = d.x * r + p0.x;
    p1.y = d.y * r + p0.y;
    p1.z = d.z * r + p0.z;
    itlib_SpawnArcedThrowItem(lbDbgItemState.kind, 0, &p0, &p1, 1, 1.2217305f);
}

void dbItemInput(s32 port)
{
    LbDbgItemState* st;
    HSD_GObj* n;
    s32 v;
    HSD_GObj* next;

    if (dbIsModeItem() != 0) {
        if (dbItemIsShown() == 0) {
            dbItemShow();
        }
        if (db_ButtonsDown(port) & 0x40) {
            if (db_ButtonsRepeat(port) & 4) {
                if (++lbDbgItemState.kind > 0x44) {
                    lbDbgItemState.kind = 0;
                }
                lbDbgItemState.sel[0] = 0;
            }
            if (db_ButtonsRepeat(port) & 8) {
                if (--lbDbgItemState.kind < 0) {
                    lbDbgItemState.kind = 0x44;
                }
                lbDbgItemState.sel[0] = 0;
            }
            if (db_ButtonsPressed(port) & 0x20) {
                Item_LoadDataIfNeeded();
                lbDbgItemState.print_req = 1;
                return;
            }
            if (db_ButtonsPressed(port) & 0x10) {
                for (n = HSD_GObjPLinkHead[13]; n != NULL; n = next) {
                    next = n->next;
                    if (n->user_data != NULL && ((ItWork*)n->user_data)->spawn_point == -1) {
                        Item_Destroy(n);
                    }
                }
            }
            st = &lbDbgItemState;
            if (st->sel[0] == 0) {
                if (db_ButtonsPressed(port) & 0x100) {
                    spawnAtStart(port);
                }
                if (db_ButtonsPressed(port) & 0x200) {
                    spawnInFrontOfPlayer(port);
                }
                if (db_ButtonsPressed(port) & 0x800) {
                    spawnAtCamera(port);
                }
                if (db_ButtonsPressed(port) & 0x400) {
                    throwFromCamera(port);
                }
            } else {
                if ((db_ButtonsPressed(port) & 0x100) && st->sel[0] != 0) {
                    switch (st->sel[0]) {
                    case 1:
                        CityItemSpawn_SetSpecialFall(0);
                        break;
                    case 2:
                        CityEvent_ModifyItemFallDesc(0xF);
                        break;
                    case 3:
                        itBeginRubberyItemsEvent(0.01f, 6.0f, 0.98f, 0.25f, 1.0f);
                        CityEvent_ModifyItemFallDesc(0xD);
                        break;
                    case 4:
                        itBeginSameItemsEvent();
                        CityEvent_ModifyItemFallDesc(7);
                        break;
                    }
                    lbDbgItemState.sel[st->sel[0]] = 1;
                    lbDbgItemState.print_req = 1;
                }
                if ((db_ButtonsPressed(port) & 0x200) && st->sel[0] != 0) {
                    switch (st->sel[0]) {
                    case 1:
                        CityItemSpawn_ResetSpecialFall();
                        break;
                    case 2:
                        CityEvent_ResetItemFallDesc(0xF);
                        break;
                    case 3:
                        itEndRubberyItemsEvent();
                        CityEvent_ResetItemFallDesc(0xD);
                        break;
                    case 4:
                        itEndSameItemsEvent();
                        CityEvent_ResetItemFallDesc(7);
                        break;
                    }
                    lbDbgItemState.sel[st->sel[0]] = 0;
                    lbDbgItemState.print_req = 1;
                }
            }
            if (db_ButtonsPressed(port) & 2) {
                st->sel[0] = 0;
                if (++lbDbgItemState.var_variant >= 6) {
                    lbDbgItemState.var_variant = 0;
                }
                lbDbgItemState.print_req = 1;
            }
            if ((db_ButtonsPressed(port) & 1) && stGetCurrentStageKind() == 9) {
                if (++st->sel[0] >= 5) {
                    st->sel[0] = 1;
                }
                lbDbgItemState.print_req = 1;
            }
        }
        dbItemPrint();
    } else if (dbItemIsShown() != 0) {
        dbItemHide();
    }
    if ((db_ButtonsDown(port) & 0x400) && (db_ButtonsPressed(port) & 2)) {
        if (++lbDbgItemState.draw_cycle_a >= 6) {
            lbDbgItemState.draw_cycle_a = 0;
        }
        lbDbgItemState.dbg_draw_flags.byte &= ~0x29;
        v = (lbDbgItemState.dbg_draw_flags.byte |= dbItemDrawCycleA[lbDbgItemState.draw_cycle_a]);
        for (n = HSD_GObjPLinkHead[13]; n != NULL; n = n->next) {
            ((ItWork*)n->user_data)->dbg_draw_u8 = v;
        }
    }
    if ((db_ButtonsDown(port) & 0x400) && (db_ButtonsPressed(port) & 1)) {
        if (++lbDbgItemState.draw_cycle_b >= 6) {
            lbDbgItemState.draw_cycle_b = 0;
        }
        lbDbgItemState.dbg_draw_flags.byte &= ~0x56;
        v = (lbDbgItemState.dbg_draw_flags.byte |= dbItemDrawCycleB[lbDbgItemState.draw_cycle_b]);
        for (n = HSD_GObjPLinkHead[13]; n != NULL; n = n->next) {
            ((ItWork*)n->user_data)->dbg_draw_u8 = v;
        }
    }
}

s32 dbItemDrawAxes(HSD_GObj* gobj, u32 pass) {
    ItWork* d = gobj->user_data;
    return dbDrawAxes(pass, &d->pos, &d->forward, &d->up);
}

s32 dbItemDrawVelocity(HSD_GObj* gobj, s32 pass) {
    ItWork* d = gobj->user_data;
    return dbDrawVelocity(pass, &d->pos, &d->vel);
}

s32 dbItemIsShown(void) {
    return lbDbgItemState.shown;
}

void dbItemHide(void) {
    lbDbgItemState.shown = 0;
    if (lbDbgItemState.obj != NULL) {
        lbDbgItemState.obj->flags |= 0x40;
        lbDbgItemState.obj->flags |= 0x80;
    }
}

void dbItemShow(void) {
    LbDbgItemState* s = &lbDbgItemState;
    s->shown = 1;
    s->sel[0] = 0;
    memset(&s->sel[1], 0, 0x14);
    lbDbgItemState.print_req = 1;
    if (lbDbgItemState.obj != NULL) {
        lbDbgItemState.obj->flags &= ~0x40;
        lbDbgItemState.obj->flags &= ~0x80;
    }
}
