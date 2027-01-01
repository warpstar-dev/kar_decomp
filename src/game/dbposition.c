#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/controller.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "msl/string.h"
#include "sysdolphin/baselib/state.h"
#include "game/mpcoll.h"
#include "game/cmlib.h"
#include "game/lbdebug.h"
#include "game/dbtext.h"
#include "game/dbposition.h"
#include "dolphin/gx.h"
#include "msl/runtime.h"
#include "game/grlib.h"
#include "game/dbcamera.h"
#include "sysdolphin/baselib/gobj.h"
#include "dolphin/os/OSError.h"
#include "game/grnullpos.h"
#include "msl/stdio.h"
#include "game/stage.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "game/dbmap.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/lbnet.h"

static DbPosWork dbPosWork;
static HSD_ObjAllocData dbpos_data_alloc_data;
static HSD_ObjAllocData dbpos_text_alloc_data;
static HSD_ObjAllocData dbpos_points_alloc_data;

GXColor dbpos_bg_color = { 0x00, 0x00, 0x00, 0x80 };
GXColor dbpos_text_color = { 0xFF, 0xFF, 0xFF, 0xFF };
GXColor dbpos_red_color = { 0xFF, 0x00, 0x00, 0xFF };
GXColor dbpos_green_color = { 0x00, 0xFF, 0x00, 0xFF };
GXColor dbpos_blue_color = { 0x00, 0x00, 0xFF, 0xFF };
GXColor dbpos_yellow_color = { 0xFF, 0xFF, 0x00, 0xFF };
GXColor dbpos_magenta_color = { 0xFF, 0x00, 0xFF, 0xFF };
GXColor dbpos_cyan_color = { 0x00, 0xFF, 0xFF, 0xFF };
GXColor dbpos_orange_color = { 0xFF, 0xA0, 0x00, 0xFF };
GXColor dbpos_white_color = { 0xFF, 0xFF, 0xFF, 0xFF };

DbPosSphere dbpos_sphere = { 1.0f, { 0.0f, 0.0f, 0.0f } };

static GXColor* dbpos_kind_colors[10] = {
    &dbpos_red_color, &dbpos_blue_color, &dbpos_green_color, &dbpos_green_color, &dbpos_yellow_color,
    &dbpos_magenta_color, &dbpos_magenta_color, &dbpos_orange_color, &dbpos_cyan_color, &dbpos_white_color,
};

static char* dbpos_names[16] = {
    "zero4", "air", "strike", "hijump",
    "just", "death", "death2", "battle",
    "single", "coin", "dedede", "chiken",
    "box", "time", "free", "drive",
};

static DbPosEntry dbpos_table[23] = {
    {0, {0xFF, 0x08, 0x0D, 0xFF}, {0xFF, 0x0D, 0x0E, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {1, {0xFF, 0x08, 0x0D, 0xFF}, {0xFF, 0x0D, 0x0E, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {2, {0xFF, 0x08, 0x0D, 0xFF}, {0xFF, 0x0D, 0x0E, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {3, {0xFF, 0x08, 0x0D, 0xFF}, {0xFF, 0x0D, 0x0E, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {4, {0xFF, 0x08, 0x0D, 0xFF}, {0xFF, 0x0D, 0x0E, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {5, {0xFF, 0x08, 0x0D, 0xFF}, {0xFF, 0x0D, 0x0E, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {6, {0xFF, 0x08, 0x0D, 0xFF}, {0xFF, 0x0D, 0x0E, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {7, {0xFF, 0x08, 0x0D, 0xFF}, {0xFF, 0x0D, 0x0E, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {8, {0xFF, 0x08, 0x0D, 0xFF}, {0xFF, 0x0D, 0x0E, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {9, {0xFF, 0x05, 0x06, 0x0F}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0x05, 0x06, 0x0F}, {0xFF, 0x05, 0x0F, 0xFF}},
    {10, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {11, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {12, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {13, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {14, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {15, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0x0A, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {16, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {18, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {19, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {20, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {21, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {23, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
    {-1, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}},
};

static inline void initWork(DbPosWork* s) {

    DbgWin* menu;

    memset(s, 0, 0x94);
    s->kind = 0;
    s->prevKind = -1;
    s->menu = NULL;
    menu = dbCreateTextWindow(0, 0, 0x14, 0x17, 4, NULL);
    s->menu = menu;
    if (menu != NULL) {
        menu->flags &= ~0x10;
        dbSetBGColor(s->menu, dbpos_bg_color);
        dbSetTextColor(s->menu, dbpos_text_color);
        dbSetCellSize(s->menu, 12.0f, 16.0f);
        s->menu->flags |= 0x40;
        s->menu->flags |= 0x80;
    }
}

void dbPositionInit(void) {

    initWork(&dbPosWork);
    HSD_ObjAllocInit(&dbpos_data_alloc_data, 0x8C, 4);
    HSD_ObjAllocInit(&dbpos_text_alloc_data, 0x3000, 4);
    HSD_ObjAllocInit(&dbpos_points_alloc_data, 0x41EB0, 4);
}

void dbPositionUpdateMenu(void) {

    DbPosWork* s = &dbPosWork;
    DbPosData* ud = s->cur->user_data;
    char** names;
    s32 len;
    s32 pad;

    if (s->menu != NULL && (s->redraw || s->index != s->prevIndex || s->kind != s->prevKind)) {
        s->redraw = 0;
        names = dbGetPositionKindNames();
        dbEraseAllText(s->menu);
        dbSetCursor(s->menu, 0, 0);
        if (s->index == 501) {
            if (s->saveState == -1) {
                dbPutString(s->menu, "Save Error");
            } else if (s->saveState == 1) {
                dbPutString(s->menu, "Save Start");
            } else if (s->saveState == 2) {
                dbPutString(s->menu, "Save End");
            } else {
                dbPutString(s->menu, "Save");
            }
        } else if (s->index == 500) {
            s->saveState = 0;
            dbPutString(s->menu, "Load");
        } else {
            len = strlen(names[s->kind]);
            s->saveState = 0;
            pad = 15 - len;
            if (s->cur == s->cursor) {
                dbPutString(s->menu, "----: %s", names[s->kind]);
            } else {
                dbPutString(s->menu, "%4d: %s", s->index, names[s->kind]);
            }
            if (pad > 0) {
                dbSetCursor(s->menu, len + pad, 0);
                dbPutString(s->menu, "Max %4d", s->count[s->kind]);
            }
            dbSetCursor(s->menu, 0, 1);
            dbPutString(s->menu, " X  %.3f", ud->pos.x);
            dbSetCursor(s->menu, 0, 2);
            dbPutString(s->menu, " Y  %.3f", ud->pos.y);
            dbSetCursor(s->menu, 0xE, 2);
            dbSetCursor(s->menu, 0, 3);
            dbPutString(s->menu, " Z  %.3f", ud->pos.z);
            dbSetCursor(s->menu, 0xE, 3);
        }
        s->prevIndex = s->index;
        s->prevKind = s->kind;
    }
}

static inline void aimCameraAtCur(void) {

    DbPosData* ud;
    HSD_CObj* cobj;
    Vec3 interest;
    Vec3 eye;
    Vec3 target;
    Vec3 up;
    Vec3 dir;
    f32 dist;

    if (dbPosWork.cur != NULL) {
        ud = dbPosWork.cur->user_data;
        target = ud->pos;
        cobj = camGetCObj(0);
        HSD_CObjGetInterest(cobj, &interest);
        HSD_CObjGetEyePosition(cobj, &eye);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        dir.x = interest.x - eye.x;
        dir.y = interest.y - eye.y;
        dir.z = interest.z - eye.z;
        dist = PSVECMag(&dir);
        lbvector_NormalizeWithAxisFallback(&dir, &dir);
        dbPosWork.camDist = dist;
        eye.x = -dir.x * dbPosWork.camDist + target.x;
        eye.y = -dir.y * dbPosWork.camDist + target.y;
        eye.z = -dir.z * dbPosWork.camDist + target.z;
        dbCameraLookAt(&eye, &target, &up);
    }
}

void dbPositionInputArea(s32 port) {
    DbPosWork* s = &dbPosWork;
    HSD_GObj* old;
    HSD_GObj* g;

    if (s->saveState == 1) {
        dbPositionWrite(s->kind);
        return;
    }
    if (db_ButtonsDown(port) & 0x40) {
        if (db_ButtonsPressed(port) & 0x100) {
            if (s->index == 501) {
                dbPositionSetSaveError();
                return;
            }
            if (s->index == 500) {
                dbPositionLoad(s->kind);
                return;
            }
            if (s->blink) {
                dbPositionDelete(s->cur);
                s->count[s->kind]--;
                dbPositionDelete(s->pair);
                s->count[s->kind]--;
                s->blink = 0;
                s->redraw = 1;
                dbPositionPack();
                dbPositionSelectFree();
                dbPositionResetCursor();
                s->cur = s->cursor;
                s->pair = NULL;
            } else if (s->cur == s->cursor) {
                if (s->count[s->kind] < 500) {
                    dbPositionSelectFree();
                    s->pair = dbPositionRequest();
                    dbPositionSelectFree();
                    if (!s->placing_area) {
                        s->placing_area = 1;
                    } else {
                        s->count[s->kind] += 2;
                        s->pair = NULL;
                        s->nextId++;
                        s->x2C = 0.0f;
                        s->placing_area = 0;
                    }
                }
            } else {
                if (s->area_rotated) {
                    dbPositionCommitAreaDir();
                }
                dbPositionCommit();
                s->placing_area = 0;
                s->area_rotated = 0;
            }
        }
        if (s->index < 500 && (db_ButtonsPressed(port) & 0x200)) {
            if (s->cur == s->cursor) {
                s->index = 0;
                return;
            }
            if (s->blink) {
                s->blink = 0;
                dbPositionShow(s->cur);
                return;
            }
            s->blink = 1;
            dbPositionBlinkReset(s->cur);
            if (s->pair != NULL) {
                dbPositionBlinkReset(s->pair);
            }
        }
        return;
    }
    if (!s->placing_area) {
        if (db_ButtonsDown(port) & 0x20) {
            if (db_ButtonsPressed(port) & 0x100) {
                if (++s->kind >= 9) {
                    s->kind = 0;
                }
                dbPositionSelectFree();
            }
            if (db_ButtonsPressed(port) & 0x200) {
                if (--s->kind < 0) {
                    s->kind = 8;
                }
                dbPositionSelectFree();
            }
            if (s->kind == 3 || s->kind == 6) {
                s->isArea = 1;
            } else {
                s->isArea = 0;
            }
        } else {
            if (db_ButtonsRepeat(port) == 0x100) {
                if (++s->index > 501) {
                    s->index = 0;
                }
                if (s->index < 500 && s->index > s->count[s->kind]) {
                    s->index = 500;
                }
            }
            if (db_ButtonsRepeat(port) == 0x200) {
                if (--s->index < 0) {
                    s->index = 501;
                }
                if (s->index < 500 && s->index > s->count[s->kind]) {
                    s->index = s->count[s->kind];
                }
            }
        }
    }
    if (s->cur == s->cursor && s->placing_area && (db_ButtonsDown(port) & 0x200)) {
        dbPositionDelete(s->pair);
        s->pair = NULL;
        s->placing_area = 0;
        s->area_rotated = 0;
    }
    if (s->index < 500 && s->prevIndex != s->index) {
        old = s->cur;
        if (s->blink) {
            s->blink = 0;
            dbPositionShow(old);
        }
        if (s->cur == s->cursor) {
            dbPositionSetColors(s->cur, &dbpos_white_color, &dbpos_white_color, &dbpos_white_color);
        } else {
            dbPositionSetColors(s->cur, dbpos_kind_colors[s->prevKind], dbpos_kind_colors[s->prevKind], dbpos_kind_colors[s->prevKind]);
        }
        g = s->points[s->kind][s->index].gobj;
        if (g != NULL) {
            s->cur = g;
        } else {
            s->cur = g;
            if (dbPositionFindPoint(g) == 0) {
                s->cur = s->cursor;
            }
        }
        dbPositionSetColors(s->cur, &lbnet_sideAxisColor, &lbnet_upAxisColor, &lbnet_fwdAxisColor);
        if (s->cur == s->cursor) {
            s->pair = NULL;
            s->placing_area = 0;
            s->area_rotated = 0;
        } else if (s->index % 2 != 0) {
            s->pair = s->points[s->kind][s->index - 1].gobj;
        } else {
            s->pair = s->points[s->kind][s->index + 1].gobj;
        }
        if (old != s->cur) {
            aimCameraAtCur();
        }
    }
}

void dbPositionInputPoint(s32 port) {
    DbPosWork* s = &dbPosWork;
    HSD_GObj* old;
    HSD_GObj* g;
    DbPosData* ud;
    s32 i;
    Vec3 saved;
    Vec3 dir;

    if (s->saveState == 1) {
        dbPositionWrite(s->kind);
        return;
    }
    if (db_ButtonsDown(port) & 0x40) {
        if (db_ButtonsPressed(port) & 0x100) {
            if (s->index == 501) {
                dbPositionSetSaveError();
                return;
            }
            if (s->index == 500) {
                dbPositionLoad(s->kind);
                return;
            }
            if (s->blink) {
                dbPositionDelete(s->cur);
                s->count[s->kind]--;
                s->blink = 0;
                s->redraw = 1;
                dbPositionPack();
                dbPositionSelectFree();
                dbPositionResetCursor();
                s->cur = s->cursor;
            } else if (s->cur == s->cursor) {
                ud = s->cur->user_data;
                lbvector_CrossNormalize(&ud->up, &ud->fwd, &dir);
                saved = ud->pos;
                for (i = 0; i < s->rowCount; i++) {
                    if (s->count[s->kind] < 500) {
                        dbPositionSelectFree();
                        dbPositionRequest();
                        s->count[s->kind]++;
                        dbPositionSelectFree();
                        ud->pos.x = dir.x * s->rowSpacing + ud->pos.x;
                        ud->pos.y = dir.y * s->rowSpacing + ud->pos.y;
                        ud->pos.z = dir.z * s->rowSpacing + ud->pos.z;
                    }
                }
                ud->pos = saved;
            } else {
                dbPositionCommit();
            }
        }
        if (s->index < 500 && (db_ButtonsPressed(port) & 0x200)) {
            if (s->cur == s->cursor) {
                s->index = 0;
                return;
            }
            if (s->blink) {
                s->blink = 0;
                dbPositionShow(s->cur);
                return;
            }
            s->blink = 1;
            dbPositionBlinkReset(s->cur);
        }
        return;
    }
    {
        if (db_ButtonsDown(port) & 0x20) {
            if (db_ButtonsPressed(port) & 0x100) {
                if (++s->kind >= 9) {
                    s->kind = 0;
                }
                dbPositionSelectFree();
            }
            if (db_ButtonsPressed(port) & 0x200) {
                if (--s->kind < 0) {
                    s->kind = 8;
                }
                dbPositionSelectFree();
            }
            if (s->kind == 3 || s->kind == 6) {
                dbPositionResetAxes(s->cur);
                s->isArea = 1;
                s->pair = NULL;
            } else {
                s->isArea = 0;
            }
        } else {
            if (db_ButtonsRepeat(port) == 0x100) {
                if (++s->index > 501) {
                    s->index = 0;
                }
                if (s->index < 500 && s->index > s->count[s->kind]) {
                    s->index = 500;
                }
            }
            if (db_ButtonsRepeat(port) == 0x200) {
                if (--s->index < 0) {
                    s->index = 501;
                }
                if (s->index < 500 && s->index > s->count[s->kind]) {
                    s->index = s->count[s->kind];
                }
            }
        }
    }
    if (s->index < 500 && s->prevIndex != s->index) {
        old = s->cur;
        if (s->blink) {
            s->blink = 0;
            dbPositionShow(old);
        }
        if (s->cur == s->cursor) {
            dbPositionSetColors(s->cur, &dbpos_white_color, &dbpos_white_color, &dbpos_white_color);
        } else {
            dbPositionSetColors(s->cur, dbpos_kind_colors[s->prevKind], dbpos_kind_colors[s->prevKind], dbpos_kind_colors[s->prevKind]);
        }
        g = s->points[s->kind][s->index].gobj;
        if (g != NULL) {
            s->cur = g;
        } else {
            s->cur = g;
            if (dbPositionFindPoint(g) == 0) {
                s->cur = s->cursor;
            }
        }
        dbPositionSetColors(s->cur, &lbnet_sideAxisColor, &lbnet_upAxisColor, &lbnet_fwdAxisColor);
        if (old != s->cur) {
            aimCameraAtCur();
        }
    }
}

void dbPositionUpdate(s32 port) {

    DbPosWork* s = &dbPosWork;
    if (dbIsModePosition() != 0) {
        if (dbPositionIsActive() == 0) {
            dbPositionOpen(port);
        }
        if (port == s->port) {
            if (s->isArea) {
                dbPositionInputArea(port);
            } else {
                dbPositionInputPoint(port);
            }
            if (s->index < 500) {
                dbPositionMove();
            }
            dbPositionUpdateMenu();
            s->prevIndex = s->index;
            s->prevKind = s->kind;
        }
    } else if (dbPositionIsActive() != 0) {
        dbPositionClose();
    }
}

s32 dbPositionIsActive(void) {
    return dbPosWork.active;
}

static inline void showMenu(void) {
    if (dbPosWork.menu != NULL) {
        dbPosWork.menu->flags &= ~0x40;
        dbPosWork.menu->flags &= ~0x80;
    }
}

void dbPositionOpen(s32 port) {

    s32 i;
    u32 k;
    s32 m;
    DbPosWork* s = &dbPosWork;
    DbPosPoint* e;

    if (s->points == NULL) {
        s->points = HSD_ObjAlloc(&dbpos_points_alloc_data);
        memset(s->points, 0, 0x41EB0);
        for (i = 0; i < 9; i++) {
            for (k = 0; (s32)k < 500; k++) {
                s->points[i][k].kind = -1;
            }
        }
    }
    s->active = 1;
    s->port = port;
    showMenu();
    s->saveState = 0;
    if (s->kind == 3 || s->kind == 6) {
        s->isArea = 1;
    } else {
        s->isArea = 0;
    }
    s->placing_area = 0;
    s->area_rotated = 0;
    s->pair = NULL;
    s->nextId = 0;
    s->x78 = 0;
    s->rowCount = 1;
    s->x80 = 1;
    s->x84 = 1;
    s->rowSpacing = 1.0f;
    s->x8C = 1.0f;
    s->x90 = 1.0f;
    s->sphereMode = 1;
    for (m = 0; m < 9; m++) {
        if (s->count[m] != 0) {
            for (k = 0; (s32)k < s->count[m]; k++) {
                e = &s->points[m][k];
                if (e->gobj != NULL) {
                    e->gobj = dbPositionCreate(e, port);
                }
            }
        }
    }
    s->cursor = dbPositionCreateCursor(port, s->index, s->kind);
    dbPositionSetColors(s->cursor, &lbnet_sideAxisColor, &lbnet_upAxisColor, &lbnet_fwdAxisColor);
    dbPositionAlignToGround(s->cursor);
    s->prevKind = s->kind;
    dbPositionSelectFree();
    s->prevIndex = s->index;
    s->redraw = 1;
    s->cur = s->cursor;
    aimCameraAtCur();
    s->blink = 0;
}

void dbPositionClose(void) {

    dbPosWork.active = 0;
    if (dbPosWork.menu != NULL) {
        dbPosWork.menu->flags |= 0x40;
        dbPosWork.menu->flags |= 0x80;
    }
    dbPositionFreeAll();
}

s32 dbPositionFindPoint(HSD_GObj* gobj) {
    DbPosWork* s = &dbPosWork;
    s32 i;
    DbPosPoint* e;
    s32 idx = s->kind;
    for (i = 0; i < 500; i++) {
        e = &s->points[idx][i];
        if (e->gobj == gobj) {
            break;
        }
    }
    return 0;
}

void dbPositionSelectFree(void) {
    DbPosWork* s = &dbPosWork;
    s32 i;
    for (i = 0; i < 500; i++) {
        if (s->points[s->kind][i].gobj == 0) {
            s->prevIndex = s->index;
            s->index = i;
            return;
        }
    }
}

static inline DbPosData* getPosData(HSD_GObj* g) {
    return g->user_data;
}

static inline void* getMainCObj(void) {
    void* cobj = camGetCObj(0);
    return cobj;
}
void dbPositionPack(void) {

    HSD_GObj* gobj;
    DbPosData* ud;
    s32 j;
    DbPosWork* s = &dbPosWork;
    DbPosPoint* dst;
    DbPosPoint tmp[500];
    DbPosPoint* src;
    s32 count = 0;

    memset(tmp, 0, sizeof(tmp));
    for (j = 0; j < 500; j++) {
        src = &s->points[s->kind][j];
        gobj = src->gobj;
        if (gobj != NULL) {
            ud = getPosData(gobj);
            tmp[count].gobj = gobj;
            tmp[count].kind = src->kind;
            tmp[count].up = src->up;
            tmp[count].fwd = src->fwd;
            tmp[count].pos = src->pos;
            tmp[count].index = count;
            ud->index = count;
            tmp[count].xC = src->xC;
            tmp[count].x10 = src->x10;
            count++;
        }
    }
    for (j = 0; j < 500; j++) {
        dst = &s->points[s->kind][j];
        if (j < count) {
            dst->gobj = tmp[j].gobj;
            dst->index = tmp[j].index;
            dst->kind = tmp[j].kind;
            dst->up = tmp[j].up;
            dst->fwd = tmp[j].fwd;
            dst->pos = tmp[j].pos;
            dst->xC = tmp[j].xC;
            dst->x10 = tmp[j].x10;
        } else {
            memset(dst, 0, sizeof(DbPosPoint));
        }
    }
}

void dbPositionGetFileName(char* buf, u32 kind) {

    s32 stage;
    DbPosWork* st;
    s32 key;
    char** names;
    char* p;
    u32 i;
    u32 j;
    DbPosEntry* e;
    s32 pos;

    strcpy(buf, "position/gr");
    names = dbGetGroundNames();
    stage = grGetCurrentCourseKind();
    if (names == NULL || stage == -1) {
        strcat(buf, "error");
    } else {
        strcat(buf, names[stage]);
    }
    for (i = 0; i < strlen(buf); i++) {
        if (buf[i] >= 'A' && buf[i] <= 'Z') {
            buf[i] += 0x20;
        }
    }
    switch (kind) {
    case 0:
        strcat(buf, "start");
        break;
    case 1:
        strcat(buf, "enemy");
        break;
    case 2:
        strcat(buf, "item");
        break;
    case 3:
        strcat(buf, "itemarea");
        break;
    case 4:
        strcat(buf, "event");
        break;
    case 5:
        strcat(buf, "vehicle");
        break;
    case 6:
        strcat(buf, "vehiclearea");
        break;
    case 7:
        strcat(buf, "gdead");
        break;
    case 8:
        strcat(buf, "yakumono");
        break;
    }
    strcat(buf, "pos");
    st = &dbPosWork;
    pos = -1;
    for (j = 0, e = dbpos_table; (key = e->key) != -1; e++, j++) {
        if (stage == key) {
            switch (st->kind) {
            case 0:
                pos = dbpos_table[j].start[stGetCurrentStartposId()];
                break;
            case 1:
                pos = dbpos_table[j].enemy[stGetCurrentEnemyposId()];
                break;
            case 2:
            case 3:
                pos = dbpos_table[j].item[stGetCurrentItemposId()];
                break;
            case 5:
            case 6:
                pos = dbpos_table[j].vehicle[stGetCurrentVehicleposId()];
                break;
            }
            break;
        }
    }
    if ((s8)pos != -1) {
        strcat(buf, "_");
        strcat(buf, dbpos_names[(s8)pos]);
    }
    strcat(buf, ".c");
}

void dbPositionSetSaveError(void) {
    dbPosWork.saveState = -1;
    dbPosWork.redraw = 1;
}

void dbPositionWrite(s32 idx) {

    DbPosWork* s = &dbPosWork;
    char hdr[64];
    char buf[64];
    f32 one;
    char* out;
    s32 i;
    DbPosPoint* e;
    f32 scale;
    f32 x;
    f32 y;
    f32 z;

    memset(hdr, 0, 0x40);
    dbPositionGetFileName(hdr, idx);
    out = HSD_ObjAlloc(&dbpos_text_alloc_data);
    one = 1.0f;
    for (i = 0; i < dbPosWork.count[idx]; i++) {
        e = &s->points[idx][i];
        scale = one / grGetStageScale();
        x = e->pos.x * scale;
        y = e->pos.y * scale;
        z = e->pos.z * scale;
        if (s->isArea) {
            sprintf(buf, "// %d\n{\n", i);
            strcat(out, buf);
            sprintf(buf, "  {%.3f,%.3f,%.3f},\n", x, y, z);
            strcat(out, buf);
            sprintf(buf, "  {%.3f,%.3f,%.3f},\n", e->fwd.x, e->fwd.y, e->fwd.z);
            strcat(out, buf);
            strcat(out, "},\012");
        } else {
            sprintf(buf, "// %d\n{\n", i);
            strcat(out, buf);
            sprintf(buf, "  {%.3f,%.3f,%.3f},\n", x, y, z);
            strcat(out, buf);
            sprintf(buf, "  {%.3f,%.3f,%.3f},\n", e->fwd.x, e->fwd.y, e->fwd.z);
            strcat(out, buf);
            sprintf(buf, "  {%.3f,%.3f,%.3f},\n", e->up.x, e->up.y, e->up.z);
            strcat(out, buf);
            strcat(out, "},\012");
        }
    }
    strlen(out);
    HSD_ObjFree(&dbpos_text_alloc_data, out);
    dbPosWork.saveState = 2;
    dbPosWork.redraw = 1;
}

void dbPositionLoad(s32 kind) {

    DbPosWork* s = &dbPosWork;
    Vec3 tmp;
    DbPosPoint* e;
    HSD_GObj* g;
    s32 i;
    HSD_GObj* next;
    DbPosData* ud;

    g = HSD_GObjPLinkHead[62];
    while (g != NULL) {
        next = g->next;
        if (s->cursor != g && ((DbPosData*)g->user_data)->kind == kind) {
            dbPositionFree(g);
        }
        g = next;
    }
    s->count[kind] = 0;
    switch (kind) {
    case 0:
        s->count[kind] = grGetStartposNum();
        break;
    case 1:
        s->count[kind] = grGetEnemyposNum();
        break;
    case 2:
        s->count[kind] = grGetItemposNum();
        break;
    case 3:
        s->count[kind] = grGetItemAreaposNum() * 2;
        break;
    case 4:
        s->count[kind] = grGetEventposNum();
        break;
    case 5:
        s->count[kind] = grGetVehicleposNum();
        break;
    case 6:
        s->count[kind] = grGetVehicleAreaposNum() * 2;
        break;
    case 7:
        s->count[kind] = grGetGlobalDeadPosNum();
        break;
    case 8:
        s->count[kind] = grGetYakumonoposNum();
        break;
    }
    for (i = 0; i < s->count[kind]; i++) {
        e = &s->points[kind][i];
        e->index = i;
        if (s->isArea) {
            e->id = i / 2;
        } else {
            e->id = i;
        }
        e->kind = kind;
        switch (kind) {
        case 0:
            grGetStartpos(i, &e->pos, &e->fwd, &e->up);
            e->gobj = dbPositionCreate(e, s->port);
            break;
        case 1:
            grGetEnemypos(i, &e->pos, &e->fwd, &e->up);
            e->gobj = dbPositionCreate(e, s->port);
            break;
        case 2:
            grGetItempos(i, &e->pos, &e->fwd, &e->up);
            e->gobj = dbPositionCreate(e, s->port);
            break;
        case 3:
            grGetItemAreapos(e->id, &e->pos, &tmp, &e->fwd, &e->up);
            if (i % 2 != 0) {
                e->pos = tmp;
            }
            e->gobj = dbPositionCreate(e, s->port);
            break;
        case 4:
            grGetEventpos(i, &e->pos, &e->fwd, &e->up);
            e->gobj = dbPositionCreate(e, s->port);
            break;
        case 5:
            grGetVehiclepos(i, &e->pos, &e->fwd, &e->up);
            e->gobj = dbPositionCreate(e, s->port);
            break;
        case 6:
            grGetVehicleAreapos(e->id, &e->pos, &tmp, &e->fwd, &e->up);
            if (i % 2 != 0) {
                e->pos = tmp;
            }
            e->gobj = dbPositionCreate(e, s->port);
            break;
        case 7:
            grGetGlobalDeadPos(i, &e->pos, &e->fwd, &e->up);
            e->gobj = dbPositionCreate(e, s->port);
            break;
        case 8:
            grGetYakumonopos(i, &e->pos, &e->fwd, &e->up);
            e->gobj = dbPositionCreate(e, s->port);
            break;
        }
        ud = e->gobj->user_data;
        e->xC = ud->xC;
        e->x10 = ud->x10;
    }
}

void dbPositionSetColors(HSD_GObj* gobj, GXColor* a, GXColor* b, GXColor* c) {
    DbPosData* d = gobj->user_data;
    d->sideColor = *a;
    d->upColor = *b;
    d->fwdColor = *c;
}

static inline void drawAxes(Vec3* pos, DbPosData* d) {
    Vec3 end;
    Vec3 fwd;
    Vec3 up;
    Vec3 side;

    HSD_StateInvalidate(-1);
    HSD_StateInitDirect(0, 2);
    GXLoadPosMtxImm(HSD_CObjGetCurrent()->view_mtx, 0);
    GXSetLineWidth(0xC, 5);
    GXBegin(0xA8, 0, 6);
    fwd = d->fwd;
    up = d->up;
    lbvector_CrossNormalize(&up, &fwd, &side);

    fwd.x *= 5.0f;
    fwd.y *= 5.0f;
    fwd.z *= 5.0f;
    end.x = pos->x + fwd.x;
    end.y = pos->y + fwd.y;
    end.z = pos->z + fwd.z;
    dbDrawLineVerts(pos, &end, &d->fwdColor);

    up.x *= 5.0f;
    up.y *= 5.0f;
    up.z *= 5.0f;
    end.x = pos->x + up.x;
    end.y = pos->y + up.y;
    end.z = pos->z + up.z;
    dbDrawLineVerts(pos, &end, &d->upColor);

    side.x *= 5.0f;
    side.y *= 5.0f;
    side.z *= 5.0f;
    end.x = pos->x + side.x;
    end.y = pos->y + side.y;
    end.z = pos->z + side.z;
    dbDrawLineVerts(pos, &end, &d->sideColor);
}

static inline GXColor* getKindColor(s32 idx) { return dbpos_kind_colors[idx]; }
void dbPositionDraw(HSD_GObj* gobj, u32 pass) {
    Vec3 pa;
    Vec3 pb;
    GXColor color;
    GXColor* c;
    DbPosWork* s;
    s32 idx;
    DbPosData* d;
    DbPosPoint* e;
    s32 n;
    s32 i;

    s = &dbPosWork;
    d = gobj->user_data;
    if (d != NULL) {
        if (!d->hidden && pass == 2) {
            drawAxes(&d->pos, d);
        }
        if ((s->isArea || s->kind == 2 || s->kind == 5) && gobj == s->cur) {
            if (s->kind <= 3) {
                color.r = dbpos_red_color.r;
                color.g = dbpos_red_color.g;
                color.b = dbpos_red_color.b;
            } else {
                color.r = dbpos_blue_color.r;
                color.g = dbpos_blue_color.g;
                color.b = dbpos_blue_color.b;
            }
            color.a = 0xA0;
            if (s->isArea && s->pair != NULL) {
                dbMapDrawColorBox(&d->pos, &((DbPosData*)s->pair->user_data)->pos, &d->fwd, &d->up, &color, pass);
                if (s->area_rotated) {
                    dbPositionCalcRotatedCorners(&pa, &pb);
                    if (pass == 2) {
                        drawAxes(&pa, d);
                    }
                    if (pass == 2) {
                        drawAxes(&pb, d);
                    }
                }
            }
            if (s->kind <= 3) { idx = 3; } else { idx = 6; }
            c = getKindColor(idx);
            n = s->count[idx];
            color.r = c->r;
            color.g = c->g;
            color.b = c->b;
            color.a = 0xA0;
            for (i = 0; i < n; i += 2) {
                e = &s->points[idx][i];
                if (e->gobj != s->cur && e->gobj != s->pair) {
                    dbMapDrawColorBox(&e->pos, &e[1].pos, &e->fwd, &e->up, &color, pass);
                }
            }
        }
    }
}

void dbPositionShow(HSD_GObj* gobj) {
    DbPosData* d = gobj->user_data;
    d->hidden = 0;
}

void dbPositionCommit(void) {
    DbPosWork* s = &dbPosWork;
    DbPosData* d = s->cur->user_data;
    DbPosPoint* e;
    GXColor* p;
    e = &s->points[s->kind][s->index];
    d->xC = -1;
    d->x10 = 0.0f;
    e->pos = d->pos;
    e->up = d->up;
    e->fwd = d->fwd;
    e->xC = d->xC;
    e->x10 = d->x10;
    d->savedUp = d->up;
    d->savedFwd = d->fwd;
    d->savedPos = d->pos;
    p = dbpos_kind_colors[s->kind];
    d = s->cur->user_data;
    d->sideColor = *p;
    d->upColor = *p;
    d->fwdColor = *p;
}

HSD_GObj* dbPositionCreate(DbPosPoint* e, s32 port) {

    DbPosWork* s = &dbPosWork;
    HSD_GObj* gobj;
    DbPosData* d;
    DbPosData* d2;
    GXColor* p;
    GXColor** tbl;

    gobj = GObj_Create(0x22, 0x3E, 0);
    if (gobj != NULL) {
        GObj_SetupGXLink(gobj, dbPositionDraw, 0x22, 1);
        d = HSD_ObjAlloc(&dbpos_data_alloc_data);
        if (d == NULL) {
            OSReport("**** Coldn't Alloc Position Data(%d)!!\n", e->index);
            __assert("dbposition.c", 0x6FD, "0");
        }
        GObj_InitUserData(gobj, 0x22, dbPositionFreeData, d);
        d->gobj = gobj;
        d->index = e->index;
        d->id = e->id;
        d->xC = -1;
        d->x10 = 0.0f;
        d->kind = e->kind;
        d->up = e->up;
        d->fwd = e->fwd;
        d->pos = e->pos;
        d->savedUp = d->up;
        d->savedFwd = d->fwd;
        d->savedPos = d->pos;
        d->move.x = d->move.y = d->move.z = 0.0f;
        d->sphere = NULL;
        memset(&d->blinkOn, 0, 0xC);
        tbl = dbpos_kind_colors;
        p = tbl[e->kind];
        d2 = gobj->user_data;
        d2->sideColor = *p;
        d2->upColor = *p;
        d2->fwdColor = *p;
        d2 = gobj->user_data;
        d2->hidden = 0;
        if (s->sphereMode != 0) {
            dbPositionSetSphere(gobj, 0);
        }
    }
    return gobj;
}

void dbPositionResetCursor(void) {

    DbPosWork* s = &dbPosWork;
    void* cobj;
    DbPosData* d;
    s32 mode;
    Vec3 dir;
    Vec3 up;
    Vec3 tmp;
    Vec3 interest;
    f32 len;
    DbPosData* d2;

    d = s->cursor->user_data;
    mode = d->sphereMode;
    if (mode != 0) {
        dbPositionClearSphere(s->cursor, 0);
    }
    cobj = camGetCObj(0);
    HSD_CObjGetInterest(cobj, &interest);
    HSD_CObjGetEyePosition(cobj, &d->pos);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    dir.x = interest.x - d->pos.x;
    dir.y = interest.y - d->pos.y;
    dir.z = interest.z - d->pos.z;
    len = PSVECMag(&dir);
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    lbvector_CrossNormalize(&up, &dir, &tmp);
    lbvector_CrossNormalize(&dir, &tmp, &up);
    dbPosWork.camDist = len;
    d->pos.x = dir.x * dbPosWork.camDist + d->pos.x;
    d->pos.y = dir.y * s->camDist + d->pos.y;
    d->pos.z = dir.z * s->camDist + d->pos.z;
    if (mode != 0) {
        dbPositionSetSphere(s->cursor, 0);
    }
    d2 = s->cursor->user_data;
    d2->sideColor = lbnet_sideAxisColor;
    d2->upColor = lbnet_upAxisColor;
    d2->fwdColor = lbnet_fwdAxisColor;
}

static inline HSD_GObj* createPositionObj(DbPosPoint* e) {

    DbPosWork* s = &dbPosWork;
    HSD_GObj* gobj;
    DbPosData* d;
    DbPosData* d2;
    GXColor* p;
    GXColor** tbl;

    gobj = GObj_Create(0x22, 0x3E, 0);
    if (gobj != NULL) {
        GObj_SetupGXLink(gobj, dbPositionDraw, 0x22, 1);
        d = HSD_ObjAlloc(&dbpos_data_alloc_data);
        if (d == NULL) {
            OSReport("**** Coldn't Alloc Position Data(%d)!!\n", e->index);
            __assert("dbposition.c", 0x6FD, "0");
        }
        GObj_InitUserData(gobj, 0x22, dbPositionFreeData, d);
        d->gobj = gobj;
        d->index = e->index;
        d->id = e->id;
        d->xC = -1;
        d->x10 = 0.0f;
        d->kind = e->kind;
        d->up = e->up;
        d->fwd = e->fwd;
        d->pos = e->pos;
        d->savedUp = d->up;
        d->savedFwd = d->fwd;
        d->savedPos = d->pos;
        d->move.x = d->move.y = d->move.z = 0.0f;
        d->sphere = NULL;
        memset(&d->blinkOn, 0, 0xC);
        tbl = dbpos_kind_colors;
        p = tbl[e->kind];
        d2 = gobj->user_data;
        d2->sideColor = *p;
        d2->upColor = *p;
        d2->fwdColor = *p;
        d2 = gobj->user_data;
        d2->hidden = 0;
        if (s->sphereMode != 0) {
            dbPositionSetSphere(gobj, 0);
        }
    }
    return gobj;
}

HSD_GObj* dbPositionCreateCursor(s32 unused, s32 index, s32 kind) {

    DbPosWork* s;
    f32 len;
    void* cobj;
    HSD_GObj* gobj;
    Vec3 tmp2;
    DbPosPoint e;
    Vec3 tmp;
    Vec3 interest;

    cobj = camGetCObj(0);
    HSD_CObjGetInterest(cobj, &interest);
    HSD_CObjGetEyePosition(cobj, &e.pos);
    e.up.x = 0.0f;
    e.up.y = 1.0f;
    e.up.z = 0.0f;
    e.fwd.x = interest.x - e.pos.x;
    e.fwd.y = interest.y - e.pos.y;
    e.fwd.z = interest.z - e.pos.z;
    len = PSVECMag(&e.fwd);
    lbvector_NormalizeWithAxisFallback(&e.fwd, &e.fwd);
    lbvector_CrossNormalize(&e.up, &e.fwd, &tmp);
    lbvector_CrossNormalize(&e.fwd, &tmp, &e.up);
    s = &dbPosWork;
    s->camDist = len;
    if (s->kind == 3 || s->kind == 6) {
        e.up.z = 0.0f;
        e.up.x = 0.0f;
        e.up.y = 1.0f;
        lbvector_CrossNormalize(&e.up, &e.fwd, &tmp2);
        lbvector_CrossNormalize(&tmp2, &e.up, &e.fwd);
    }
    e.pos.x = e.fwd.x * s->camDist + e.pos.x;
    e.pos.y = e.fwd.y * s->camDist + e.pos.y;
    e.pos.z = e.fwd.z * s->camDist + e.pos.z;
    e.index = index;
    e.kind = kind;
    gobj = createPositionObj(&e);
    dbPosWork.cur = gobj;
    return gobj;
}

HSD_GObj* dbPositionRequest(void) {

    DbPosWork* s = &dbPosWork;
    DbPosPoint* e;
    DbPosData* d;

    if (s->cur == NULL) {
        return NULL;
    }
    if (s->index > 500) {
        OSReport("***** DbPosition couldn't request!(Max)\n");
        __assert("dbposition.c", 0x796, "0");
    }
    d = s->cur->user_data;
    d->xC = -1;
    d->x10 = 0.0f;
    e = &s->points[s->kind][s->index];
    e->index = s->index;
    e->id = s->nextId;
    e->xC = d->xC;
    e->x10 = d->x10;
    e->kind = s->kind;
    e->pos = d->pos;
    e->up = d->up;
    e->fwd = d->fwd;
    if (e->gobj == NULL) {
        e->gobj = createPositionObj(e);
    }
    return e->gobj;
}

void dbPositionFreeData(void* data) {

    dbPositionFreeSphere(data);
    HSD_ObjFree(&dbpos_data_alloc_data, data);
}

void dbPositionFree(HSD_GObj* gobj) {

    if (gobj->user_data == NULL) {
        OSReport("**** Not Found DbPosition Struct!!\n");
        __assert("dbposition.c", 0x7CB, "0");
    }
    HSD_GObjFree(gobj);
}

void dbPositionDelete(HSD_GObj* gobj) {

    DbPosWork* s = &dbPosWork;
    DbPosData* d = gobj->user_data;
    if (d == NULL) {
        OSReport("**** Not Found DbPosition Struct!!\n");
        __assert("dbposition.c", 0x7DB, "0");
    }
    dbPositionFree(gobj);
    memset(&s->points[s->kind][d->index], 0, 0x3C);
}

void dbPositionFreeAll(void) {
    HSD_GObj* next;
    HSD_GObj* cur = HSD_GObjPLinkHead[62];
    while (cur != NULL) {
        next = cur->next;
        dbPositionFree(cur);
        cur = next;
    }
}

void dbPositionFreeSphere(DbPosData* d) {

    if (d->sphere != NULL) {
        mpFreeSphereHandle(d->sphere);
        d->sphere = NULL;
    }
}

void dbPositionSetSphere(HSD_GObj* gobj, s32 arg1) {

    DbPosData* d2;
    DbPosData* d;
    Vec3 v;
    DbPosSphere* sf;
    f32 h;
    s32 mode;
    d = gobj->user_data;
    if (d->sphereMode == 1) {
        if (d->sphere != NULL) {
            mpFreeSphereHandle(d->sphere);
            d->sphere = NULL;
        }
        d->sphereMode = 2;
    } else {
        d->sphereMode = 1;
    }
    d2 = gobj->user_data;
    d2->sphere = mpAllocSphereHandle(0);
    d2 = gobj->user_data;
    mode = d->sphereMode;
    sf = &dbpos_sphere;
    v.x = sf->offset.x;
    v.y = sf->offset.y;
    v.z = sf->offset.z;
    h = sf->radius;
    if (mode == 2) {
        v.y += h;
    }
    mpInitSphere(d2->sphere, &d2->pos, &d2->fwd, &d2->up, &v, 0, h, 0.0f);
    if (arg1 == 1) {
        dbPosWork.sphereMode = (s8)d->sphereMode;
    }
}

void dbPositionClearSphere(HSD_GObj* gobj, s32 arg1) {

    DbPosData* d = gobj->user_data;
    d->sphereMode = 0;
    if (d->sphere != NULL) {
        mpFreeSphereHandle(d->sphere);
        d->sphere = NULL;
    }
    if (arg1 == 1) {
        dbPosWork.sphereMode = 0;
    }
}

/* Stand-in for a helper that the linker removed: it created the -1.0f / 10.0f / 0.4f literals before
   dbPositionAlignToGround's int->float magic (the pool's order). */
f32 dbposition_stripped_pool_seed(f32 v) { return (v * 0.4f + 10.0f) * -1.0f; }

/* The int->float conversion here creates the compiler-anonymous 2^52 magic double at .sdata2 pool offset 0x20. */
void dbPositionAlignToGround(HSD_GObj* gobj) {

    DbPosData* d;
    Vec3 out;
    Vec3 from;
    Vec3 to;
    Vec3 tmp;
    Vec3 ofs;
    f32 res;
    if (gobj != NULL) {
        d = gobj->user_data;
        from = d->pos;
        ofs.x = 0.0f;
        ofs.z = 0.0f;
        to.x = d->pos.x - ofs.x;
        to.y = d->pos.y - 10.0f;
        to.z = d->pos.z - ofs.z;
        res = EnvColl_Raycast(&from, &to, &out);
        if (-1.0f != res) {
            grGetFaceNormal(res, &d->up);
            lbvector_CrossNormalize(&d->up, &d->fwd, &tmp);
            lbvector_CrossNormalize(&tmp, &d->up, &d->fwd);
        }
    }
}

void dbPositionResetAxes(HSD_GObj* gobj) {
    DbPosData* d;
    if (gobj != NULL) {
        d = gobj->user_data;
        d->up.x = 0.0f;
        d->up.y = 1.0f;
        d->up.z = 0.0f;
        d->fwd.x = 0.0f;
        d->fwd.y = 0.0f;
        d->fwd.z = -1.0f;
    }
}

void dbPositionReload(HSD_GObj* gobj) {

    DbPosData* d;
    if (gobj != NULL) {
        d = gobj->user_data;
        switch (d->kind) {
        case 0:
            grGetStartpos(d->index, &d->pos, &d->fwd, &d->up);
            break;
        case 1:
            grGetEnemypos(d->index, &d->pos, &d->fwd, &d->up);
            break;
        case 2:
            grGetItempos(d->index, &d->pos, &d->fwd, &d->up);
            break;
        case 4:
            grGetEventpos(d->index, &d->pos, &d->fwd, &d->up);
            break;
        case 5:
            grGetVehiclepos(d->index, &d->pos, &d->fwd, &d->up);
            break;
        case 7:
            grGetGlobalDeadPos(d->index, &d->pos, &d->fwd, &d->up);
            break;
        case 8:
            grGetYakumonopos(d->index, &d->pos, &d->fwd, &d->up);
            break;
        }
    }
}

void dbPositionCalcRotatedCorners(Vec3* out0, Vec3* out1) {

    DbPosWork* s = &dbPosWork;
    Vec3 da;
    Vec3 db;
    Vec3 axis = {0.0f, 0.0f, -1.0f};
    DbPosData* a;
    DbPosData* b;
    f32 la;
    f32 bx;
    f32 tx;
    f32 bz;
    f32 mx;
    f32 by;
    f32 ty;
    f32 tz;
    f32 ax;
    f32 ang;
    f32 ay;
    f32 my;
    f32 az;
    f32 lb;
    f32 mz;

    if (s->cur != s->cursor) {
        a = s->cur->user_data;
        b = s->pair->user_data;
        ax = a->pos.x;
        bx = b->pos.x;
        by = b->pos.y;
        ay = a->pos.y;
        bz = b->pos.z;
        az = a->pos.z;
        tx = bx - ax;
        ty = by - ay;
        tz = bz - az;
        tx *= 0.5f;
        ty *= 0.5f;
        tz *= 0.5f;
        mx = ax + tx;
        my = ay + ty;
        mz = az + tz;
        da.x = ax - mx;
        da.y = ay - my;
        da.z = az - mz;
        db.x = bx - mx;
        db.y = by - my;
        db.z = bz - mz;
        la = PSVECMag(&da);
        lb = PSVECMag(&db);
        ang = lbvector_AngleBetween(&axis, &a->fwd);
        lbvector_RotateAboutAxis(&da, &a->up, ang);
        lbvector_RotateAboutAxis(&db, &b->up, ang);
        lbvector_NormalizeWithAxisFallback(&da, &da);
        lbvector_NormalizeWithAxisFallback(&db, &db);
        out0->x = da.x * la + mx;
        out0->y = da.y * la + my;
        out0->z = da.z * la + mz;
        out1->x = db.x * lb + mx;
        out1->y = db.y * lb + my;
        out1->z = db.z * lb + mz;
    }
}

void dbPositionCommitAreaDir(void) {
    DbPosWork* s = &dbPosWork;
    DbPosPoint* e;
    DbPosPoint* other;
    DbPosData* d;
    if (s->cur == s->cursor) {
        return;
    }
    e = &s->points[s->kind][s->index];
    if (s->index % 2) {
        other = e - 1;
    } else {
        other = e + 1;
    }
    d = s->cur->user_data;
    e->fwd = d->fwd;
    other->fwd = d->fwd;
    s->x2C = 0.0f;
}

static inline void cycleSphere(HSD_GObj* gobj, s32 arg1, Vec3* vp) {

    DbPosData* d2;
    DbPosData* d;
    DbPosSphere* sf;
    f32 h;
    s32 mode;
    d = gobj->user_data;
    if (d->sphereMode == 1) {
        if (d->sphere != NULL) {
            mpFreeSphereHandle(d->sphere);
            d->sphere = NULL;
        }
        d->sphereMode = 2;
    } else {
        d->sphereMode = 1;
    }
    getPosData(gobj)->sphere = mpAllocSphereHandle(0);
    d2 = gobj->user_data;
    mode = d->sphereMode;
    sf = &dbpos_sphere;
    vp->x = sf->offset.x;
    vp->y = sf->offset.y;
    vp->z = sf->offset.z;
    h = sf->radius;
    if (mode == 2) {
        vp->y += h;
    }
    mpInitSphere(d2->sphere, &d2->pos, &d2->fwd, &d2->up, vp, 0, h, 0.0f);
    if (arg1 == 1) {
        dbPosWork.sphereMode = (s8)d->sphereMode;
    }
}

static inline f32 calcMoveSpeed(DbPosWork* s) {
    f32 v = s->camDist / 10.0f;
    if (v < 0.4f) {
        v /= 10.0f;
    }
    return v;
}

static inline void updateSphereBySpeed(DbPosWork* s, DbPosData* d, f32 v, Vec3* vp) {
    if (v > 10.0f) {
        if (d->sphereMode) {
            dbPositionClearSphere(s->cur, 0);
        }
    } else if (s->sphereMode && !d->sphereMode) {
        cycleSphere(s->cur, 0, vp);
    }
}

static inline f32 getMoveSpeed(Vec3* vp) {
    DbPosWork* s = &dbPosWork;
    DbPosData* d = s->cur->user_data;
    f32 v;
    if (s->cur == NULL) {
        v = 0.0f;
    } else {
        v = calcMoveSpeed(s);
        updateSphereBySpeed(s, d, v, vp);
    }
    return v;
}

static inline void stopObj(HSD_GObj* gobj, s32 arg1) {

    DbPosData* d = getPosData(gobj);
    d->sphereMode = 0;
    if (d->sphere != NULL) {
        mpFreeSphereHandle(d->sphere);
        d->sphere = NULL;
    }
    if (arg1 == 1) {
        dbPosWork.sphereMode = 0;
    }
}

static inline void startObj(HSD_GObj* gobj, s32 arg1, Vec3* vp) {

    DbPosData* d2;
    DbPosData* d;
    DbPosSphere* sf;
    f32 h;
    s32 mode;
    d = getPosData(gobj);
    if (d->sphereMode == 1) {
        if (d->sphere != NULL) {
            mpFreeSphereHandle(d->sphere);
            d->sphere = NULL;
        }
        d->sphereMode = 2;
    } else {
        d->sphereMode = 1;
    }
    getPosData(gobj)->sphere = mpAllocSphereHandle(0);
    d2 = gobj->user_data;
    mode = d->sphereMode;
    sf = &dbpos_sphere;
    vp->x = sf->offset.x;
    vp->y = sf->offset.y;
    vp->z = sf->offset.z;
    h = sf->radius;
    if (mode == 2) {
        vp->y += h;
    }
    mpInitSphere(d2->sphere, &d2->pos, &d2->fwd, &d2->up, vp, 0, h, 0.0f);
    if (arg1 == 1) {
        dbPosWork.sphereMode = (s8)d->sphereMode;
    }
}

static inline void checkMode(DbPosWork* s, DbPosData* d, f32 v, Vec3* vp) {
    if (v > 10.0f) {
        if (d->sphereMode) {
            stopObj(s->cur, 0);
        }
    } else if (s->sphereMode && !d->sphereMode) {
        startObj(s->cur, 0, vp);
    }
}

static inline f32 getStickSpeed(Vec3* vp) {
    DbPosWork* s = &dbPosWork;
    DbPosData* d = s->cur->user_data;
    f32 v;
    if (s->cur == NULL) {
        v = 0.0f;
    } else {
        v = calcMoveSpeed(s);
        checkMode(s, d, v, vp);
    }
    return v;
}

static inline void rotateAreaPair(f32 ang) {

    DbPosWork* s = &dbPosWork;
    DbPosData* a;
    DbPosData* b;
    if (s->cur != s->cursor) {
        s->area_rotated = 1;
        b = s->pair->user_data;
        a = s->cur->user_data;
        lbvector_RotateAboutAxis(&a->fwd, &a->up, ang);
        lbvector_RotateAboutAxis(&b->fwd, &b->up, ang);
        lbvector_NormalizeWithAxisFallback(&a->fwd, &a->fwd);
        lbvector_NormalizeWithAxisFallback(&b->fwd, &b->fwd);
    }
}

static inline void resetCursorPos(Vec3* vp) {
    DbPosWork* s = &dbPosWork;
    DbPosData* a;
    s32 mode;
    if (s->cur != s->cursor) {
        a = s->cursor->user_data;
        mode = a->sphereMode;
        if (mode != 0) {
            dbPositionClearSphere(s->cursor, 0);
        }
        a->pos = *(Vec3*)((u8*)s->points + s->kind * 0x7530 + s->index * 0x3C + 0x30);
        if (mode != 0) {
            cycleSphere(s->cursor, 0, vp);
        }
        a = s->cursor->user_data;
        a->sideColor = lbnet_sideAxisColor;
        a->upColor = lbnet_upAxisColor;
        a->fwdColor = lbnet_fwdAxisColor;
    }
}

static inline void snapToGround(HSD_GObj* gobj, Vec3* from, Vec3* to, Vec3* out, Vec3* tmp) {

    DbPosData* a = gobj->user_data;
    f32 res;
    Vec3 ofs;
    *from = a->pos;
    ofs.x = 0.0f;
    ofs.z = 0.0f;
    to->x = a->pos.x - ofs.x;
    to->y = a->pos.y - 10.0f;
    to->z = a->pos.z - ofs.z;
    res = EnvColl_Raycast(from, to, out);
    if (-1.0f != res) {
        grGetFaceNormal(res, &a->up);
        lbvector_CrossNormalize(&a->up, &a->fwd, tmp);
        lbvector_CrossNormalize(tmp, &a->up, &a->fwd);
    }
}

static inline void alignToCamera(DbPosData* d, Vec3* interest, Vec3* eye, Vec3* up, Vec3* dir, Vec3* tmp) {

    void* cobj = camGetCObj(0);
    HSD_CObjGetInterest(cobj, interest);
    HSD_CObjGetEyePosition(cobj, eye);
    up->x = 0.0f;
    up->y = 1.0f;
    up->z = 0.0f;
    dir->x = interest->x - eye->x;
    dir->y = interest->y - eye->y;
    dir->z = interest->z - eye->z;
    PSVECMag(dir);
    lbvector_NormalizeWithAxisFallback(dir, dir);
    lbvector_CrossNormalize(up, dir, tmp);
    lbvector_CrossNormalize(dir, tmp, up);
    d->up = *up;
    d->fwd = *dir;
}

static inline f32 getStickMoveSpeed(Vec3* vp) { return getStickSpeed(vp); }
void dbPositionMoveArea(DbPosData* data) {

    DbPosWork* s = &dbPosWork;
    DbPosWork* s2;
    Vec3 dir;
    Vec3 up;
    Vec3 eye;
    Vec3 stick;
    Vec3 side;
    Vec3 tmp;
    Vec3 interest;
    Vec3 sTmp;
    Vec3 sTo;
    Vec3 sFrom;
    Vec3 sOut;
    Vec3 interest3;
    Vec3 dir2;
    Vec3 up2;
    Vec3 pos;
    Vec3 eye2;
    Vec3 v1;
    Vec3 interest2;
    Vec3 v2;
    Vec3 v4;
    Vec3 v3;
    f32 spd2;
    void* cobj1;
    void* cobj2;
    void* cobj3;
    f32 res;
    f32 fx;
    f32 len;
    DbPosData* a;
    f32 spd;
    f32 mag;
    f32 fy;
    f32 zero;

    if (db_ButtonsDown(s->port) & 0x20) {
        if (db_ButtonsPressed(s->port) & 0x800) {
            alignToCamera(data, &interest, &eye, &up, &dir, &tmp);
        }
        if ((db_ButtonsPressed(s->port) & 0x400) && s->cur != NULL) {
            snapToGround(s->cur, &sFrom, &sTo, &sOut, &sTmp);
        }
        zero = 0.0f;
        if (s->stickX != zero) {
            if (s->stickX > zero) {
                rotateAreaPair(0.017453292f);
            } else {
                rotateAreaPair(-0.017453292f);
            }
        }
    }
    if (db_ButtonsDown(s->port) & 0x40) {
        if (db_ButtonsPressed(s->port) & 0x10) {
            if (data->sphereMode == 2) {
                dbPositionClearSphere(s->cur, 1);
            } else {
                cycleSphere(s->cur, 1, &v1);
            }
        }
        if (db_ButtonsPressed(s->port) & 0x800) {
            data->move.x = -1.0f * (data->pos.x - (s32)data->pos.x);
            data->move.y = -1.0f * (data->pos.y - (s32)data->pos.y);
            data->move.z = -1.0f * (data->pos.z - (s32)data->pos.z);
        }
        if (db_ButtonsPressed(s->port) & 0x400) {
            resetCursorPos(&v2);
            s->cur = s->cursor;
            s->pair = NULL;
            dbPositionSelectFree();
        }
    }
    if (db_ButtonsDown(s->port) & 0x400) {
        zero = 0.0f;
        if (s->stickX != zero || s->stickY != zero) {
            stick.x = s->stickX;
            stick.y = s->stickY;
            stick.z = 0.0f;
            mag = lbvector_NormalizeWithAxisFallback(&stick, &stick);
            spd = getStickMoveSpeed(&v3);
            mag *= spd;
            stick.x *= mag;
            stick.y *= mag;
            stick.z *= mag;
            cobj2 = getMainCObj();
            HSD_CObjGetInterest(cobj2, &interest3);
            HSD_CObjGetEyePosition(cobj2, &eye);
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            dir.x = interest3.x - eye.x;
            dir.y = interest3.y - eye.y;
            dir.z = interest3.z - eye.z;
            PSVECMag(&dir);
            lbvector_NormalizeWithAxisFallback(&dir, &dir);
            lbvector_CrossNormalize(&dir, &up, &side);
            dir.y = 0.0f;
            if (0.0f == PSVECMag(&dir)) {
                dir = up;
            } else {
                lbvector_NormalizeWithAxisFallback(&dir, &dir);
            }
            fy = stick.y;
            data->move.x = dir.x * fy;
            data->move.y = dir.y * fy;
            data->move.z = dir.z * fy;
            fx = stick.x;
            side.x *= fx;
            side.y *= fx;
            side.z *= fx;
            data->move.x += side.x;
            data->move.y += side.y;
            data->move.z += side.z;
        }
        if ((db_ButtonsPressed(s->port) & 0x40) && s->cur != s->cursor && s->index < s->count[s->kind]) {
            if (s->cur != NULL) {
                a = s->cur->user_data;
                a->pos = a->savedPos;
                a->up = a->savedUp;
                a->fwd = a->savedFwd;
            }
            s2 = &dbPosWork;
            if (s2->cur != NULL) {
                a = s2->cur->user_data;
                pos = a->pos;
                cobj3 = getMainCObj();
                HSD_CObjGetInterest(cobj3, &interest2);
                HSD_CObjGetEyePosition(cobj3, &eye2);
                up2.x = 0.0f;
                up2.y = 1.0f;
                up2.z = 0.0f;
                dir2.x = interest2.x - eye2.x;
                dir2.y = interest2.y - eye2.y;
                dir2.z = interest2.z - eye2.z;
                len = PSVECMag(&dir2);
                lbvector_NormalizeWithAxisFallback(&dir2, &dir2);
                dbPosWork.camDist = len;
                eye2.x = -dir2.x * dbPosWork.camDist + pos.x;
                eye2.y = -dir2.y * dbPosWork.camDist + pos.y;
                eye2.z = -dir2.z * dbPosWork.camDist + pos.z;
                dbCameraLookAt(&eye2, &pos, &up2);
            }
        }
    }
    if (db_ButtonsDown(s->port) & 0x800) {
        mag = 0.0f;
        if (s->stickY != mag) {
            mag = getMoveSpeed(&v4);
            data->move.y = s->stickY * mag + data->move.y;
        }
    }
}

void dbPositionMovePoint(DbPosData* data) {

    DbPosWork* s = &dbPosWork;
    DbPosWork* s2;
    Vec3 dir;
    Vec3 up;
    Vec3 side2;
    Vec3 eye;
    Vec3 stick;
    Vec3 side;
    Vec3 tmp;
    Vec3 interest;
    Vec3 sTmp;
    Vec3 sTo;
    Vec3 sFrom;
    Vec3 sOut;
    Vec3 interest3;
    Vec3 dir2;
    Vec3 up2;
    Vec3 pos;
    Vec3 eye2;
    Vec3 v1;
    Vec3 interest2;
    Vec3 v2;
    Vec3 v4;
    Vec3 v3;
    f32 spd2;
    void* cobj1;
    void* cobj2;
    void* cobj3;
    f32 res;
    f32 fx;
    f32 len;
    DbPosData* a;
    f32 spd;
    f32 mag;
    f32 fy;
    f32 zero;

    if (db_ButtonsDown(s->port) & 0x20) {
        if (db_ButtonsPressed(s->port) & 0x800) {
            alignToCamera(data, &interest, &eye, &up, &dir, &tmp);
        }
        if ((db_ButtonsPressed(s->port) & 0x400) && s->cur != NULL) {
            snapToGround(s->cur, &sFrom, &sTo, &sOut, &sTmp);
        }
        db_ButtonsPressed(s->port);
        zero = 0.0f;
        if (s->stickX != zero || s->stickY != zero) {
            dir = data->fwd;
            up = data->up;
            lbvector_RotateAboutAxis(&dir, &up, 0.02f * -s->stickX);
            lbvector_NormalizeWithAxisFallback(&dir, &dir);
            lbvector_CrossNormalize(&up, &dir, &side2);
            lbvector_RotateAboutAxis(&dir, &side2, 0.02f * s->stickY);
            lbvector_NormalizeWithAxisFallback(&dir, &dir);
            lbvector_CrossNormalize(&dir, &side2, &up);
            data->fwd = dir;
            data->up = up;
        }
    }
    if (db_ButtonsDown(s->port) & 0x40) {
        if (db_ButtonsPressed(s->port) & 0x10) {
            if (data->sphereMode == 2) {
                dbPositionClearSphere(s->cur, 1);
            } else {
                cycleSphere(s->cur, 1, &v1);
            }
        }
        if (db_ButtonsPressed(s->port) & 0x800) {
            data->move.x = -1.0f * (data->pos.x - (s32)data->pos.x);
            data->move.y = -1.0f * (data->pos.y - (s32)data->pos.y);
            data->move.z = -1.0f * (data->pos.z - (s32)data->pos.z);
        }
        if (db_ButtonsPressed(s->port) & 0x400) {
            resetCursorPos(&v2);
            s->cur = s->cursor;
            s->pair = NULL;
            dbPositionSelectFree();
        }
    }
    if (db_ButtonsDown(s->port) & 0x400) {
        zero = 0.0f;
        if (s->stickX != zero || s->stickY != zero) {
            stick.x = s->stickX;
            stick.y = s->stickY;
            stick.z = 0.0f;
            mag = lbvector_NormalizeWithAxisFallback(&stick, &stick);
            spd = getStickMoveSpeed(&v3);
            mag *= spd;
            stick.x *= mag;
            stick.y *= mag;
            stick.z *= mag;
            cobj2 = getMainCObj();
            HSD_CObjGetInterest(cobj2, &interest3);
            HSD_CObjGetEyePosition(cobj2, &eye);
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            dir.x = interest3.x - eye.x;
            dir.y = interest3.y - eye.y;
            dir.z = interest3.z - eye.z;
            PSVECMag(&dir);
            lbvector_NormalizeWithAxisFallback(&dir, &dir);
            lbvector_CrossNormalize(&dir, &up, &side);
            dir.y = 0.0f;
            if (0.0f == PSVECMag(&dir)) {
                dir = up;
            } else {
                lbvector_NormalizeWithAxisFallback(&dir, &dir);
            }
            fy = stick.y;
            data->move.x = dir.x * fy;
            data->move.y = dir.y * fy;
            data->move.z = dir.z * fy;
            fx = stick.x;
            side.x *= fx;
            side.y *= fx;
            side.z *= fx;
            data->move.x += side.x;
            data->move.y += side.y;
            data->move.z += side.z;
        }
        if ((db_ButtonsPressed(s->port) & 0x40) && s->cur != s->cursor && s->index < s->count[s->kind]) {
            if (s->cur != NULL) {
                a = s->cur->user_data;
                a->pos = a->savedPos;
                a->up = a->savedUp;
                a->fwd = a->savedFwd;
            }
            s2 = &dbPosWork;
            if (s2->cur != NULL) {
                a = s2->cur->user_data;
                pos = a->pos;
                cobj3 = getMainCObj();
                HSD_CObjGetInterest(cobj3, &interest2);
                HSD_CObjGetEyePosition(cobj3, &eye2);
                up2.x = 0.0f;
                up2.y = 1.0f;
                up2.z = 0.0f;
                dir2.x = interest2.x - eye2.x;
                dir2.y = interest2.y - eye2.y;
                dir2.z = interest2.z - eye2.z;
                len = PSVECMag(&dir2);
                lbvector_NormalizeWithAxisFallback(&dir2, &dir2);
                dbPosWork.camDist = len;
                eye2.x = -dir2.x * dbPosWork.camDist + pos.x;
                eye2.y = -dir2.y * dbPosWork.camDist + pos.y;
                eye2.z = -dir2.z * dbPosWork.camDist + pos.z;
                dbCameraLookAt(&eye2, &pos, &up2);
            }
        }
    }
    if (db_ButtonsDown(s->port) & 0x800) {
        spd2 = 0.0f;
        if (s->stickY != spd2) {
            spd2 = getMoveSpeed(&v4);
            data->move.y = s->stickY * spd2 + data->move.y;
        }
    }
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

void dbPositionMove(void) {

    Vec3 tmp1;
    Vec3 tmp2;
    Vec3 b;
    Vec3 a;
    Vec3 out;
    Vec3 d;
    Vec3 up;
    Vec3 pos;
    Vec3 eye;
    Vec3 interest;
    Vec3 ofs;
    DbPosWork* g = &dbPosWork;
    DbPosData* user;
    DbPosData* sub;
    HSD_PadStatus* pad;
    f32 r;
    f32 dist;
    void* cobj;
    f32 zero;

    if (g->cur == NULL) {
        return;
    }
    user = g->cur->user_data;
    if (g->blink) {
        dbPositionBlink(g->cur, 3, -1);
        if (g->pair != NULL) {
            dbPositionBlink(g->pair, 3, -1);
        }
        return;
    }
    pad = HSD_PadMasterStatus;
    pad = &pad[(u8)g->port];
    g->stickX = pad->nml_stickX;
    g->stickY = pad->nml_stickY;
    g->subStickX = pad->nml_subStickX;
    g->subStickY = pad->nml_subStickY;
    if (ABS(g->stickX) <= 0.28f) {
        g->stickX = 0.0f;
    }
    if (ABS(g->stickY) <= 0.28f) {
        g->stickY = 0.0f;
    }
    if (ABS(g->subStickX) <= 0.28f) {
        g->subStickX = 0.0f;
    }
    if (ABS(g->subStickY) <= 0.28f) {
        g->subStickY = 0.0f;
    }
    if (ABS(g->stickX) > 0.9f) {
        g->stickX = g->stickX < 0.0f ? -0.9f : 0.9f;
    }
    if (ABS(g->stickY) > 0.9f) {
        g->stickY = g->stickY < 0.0f ? -0.9f : 0.9f;
    }
    if (ABS(g->subStickX) > 0.9f) {
        g->subStickX = g->subStickX < 0.0f ? -0.9f : 0.9f;
    }
    if (ABS(g->subStickY) > 0.9f) {
        g->subStickY = g->subStickY < 0.0f ? -0.9f : 0.9f;
    }
    user->move.x = user->move.y = user->move.z = 0.0f;
    if (g->isArea) {
        dbPositionMoveArea((void*)user);
    } else {
        dbPositionMovePoint((void*)user);
    }
    user->pos.x += user->move.x;
    user->pos.y += user->move.y;
    user->pos.z += user->move.z;
    if (user->sphereMode) {
        DbPosWork* g2;
        g2 = &dbPosWork;
        sub = user->gobj->user_data;
        mpUpdateSweptSphereSegment(sub->sphere, &sub->pos, &sub->fwd, &sub->up, 0, 0.0f,
                    -1.0f);
        mpRunDefaultCollisionResponse(sub->sphere);
        mpGetSphereOwnerPos(sub->sphere, &sub->pos);
        if (dbPosWork.isArea && !g2->area_rotated) {
            if (g2->cur == g2->cursor) {
                if (g2->cur != NULL) {
                    DbPosData* cd = g2->cur->user_data;
                    cd->up.x = 0.0f;
                    cd->up.y = 1.0f;
                    cd->up.z = 0.0f;
                    cd->fwd.x = 0.0f;
                    cd->fwd.y = 0.0f;
                    cd->fwd.z = -1.0f;
                }
            } else {
                sub->up.x = 0.0f;
                sub->up.y = 1.0f;
                sub->up.z = 0.0f;
                lbvector_CrossNormalize(&sub->up, &sub->fwd, &tmp1);
                lbvector_CrossNormalize(&tmp1, &sub->up, &sub->fwd);
            }
        }
        {
            HSD_GObj* gobj = user->gobj;
            sub = gobj->user_data;
            if (sub->sphere->contacts.report->bykind[MpCollKind_Under].n != 0 && gobj != NULL) {
                a = sub->pos;
                ofs.x = 0.0f;
                ofs.z = 0.0f;
                b.x = sub->pos.x - ofs.x;
                b.y = sub->pos.y - 10.0f;
                b.z = sub->pos.z - ofs.z;
                r = EnvColl_Raycast(&a, &b, &out);
                if (-1.0f != r) {
                    grGetFaceNormal(r, &sub->up);
                    lbvector_CrossNormalize(&sub->up, &sub->fwd, &tmp2);
                    lbvector_CrossNormalize(&tmp2, &sub->up, &sub->fwd);
                }
            }
        }
    }
    zero = 0.0f;
    if (user->move.x != zero || user->move.y != zero || user->move.z != zero)
    {
        g->redraw = 1;
        {
            DbPosWork* s2 = &dbPosWork;
            if (s2->cur != NULL) {
                DbPosData* cd = s2->cur->user_data;
                pos = cd->pos;
                cobj = camGetCObj(0);
                HSD_CObjGetInterest(cobj, &interest);
                HSD_CObjGetEyePosition(cobj, &eye);
                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                d.x = interest.x - eye.x;
                d.y = interest.y - eye.y;
                d.z = interest.z - eye.z;
                dist = PSVECMag(&d);
                lbvector_NormalizeWithAxisFallback(&d, &d);
                dbPosWork.camDist = dist;
                eye.x = -d.x * dbPosWork.camDist + pos.x;
                eye.y = -d.y * dbPosWork.camDist + pos.y;
                eye.z = -d.z * dbPosWork.camDist + pos.z;
                dbCameraLookAt(&eye, &pos, &up);
            }
        }
    }
}

void dbPositionBlinkReset(HSD_GObj* gobj) {

    memset(&((DbPosData*)gobj->user_data)->blinkOn, 0, 0xC);
}

s32 dbPositionBlink(HSD_GObj* gobj, s32 time, s32 count) {
    DbPosData* d = gobj->user_data;
    if (gobj != NULL) {
        if (count > 0 && d->blinkCount >= count) {
            return 0;
        }
        if (d->blinkTimer > 0) {
            d->blinkTimer--;
        } else {
            d->blinkTimer = time;
            d->blinkOn ^= 1;
            if (d->blinkOn) {
                ((DbPosData*)gobj->user_data)->hidden = 0;
            } else {
                ((DbPosData*)gobj->user_data)->hidden = 1;
                if (count > 0) {
                    d->blinkCount++;
                }
            }
        }
    }
    return 1;
}
