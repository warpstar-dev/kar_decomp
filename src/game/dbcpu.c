/* .rodata 0x80489C88: the images of setCam's `up` and dbCpuDrawAxes's x / y / z initialisers. dbCpuDrawAxes reads them
 * through the section base (...rodata.0, addend 0) where the target names lbl_80489C88 (same address). */
#include "types.h"
#include "game/dbcpu.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/memory.h"
#include "game/cmlib.h"
#include "game/lbdebug.h"
#include "game/cpwork.h"
#include "game/dbtext.h"
#include "game/grlib.h"
#include "game/dbcamera.h"
#include "game/lbnet.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/cpdata.h"
#include "game/dbmap.h"
#include "game/dbeffect.h"
DbCpu dbCpu;

void dbCpuInit(void) {
    dbCpu.active = 0;
    dbCpu.menu = NULL;
    dbCpu.x4 = 1;
    dbCpu.sel = -1;
    dbCpu.entry = -1;
    dbCpu.mode = 0;
    dbCpu.pos.z = 0.0f;
    dbCpu.pos.y = 0.0f;
    dbCpu.pos.x = 0.0f;
    dbCpu.r = 1.0f;
    dbCpu.obstacle = NULL;
    dbCpu.obstacleNum = 0;
    dbCpu.good = NULL;
    dbCpu.goodNum = 0;
    dbCpuCreateWindow();
    dbCpuCreateGObj();
}

#define INFO dbCpu

static inline void setCam(void) {
    f32 fov;

    INFO.eye.x -= INFO.interest.x;
    INFO.eye.y -= INFO.interest.y;
    INFO.eye.z -= INFO.interest.z;
    INFO.interest = INFO.pos;
    INFO.eye.x += INFO.interest.x;
    INFO.eye.y += INFO.interest.y;
    INFO.eye.z += INFO.interest.z;
    {
        Vec3 up = { 0.0f, 1.0f, 0.0f };
        fov = 80.0f;
        dbCameraSetParam(0, &INFO.eye, &INFO.interest, &up, &fov);
    }
}

static inline void setCam1(DbCpu* info) {
    if (INFO.obstacle != NULL && info->sel != -1) {
        CpObstacle* pt = &INFO.obstacle[info->sel];
        INFO.pos = pt->pos;
        INFO.r = pt->r;
        setCam();
    }
}

static inline void scaleVec(Vec3* src, Vec3* dst, f32 s) {
    dst->x = src->x * s;
    dst->y = src->y * s;
    dst->z = src->z * s;
}

static inline void setCam2(DbCpu* info) {
    if (INFO.good != NULL && info->sel != -1) {
        CpGood* pt = &INFO.good[info->sel];
        INFO.pos = pt->pos;
        INFO.r = pt->r;
        INFO.kind = pt->kind;
        setCam();
    }
}

static inline s32 getMode(void) { return INFO.mode; }
void dbCpuInput(s32 port) {
    s32 trg;
    s32 rpt;
    s32 hold;
    s32 mode;
    HSD_CObj* cobj;

    if (dbIsModeCpu()) {
        trg = db_ButtonsPressed(port);
        rpt = db_ButtonsRepeat(port);
        hold = db_ButtonsDown(port);
        if (INFO.active == 0) {
            INFO.active = 1;
            if (INFO.menu != NULL) {
                INFO.menu->flags &= ~0x40;
                INFO.menu->flags &= ~0x80;
            }
        }
        cobj = camGetCObj(0);
        HSD_CObjGetInterest(cobj, &INFO.interest);
        HSD_CObjGetEyePosition(cobj, &INFO.eye);
        mode = getMode();
        if (mode == 0) {
            if (trg & 0x40) {
                if (++INFO.entry == 5) {
                    INFO.entry = -2;
                }
            } else if (!(hold & 0x40) && (trg & 0x20)) {
                INFO.mode = 1;
            } else if (rpt & 0x400) {
                if (++INFO.sel >= cpGlobal.cpuBuffNum) {
                    INFO.sel = -1;
                }
            } else if (rpt & 0x800) {
                if (--INFO.sel < 0) {
                    INFO.sel = cpGlobal.cpuBuffNum - 1;
                }
            }
        } else if (mode == 1) {
            if (trg & 0x20) {
                INFO.mode = 2;
            } else if (rpt & 0x400) {
                s32 n = INFO.obstacleNum;
                if (++INFO.sel >= n) {
                    if (n > 0) {
                        INFO.sel = 0;
                    } else {
                        INFO.sel = -1;
                    }
                }
                setCam1(&INFO);
            } else if (rpt & 0x800) {
                if (--INFO.sel < 0) {
                    INFO.sel = INFO.obstacleNum - 1;
                }
                setCam1(&INFO);
            } else if (INFO.cmd != -1) {
                if (hold & 0x40) {
                    if (rpt & 2) {
                        if (++INFO.cmd == 5) {
                            INFO.cmd = 4;
                        }
                    } else if (rpt & 1) {
                        if (--INFO.cmd < 0) {
                            INFO.cmd = 0;
                        }
                    } else if (trg & 0x200) {
                        INFO.cmd = -1;
                    } else if (trg & 0x100) {
                        s32 sub = INFO.cmd;
                        if (sub == 0) {
                            INFO.sel = INFO.obstacleNum;
                            INFO.r = 1.0f;
                            INFO.cmd = -1;
                        } else if (sub == 1) {
                            CpObstacle* pt = &INFO.obstacle[INFO.sel];
                            INFO.pos = pt->pos;
                            INFO.r = pt->r;
                            INFO.cmd = -1;
                        } else if (sub == 2) {
                            s32 sel;
                            if (INFO.obstacle != NULL && INFO.obstacleNum > 0 && (sel = INFO.sel) != -1 && sel < INFO.obstacleNum) {
                                s32 i;
                                for (i = sel; i < INFO.obstacleNum - 1; i++) {
                                    INFO.obstacle[i] = INFO.obstacle[i + 1];
                                }
                                INFO.obstacleNum--;
                                if (INFO.sel >= INFO.obstacleNum) {
                                    INFO.sel = INFO.obstacleNum - 1;
                                }
                                setCam1(&INFO);
                            }
                        } else if (sub == 3) {
                            CpObstacle* src;
                            f32 sc = grGetStageScale();
                            s32 i;
                            INFO.obstacleNum = cpdata_GetObstacleTable(&src);
                            for (i = 0; i < INFO.obstacleNum; i++) {
                                scaleVec(&src[i].pos, &INFO.obstacle[i].pos, sc);
                                INFO.obstacle[i].r = sc * src[i].r;
                            }
                        }
                    }
                }
            } else {
                INFO.pos = INFO.interest;
                if (hold & 0x40) {
                    if (rpt & 8) {
                        INFO.r += 0.1f;
                    } else if (rpt & 4) {
                        if ((INFO.r -= 0.1f) < 1.0f) {
                            INFO.r = 1.0f;
                        }
                    } else if (trg & 0x100) {
                        INFO.obstacle[INFO.sel].pos = INFO.pos;
                        INFO.obstacle[INFO.sel].r = INFO.r;
                        if (INFO.sel == INFO.obstacleNum) {
                            INFO.obstacleNum++;
                        }
                        INFO.cmd = 0;
                    } else if (trg & 0x200) {
                        INFO.cmd = 0;
                    }
                }
            }
        } else if (mode == 2) {
            if (trg & 0x20) {
                INFO.mode = 0;
            } else if (rpt & 0x400) {
                s32 n = INFO.goodNum;
                if (++INFO.sel >= n) {
                    if (n > 0) {
                        INFO.sel = 0;
                    } else {
                        INFO.sel = -1;
                    }
                }
                setCam2(&INFO);
            } else if (rpt & 0x800) {
                if (--INFO.sel < 0) {
                    INFO.sel = INFO.goodNum - 1;
                }
                setCam2(&INFO);
            } else if (INFO.cmd != -1) {
                if (hold & 0x40) {
                    if (rpt & 2) {
                        if (++INFO.cmd == 5) {
                            INFO.cmd = 4;
                        }
                    } else if (rpt & 1) {
                        if (--INFO.cmd < 0) {
                            INFO.cmd = 0;
                        }
                    } else if (trg & 0x200) {
                        INFO.cmd = -1;
                    } else if (trg & 0x100) {
                        s32 sub = INFO.cmd;
                        if (sub == 0) {
                            INFO.sel = INFO.goodNum;
                            INFO.r = 1.0f;
                            INFO.kind = 0;
                            INFO.cmd = -1;
                        } else if (sub == 1) {
                            CpGood* pt = &INFO.good[INFO.sel];
                            INFO.pos = pt->pos;
                            INFO.r = pt->r;
                            INFO.kind = pt->kind;
                            INFO.cmd = -1;
                        } else if (sub == 2) {
                            s32 sel;
                            if (INFO.good != NULL && INFO.goodNum > 0 && (sel = INFO.sel) != -1 && sel < INFO.goodNum) {
                                s32 i;
                                for (i = sel; i < INFO.goodNum - 1; i++) {
                                    INFO.good[i] = INFO.good[i + 1];
                                }
                                INFO.goodNum--;
                                if (INFO.sel >= INFO.goodNum) {
                                    INFO.sel = INFO.goodNum - 1;
                                }
                                setCam2(&INFO);
                            }
                        } else if (sub == 3) {
                            CpGood* src;
                            f32 sc = grGetStageScale();
                            s32 i;
                            INFO.goodNum = cpdata_GetGoodTable(&src);
                            for (i = 0; i < INFO.goodNum; i++) {
                                scaleVec(&src[i].pos, &INFO.good[i].pos, sc);
                                INFO.good[i].r = sc * src[i].r;
                                INFO.good[i].kind = src[i].kind;
                            }
                        }
                    }
                }
            } else {
                INFO.pos = INFO.interest;
                if (hold & 0x40) {
                    if (rpt & 8) {
                        INFO.r += 0.1f;
                    } else if (rpt & 4) {
                        if ((INFO.r -= 0.1f) < 1.0f) {
                            INFO.r = 1.0f;
                        }
                    } else if (rpt & 1) {
                        if (--INFO.kind < 0) {
                            INFO.kind = 0;
                        }
                    } else if (rpt & 2) {
                        if (++INFO.kind >= 3) {
                            INFO.kind = 2;
                        }
                    } else if (trg & 0x100) {
                        INFO.good[INFO.sel].pos = INFO.pos;
                        INFO.good[INFO.sel].r = INFO.r;
                        INFO.good[INFO.sel].kind = INFO.kind;
                        if (INFO.sel == INFO.goodNum) {
                            INFO.goodNum++;
                        }
                        INFO.cmd = 0;
                    } else if (trg & 0x200) {
                        INFO.cmd = 0;
                    }
                }
            }
        }
        if (mode != INFO.mode) {
            s32 nm = INFO.mode;
            if (nm == 0) {
                INFO.sel = -1;
            } else if (nm == 1) {
                INFO.sel = -1;
                INFO.cmd = 0;
                if (INFO.obstacle == NULL) {
                    INFO.obstacle = HSD_Alloc(0x400);
                }
            } else if (nm == 2) {
                INFO.sel = -1;
                INFO.cmd = 0;
                if (INFO.good == NULL) {
                    INFO.good = HSD_Alloc(0x500);
                }
            }
        }
    } else if (INFO.active != 0) {
        INFO.active = 0;
        if (INFO.menu != NULL) {
            INFO.menu->flags |= 0x40;
            INFO.menu->flags |= 0x80;
        }
    }
}

extern char String__edit__1[8];

#define D dbCpu

static char* var_dbCpuModeNames[] = {
    "none ", "auto ", "race ", "city ", "zero ", "batt1",
    "batt2", "point", "death", "air", "dedede",
};
static char* var_dbCpuActionNames[] = {
    "none", "run", "freerun", "runtopush", "runtopass", "runtowait", "runtoreco",
    "pushdrift", "fly", "rail", "pushturn", "attackbox", "pickitem", "alight",
    "walk", "walktofly", "walkfly", "startdash", "suikomi", "spinturn",
    "start", "falldown", "----", "str", "l", "r", "sl",
    "sr", "cl", "cr",
};
static char* var_dbCpuGoodKindNames[] = { "pass", "push", "wait" };

/* draw colours of dbCpuDrawTarget / dbCpuDraw */
__declspec(section ".sdata") GXColor dbCpuWaypointColor = {0xBE, 0xBE, 0xBE, 0xC0};
__declspec(section ".sdata") GXColor dbCpuNavTargetColor = {0xFF, 0xFF, 0xFF, 0xC8};
__declspec(section ".sdata") GXColor dbCpuObstacleColor = {0xFF, 0x40, 0x00, 0xC0};
__declspec(section ".sdata") GXColor dbCpuGoodPassColor = {0x00, 0x40, 0xFF, 0x80};
__declspec(section ".sdata") GXColor dbCpuGoodPushColor = {0x20, 0xFF, 0x20, 0x80};
__declspec(section ".sdata") GXColor dbCpuGoodWaitColor = {0xFF, 0x9B, 0x20, 0x80};
__declspec(section ".sdata") GXColor dbCpuEditColor = {0xC0, 0x40, 0xFF, 0xC0};
__declspec(section ".sdata") GXColor dbCpuInterestColor = {0xFF, 0xFF, 0xFF, 0xDC};

void dbCpuPrint(DbgWin* m) {
    CpWork* e;

    dbEraseAllText(m);
    dbSetCursor(m, 0, 0);
    dbPutString(m, "cpu ");
    if (D.mode == 0) {
        dbPutString(m, "(%d) ", D.sel);
        if (D.sel != -1) {
            e = cpGlobal.cpuBuff[D.sel];
            dbSetCursor(m, 9, 0);
            dbPutString(m, "%s lv=%d", var_dbCpuModeNames[e->mode], e->level);
            dbSetCursor(m, 1, 1);
            dbPutString(m, "%s", var_dbCpuActionNames[e->action]);
            dbSetCursor(m, 0x11, 1);
            dbPutString(m, "(%4d %4d %s) ", e->stickX, e->stickY, (e->buttons & 0x100) ? "A" : "-");
            dbPutString(m, "id %d br %d ", e->id, e->br);
            dbSetCursor(m, 1, 2);
            dbPutString(m, "stick %s ", e->stick ? "S" : "-");
            dbPutString(m, "count %d ", e->count);
            dbPutString(m, "tlv %d ", e->tlv);
            dbPutString(m, "ignore %d ", e->ignore);
        }
    } else if (D.mode == 1) {
        dbPutString(m, "(obstacle %d/%d) ", D.sel, D.obstacleNum);
        dbSetCursor(m, 1, 1);
        switch (D.cmd) {
        case 0:
            dbPutString(m, "new");
            break;
        case 1:
            dbPutString(m, String__edit__1);
            break;
        case 2:
            dbPutString(m, "       del");
            break;
        case 3:
            dbPutString(m, "          init");
            break;
        case 4:
            dbPutString(m, "              save");
            break;
        }
        dbSetCursor(m, 0x14, 1);
        dbPutString(m, " %1.2f %1.2f %1.2f %1.1f", D.pos.x, D.pos.y, D.pos.z, D.r);
    } else if (D.mode == 2) {
        dbPutString(m, "(good %d/%d) ", D.sel, D.goodNum);
        dbSetCursor(m, 1, 1);
        switch (D.cmd) {
        case 0:
            dbPutString(m, "new");
            break;
        case 1:
            dbPutString(m, String__edit__1);
            break;
        case 2:
            dbPutString(m, "       del");
            break;
        case 3:
            dbPutString(m, "          init");
            break;
        case 4:
            dbPutString(m, "              save");
            break;
        }
        dbSetCursor(m, 0x14, 1);
        dbPutString(m, " %1.2f %1.2f %1.2f %1.1f %s", D.pos.x, D.pos.y, D.pos.z, D.r, var_dbCpuGoodKindNames[D.kind]);
    }
}

__declspec(section ".sdata") static char String__edit__1[8] = "   edit";

__declspec(section ".data") static char pad_8049E104[4] = { 0 };

void dbCpuCreateWindow(void) {
    GXColor fg = {0, 0, 0, 0x80};
    GXColor bg = {0xFF, 0xFF, 0xFF, 0xFF};
    DbgWin* menu;

    if (dbCpu.menu == NULL) {
        menu = dbCreateTextWindow(0, 0, 0x14, 0x39, 3, dbCpuPrint);
        dbCpu.menu = menu;
        if (menu != NULL) {
            menu->flags &= ~0x10;
            dbSetBGColor(dbCpu.menu, fg);
            dbSetTextColor(dbCpu.menu, bg);
            dbSetCellSize(dbCpu.menu, 9.0f, 12.0f);
            dbCpu.menu->flags |= 0x40;
            dbCpu.menu->flags |= 0x80;
        }
    }
}

/* dbDrawLineVerts's body, inlined here */
static inline void drawLine(Vec3* a, Vec3* b, GXColor* c) {
    GXPosition3f32(a->x, a->y, a->z);
    GXColor4u8(c->r, c->g, c->b, c->a);
    GXPosition3f32(b->x, b->y, b->z);
    GXColor4u8(c->r, c->g, c->b, c->a);
}

/* Draws the three axis lines through pos, each from +len to -len along its axis. */
static inline void axisPoint(Vec3* out, Vec3* dir, f32 len, Vec3* pos)
{
    out->x = dir->x * len + pos->x;
    out->y = dir->y * len + pos->y;
    out->z = dir->z * len + pos->z;
}

void dbCpuDrawAxes(Vec3* pos, GXColor* color, f32 lz, f32 ly, f32 lx) {
    Vec3 a;
    Vec3 b;

    HSD_StateInvalidate(-1);
    HSD_StateInitDirect(0, 2);
    GXLoadPosMtxImm(HSD_CObjGetCurrent()->view_mtx, 0);
    GXSetLineWidth(12, 5);
    if (color->a == 0xFF) {
        GXSetZMode(1, 3, 1);
    } else {
        GXSetZMode(1, 3, 0);
    }
    GXBegin(0xA8, 0, 6);
    {
    Vec3 x = { 0.0f, 0.0f, 1.0f };
    Vec3 y = { 0.0f, 1.0f, 0.0f };
    Vec3 z = { 1.0f, 0.0f, 0.0f };

    axisPoint(&a, &x, lx, pos);
    axisPoint(&b, &x, -lx, pos);
    drawLine(&a, &b, color);

    axisPoint(&a, &y, ly, pos);
    axisPoint(&b, &y, -ly, pos);
    drawLine(&a, &b, color);

    axisPoint(&a, &z, lz, pos);
    axisPoint(&b, &z, -lz, pos);
    drawLine(&a, &b, color);
    }
}

#define IS_PASS(c, pass) (((c)->a == 0xFF && (pass) == 0) || ((c)->a != 0xFF && (pass) == 2))

void dbCpuDrawTarget(CpWork* cp, u32 pass) {
    Vec3* v = cp->waypoint;
    GXColor* c;

    if (v != NULL) {
        c = &dbCpuWaypointColor;
        if (IS_PASS(c, pass)) {
            dbDrawCapsule(*v, *v, c, c, 2.0f);
        }
    }
    c = &dbCpuNavTargetColor;
    if (IS_PASS(c, pass)) {
        dbCpuDrawAxes(&cp->nav_target_pos, c, 1.0f, 40.0f, 1.0f);
    }
}

static inline void drawShadow(Vec3* pos, GXColor* c, f32 scale) {
    dbDrawCapsule(*pos, *pos, c, c, scale);
}

void dbCpuDraw(HSD_GObj* gobj, u32 pass) {
    GXColor* c1;
    s32 j;
    GXColor* c4;
    s32 i;
    s32 k;
    CpWork* m;
    GXColor* c;
    GXColor* c0;
    CpObstacle* sa;
    GXColor* c2;
    Vec3 v;
    CpGood* sb;

    if (dbCpu.sel != -1 && dbCpu.active != 0) {
        if (dbCpu.mode == 0) {
            m = cpGlobal.cpuBuff[dbCpu.sel];
            if (m->path.flags.valid) {
                if (dbCpu.entry != -2) {
                    for (i = 0; i < m->path.flags.cnt; i++) {
                        if (dbCpu.entry == -1 || dbCpu.entry == i) {
                            dbMapDrawRange(m->path.slots[i].id, pass);
                            dbMapDrawRangeMidline(m->path.slots[i].id, pass);
                        }
                    }
                }
            } else {
                if (m->id != -1) {
                    dbMapDrawRange(m->id, pass);
                    dbMapDrawRangeMidline(m->id, pass);
                }
                if (m->br != -1) {
                    dbMapDrawRange(m->br, pass);
                    dbMapDrawRangeMidline(m->br, pass);
                }
            }
            dbCpuDrawTarget(m, pass);
        } else if (dbCpu.mode == 1) {
            if (dbCpu.cmd == -1) {
                c0 = &dbCpuEditColor;
                if (IS_PASS(c0, pass)) {
                    v = dbCpu.pos;
                    drawShadow(&dbCpu.pos, c0, dbCpu.r);
                }
            }
            c1 = &dbCpuObstacleColor;
            if (IS_PASS(c1, pass)) {
                for (j = 0; j < dbCpu.obstacleNum; j++) {
                    sa = &dbCpu.obstacle[j];
                    drawShadow(&sa->pos, c1, sa->r);
                }
            }
        } else if (dbCpu.mode == 2) {
            if (dbCpu.cmd == -1) {
                c2 = &dbCpuEditColor;
                if (IS_PASS(c2, pass)) {
                    v = dbCpu.pos;
                    drawShadow(&dbCpu.pos, c2, dbCpu.r);
                }
            }
            for (k = 0; k < dbCpu.goodNum; k++) {
                sb = &dbCpu.good[k];
                switch (sb->kind) {
                case 0:
                default:
                    c = &dbCpuGoodPassColor;
                    break;
                case 1:
                    c = &dbCpuGoodPushColor;
                    break;
                case 2:
                    c = &dbCpuGoodWaitColor;
                    break;
                }
                if (IS_PASS(c, pass)) {
                    drawShadow(&sb->pos, c, sb->r);
                }
            }
        }
        c4 = &dbCpuInterestColor;
        if (IS_PASS(c4, pass)) {
            dbCpuDrawAxes(&dbCpu.interest, c4, 1.0f, 1.0f, 1.0f);
        }
        HSD_StateInvalidate(-1);
    }
}

void dbCpuCreateGObj(void) {
    HSD_GObj* gobj = (void*)GObj_Create(0x25, 0x3F, 0);
    if (gobj != NULL) {
        GObj_SetupGXLink(gobj, dbCpuDraw, 0x21, 1);
    }
}
