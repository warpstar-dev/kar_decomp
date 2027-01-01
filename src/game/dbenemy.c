#include "types.h"
#include "dolphin/gxcolor.h"
#include "msl/string.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "game/lbdebug.h"
#include "game/dbtext.h"
#include "game/lbvector.h"
#include "game/enemy.h"
#include "game/gmglobal.h"
#include "game/emwork.h"
#include "game/grlib.h"
#include "game/lbnet.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"
#include "game/cmlib.h"
#include "game/grzgene.h"

LbDbgState lbDbgState;
u8 dbEnemyDrawCycleA[8] = { 1, 9, 8, 33, 32, 0, 0, 0 };
u8 dbEnemyDrawCycleB[8] = { 0, 64, 2, 4, 6, 16, 0, 0 };
GXColor dbEnemyBGColor = { 0, 0, 0, 128 };
GXColor dbEnemyTextColor = { 255, 255, 255, 255 };

static inline void setMenuColors(DbgWin* w) {
    w->flags &= ~0x10;
    dbSetBGColor(lbDbgState.obj, dbEnemyBGColor);
    dbSetTextColor(lbDbgState.obj, dbEnemyTextColor);
}

void dbEnemyInit(void) {
    LbDbgState* s = &lbDbgState;
    DbgWin* m;

    s->dbg_draw_flags.byte = 0;
    s->shown = 0;
    s->kind_shown = -1;
    s->kind = 0;
    s->enemypos_shown = 0;
    s->enemypos = 0;
    s->enemy = 0;
    s->draw_cycle_a = 0;
    s->x135 = 0;
    s->draw_cycle_b = 0;
    s->dbg_draw_flags.bits.model = 1;
    s->params.kind = -1;
    s->obj = NULL;
    m = dbCreateTextWindow(0, 0, 0x14, 0x14, 2, NULL);
    s->obj = m;
    if (m != NULL) {
        setMenuColors(m);
        dbSetCellSize(s->obj, 12.0f, 16.0f);
        s->obj->flags |= 0x40;
        s->obj->flags |= 0x80;
    }
    memset(lbDbgState.items, 0, 0xA0);
    memset(lbDbgState.line, 0, 0x18);
}

/* dbEnemyInput's spawn keys (the dbItemInput pattern of dbitem.c): plain statics compiled here, ahead of
 * dbEnemySpawnAtCamera, so their 0.0f / 1.0f / -1.0f / 30.0f open the pool before its 10.0f; auto-inlined into
 * dbEnemyInput, the copies are stripped. */
static inline void setTail(EmSpawnDesc* p) {
    p->scale = 1.0f;
    p->spawn_slot = -1;
    p->spawn_tag = -1;
    p->spawn_index = p->kind;
    p->lifetime = 10000;
    p->spawn_param = 0;
    p->bound_radius = -1.0f;
    p->course_pos.id = -1;
    p->course_pos.t = p->course_pos.rate = 0.0f;
}

/* button 0x100: at the course start position */
static void spawnAtStart(s32 port)
{
    EmSpawnDesc prm;
    Vec3 pos;
    Vec3 b;
    Vec3 c;
    grGetStartpos(0, &pos, &b, &c);
    prm.kind = lbDbgState.kind;
    prm.pos.x = pos.x;
    prm.pos.y = pos.y;
    prm.pos.z = pos.z;
    prm.dir.x = 0.0f;
    prm.dir.y = 0.0f;
    prm.dir.z = 1.0f;
    prm.up.x = 0.0f;
    prm.up.y = 1.0f;
    prm.up.z = 0.0f;
    setTail(&prm);
    lbDbgState.params = prm;
    lbDbgState.enemy = Enemy_Create(&prm);
}

/* button 0x200: 30 units in front of the port's player and 1 up, facing him */
static void spawnInFrontOfPlayer(s32 port)
{
    s32 obj;
    EmSpawnDesc prm;
    Vec3 pos;
    Vec3 dir;
    Vec3 up;
    obj = plGetFromControllerIndex(port);
    prm.kind = lbDbgState.kind;
    plGetPosition(obj, &pos);
    plGetForwardAndUpVector(obj, &dir, &up);
    prm.pos.x = 30.0f * dir.x + pos.x;
    prm.pos.y = 30.0f * dir.y + pos.y;
    prm.pos.z = 30.0f * dir.z + pos.z;
    prm.pos.y += 1.0f;
    prm.dir.x = -dir.x;
    prm.dir.y = -dir.y;
    prm.dir.z = -dir.z;
    prm.up = up;
    setTail(&prm);
    lbDbgState.params = prm;
    lbDbgState.enemy = Enemy_Create(&prm);
}

/* not inlined into dbEnemyInput below */
static void dbEnemySpawnAtCamera(s32 port) {
    EmSpawnDesc p;
    Vec3 eye;
    Vec3 interest;
    Vec3 up;
    Vec3 dir;
    Vec3 v;
    HSD_CObj* cobj;

    cobj = camGetCObj(camGetFromControllerIndex(port));
    HSD_CObjGetInterest(cobj, &interest);
    HSD_CObjGetEyePosition(cobj, &eye);
    HSD_CObjGetUpVector(cobj, &up);
    HSD_CObjGetLeftVector(cobj, &v);
    dir.x = interest.x - eye.x;
    dir.y = interest.y - eye.y;
    dir.z = interest.z - eye.z;
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    eye.x = 10.0f * dir.x + eye.x;
    eye.y = 10.0f * dir.y + eye.y;
    eye.z = 10.0f * dir.z + eye.z;
    p.kind = lbDbgState.kind;
    p.pos.x = eye.x;
    p.pos.y = eye.y;
    p.pos.z = eye.z;
    p.dir = dir;
    p.up = up;
    p.scale = 1.0f;
    p.spawn_slot = -1;
    p.spawn_tag = -1;
    p.spawn_index = lbDbgState.kind;
    p.lifetime = 10000;
    p.spawn_param = 0;
    p.bound_radius = -1.0f;
    p.course_pos.id = -1;
    p.course_pos.rate = 0.0f;
    p.course_pos.t = 0.0f;
    lbDbgState.params = p;
    lbDbgState.enemy = Enemy_Create(&p);
}

extern s8 dbEnemyAddSlots[];
extern s8 dbEnemySubSlots[];

void dbEnemyPrint(void) {
    LbDbgState* st = &lbDbgState;
    s32 i;
    s32 j;

    if (st->obj == NULL) {
        return;
    }
    if (dbEnemyIsEnemyposPage() != 0) {
        LbDbgState* s = &lbDbgState;
        if (s->enemypos == s->enemypos_shown) {
            if (gmGetFreezeGameFlag() == 0) {
                for (i = 0; dbEnemyAddSlots[i] != -1; i++) {
                    if (i == 0) {
                        dbEraseAllText(st->obj);
                        dbSetCursor(st->obj, 0, 0);
                        grZGeneGetSlotEnemyKind(dbEnemyAddSlots[i]);
                        dbPutString(st->obj, "Add:%d", dbEnemyAddSlots[i]);
                    } else {
                        dbPutString(st->obj, ",%d", dbEnemyAddSlots[i]);
                    }
                }
                dbSetCursor(st->obj, 0, 1);
                for (j = 0; dbEnemySubSlots[j] != -1; j++) {
                    if (j == 0) {
                        if (i == 0) {
                            dbEraseAllText(st->obj);
                            dbSetCursor(st->obj, 0, 1);
                        }
                        grZGeneGetSlotEnemyKind(dbEnemySubSlots[j]);
                        dbPutString(st->obj, "Sub:%d", dbEnemySubSlots[j]);
                    } else {
                        dbPutString(st->obj, ",%d", dbEnemySubSlots[j]);
                    }
                }
            }
            if (lbDbgState.pause && (i != 0 || j != 0)) {
                dbFreezeGame();
            }
        } else {
            dbEraseAllText(st->obj);
            dbSetCursor(st->obj, 0, 0);
            if (s->enemypos == 0) {
                dbPutString(st->obj, "");
            } else if (grZGeneIsSlotSpawned(s->enemypos - 1) != 0) {
                char** names = dbGetEnemyNames();
                f32 a;
                f32 b;
                s32 k;
                dbEnemyGetEnemyposDist(s->enemypos - 1, &a, &b);
                k = grZGeneGetSlotEnemyKind(s->enemypos - 1);
                dbPutString(st->obj, "%2d %s", s->enemypos - 1, names[k]);
                dbSetCursor(st->obj, 0, 1);
                dbPutString(st->obj, "SD-%d,ED-%d", (s32)a, (s32)b);
            } else {
                dbPutString(st->obj, "%2d ---", s->enemypos - 1);
                dbSetCursor(st->obj, 0, 1);
                dbPutString(st->obj, "SD---,ED---");
            }
            s->enemypos_shown = s->enemypos;
        }
    } else if (dbEnemyIsTracking() != 0) {
        LbDbgState* s;
        dbEraseAllText(st->obj);
        dbSetCursor(st->obj, 0, 0);
        s = &lbDbgState;
        if (Enemy_IsLiveGObj(s->enemy) == 1) {
            EmWork* ud = s->enemy->user_data;
            char** names = dbGetEnemyNames();
            s32 e;
            f32 f;
            f32 c;
            f32 d;
            struct HSD_Spline* spline;
            struct HSD_Spline* opp_spline;
            Vec3 v1;
            Vec3 v2;
            dbEnemyGetCourseDist(&ud->pos, &c, &d);
            dbPutString(st->obj, "%s -- %f", names[lbDbgState.kind], c);
            dbSetCursor(st->obj, 0, 1);
            Enemy_GetSplinePos(s->enemy, &e, &f);
            dbPutString(st->obj, "%d : %f", e, f);
            spline = Enemy_GetSpline(s->enemy);
            opp_spline = Enemy_GetOppSpline(s->enemy);
            splArcLengthPoint(&v1, spline, f);
            splArcLengthPoint(&v2, opp_spline, f);
            dbEnemySetLine(&v1, &v2);
        }
    } else {
        LbDbgState* s = &lbDbgState;
        if (s->kind != s->kind_shown) {
            dbEraseAllText(st->obj);
            dbSetCursor(st->obj, 0, 0);
            dbPutString(st->obj, "%s", dbGetEnemyNames()[s->kind]);
            s->kind_shown = s->kind;
        }
    }
}

void dbEnemyInput(s32 port) {
    if (dbIsModeEnemy() != 0) {
        if (dbEnemyIsShown() == 0) {
            dbEnemyShow();
        }
        if (db_ButtonsDown(port) & 0x20) {
            dbEnemyStopTracking();
            dbEnemyCloseEnemyposPage();
        }
        if (db_ButtonsDown(port) & 0x40) {
            if (db_ButtonsRepeat(port) & 2) {
                dbEnemyStopTracking();
                if (dbEnemyIsEnemyposPage() != 0) {
                    dbEnemyCloseEnemyposPage();
                } else {
                    dbEnemyOpenEnemyposPage();
                }
            }
            if (dbEnemyIsEnemyposPage() != 0) {
                if (db_ButtonsRepeat(port) & 4) {
                    lbDbgState.enemypos++;
                    if (lbDbgState.enemypos > grGetEnemyposNum()) {
                        lbDbgState.enemypos = 0;
                    }
                }
                if (db_ButtonsRepeat(port) & 8) {
                    if (--lbDbgState.enemypos < 0) {
                        lbDbgState.enemypos = grGetEnemyposNum();
                    }
                }
                if (db_ButtonsRepeat(port) & 0x100) {
                    dbEnemyTogglePause();
                }
            } else if (db_ButtonsRepeat(port) & 1) {
                if (db_ButtonsRepeat(port) & 1) {
                    if (dbEnemyIsTracking() != 0) {
                        dbEnemyStopTracking();
                    } else {
                        dbEnemyStartTracking();
                    }
                }
            } else {
                if (db_ButtonsRepeat(port) & 4) {
                    if (++lbDbgState.kind >= 0x4F) {
                        lbDbgState.kind = 0;
                    }
                }
                if (db_ButtonsRepeat(port) & 8) {
                    if (--lbDbgState.kind < 0) {
                        lbDbgState.kind = 0x4E;
                    }
                }
                if (db_ButtonsPressed(port) & 0x10) {
                    HSD_GObj* n = HSD_GObjPLinkHead[12];
                    while (n != NULL) {
                        EmWork* d = n->user_data;
                        HSD_GObj* next = n->next;
                        if (d != NULL && d->spawn_tag == -1) {
                            if (d->linked_enemy != 0) {
                                d->linked_enemy = 0;
                            }
                            EventActor_Destroy(n);
                        }
                        n = next;
                    }
                }
                if (db_ButtonsPressed(port) & 0x100) {
                    spawnAtStart(port);
                }
                if (db_ButtonsPressed(port) & 0x200) {
                    spawnInFrontOfPlayer(port);
                }
                if (db_ButtonsPressed(port) & 0x800) {
                    dbEnemySpawnAtCamera(port);
                }
                if (db_ButtonsPressed(port) & 0x400) {
                    if (lbDbgState.params.kind != -1) {
                        lbDbgState.params.kind = lbDbgState.kind;
                        lbDbgState.enemy = Enemy_Create(&lbDbgState.params);
                    }
                }
            }
        }
        dbEnemyPrint();
    } else if (dbEnemyIsShown() != 0) {
        dbEnemyHide();
    }
    if ((db_ButtonsDown(port) & 0x400) && (db_ButtonsPressed(port) & 2)) {
        HSD_GObj* n;
        u8 v;
        if (++lbDbgState.draw_cycle_a >= 6) {
            lbDbgState.draw_cycle_a = 0;
        }
        lbDbgState.dbg_draw_flags.byte &= ~0x29;
        lbDbgState.dbg_draw_flags.byte |= dbEnemyDrawCycleA[lbDbgState.draw_cycle_a];
        v = lbDbgState.dbg_draw_flags.byte;
        for (n = HSD_GObjPLinkHead[12]; n != NULL; n = n->next) {
            ((EmWork*)n->user_data)->dbg_draw_flags = v;
        }
    }
    if ((db_ButtonsDown(port) & 0x400) && (db_ButtonsPressed(port) & 1)) {
        HSD_GObj* n;
        u8 v;
        if (++lbDbgState.draw_cycle_b >= 6) {
            lbDbgState.draw_cycle_b = 0;
        }
        lbDbgState.dbg_draw_flags.byte &= ~0x56;
        lbDbgState.dbg_draw_flags.byte |= dbEnemyDrawCycleB[lbDbgState.draw_cycle_b];
        v = lbDbgState.dbg_draw_flags.byte;
        for (n = HSD_GObjPLinkHead[12]; n != NULL; n = n->next) {
            ((EmWork*)n->user_data)->dbg_draw_flags = v;
        }
    }
}

s32 dbEnemyDrawAxes(HSD_GObj* gobj, u32 pass) {
    EmWork* d = gobj->user_data;
    return dbDrawAxes(pass, &d->pos, &d->dir, &d->up);
}

void dbEnemyDrawLines(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        LbDbgLine* it = &lbDbgState.items[i];
        if (it->active) {
            dbDrawAxes(2, &it->a, &it->b, &it->c);
        }
    }
}

s32 dbEnemyDrawVelocity(HSD_GObj* gobj, s32 pass) {
    EmWork* d = gobj->user_data;
    return dbDrawVelocity(pass, &d->pos, &d->vel);
}

s32 dbEnemyIsShown(void) {
    return lbDbgState.shown;
}

void dbEnemyHide(void) {
    lbDbgState.shown = 0;
    if (lbDbgState.obj != NULL) {
        lbDbgState.obj->flags |= 0x40;
        lbDbgState.obj->flags |= 0x80;
    }
}

void dbEnemyShow(void) {
    lbDbgState.shown = 1;
    if (lbDbgState.obj != NULL) {
        lbDbgState.obj->flags &= ~0x40;
        lbDbgState.obj->flags &= ~0x80;
    }
}

s32 dbEnemyIsEnemyposPage(void) {
    return lbDbgState.mode;
}

void dbEnemyCloseEnemyposPage(void) {
    lbDbgState.kind_shown = -1;
    lbDbgState.mode = 0;
}

void dbEnemyOpenEnemyposPage(void) {
    lbDbgState.mode = 1;
    if (lbDbgState.obj != NULL) {
        lbDbgState.obj->flags &= ~0x40;
        lbDbgState.obj->flags &= ~0x80;
        dbEraseAllText((DbgWin*)lbDbgState.obj);
        dbSetCursor((DbgWin*)lbDbgState.obj, 0, 0);
        if (lbDbgState.pause) {
            dbPutString((DbgWin*)lbDbgState.obj, "Gene Info Pause Mode");
        } else {
            dbPutString((DbgWin*)lbDbgState.obj, "Gene Info Mode");
        }
    }
}

void dbEnemyTogglePause(void) {
    if (lbDbgState.pause) {
        lbDbgState.pause = 0;
    } else {
        lbDbgState.pause = 1;
    }
    lbDbgState.mode = 1;
    if (lbDbgState.obj != NULL) {
        lbDbgState.obj->flags &= ~0x40;
        lbDbgState.obj->flags &= ~0x80;
        dbEraseAllText((DbgWin*)lbDbgState.obj);
        dbSetCursor((DbgWin*)lbDbgState.obj, 0, 0);
        if (lbDbgState.pause) {
            dbPutString((DbgWin*)lbDbgState.obj, "Gene Info Pause Mode");
        } else {
            dbPutString((DbgWin*)lbDbgState.obj, "Gene Info Mode");
        }
    }
}

s32 dbEnemyIsTracking(void) {
    return lbDbgState.tracking;
}

void dbEnemyStopTracking(void) {
    lbDbgState.tracking = 0;
}

void dbEnemyStartTracking(void) {
    lbDbgState.tracking = 1;
}

void dbEnemyGetEnemyposDist(s32 slot, f32* arg1, f32* arg2) {
    Vec3 v;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    CoursePos p0;
    CoursePos p1;

    grGetStartpos(0, &a, &b, &c);
    grFindNearestCoursePosition(&a, &p0);
    grZGeneGetSlotEnemyPos(slot, &v);
    grFindNearestCoursePosition(&v, &p1);
    *arg1 = grGetForwardCourseDistance(p0.id, p0.t, p1.id, p1.t);
    *arg2 = grGetForwardCourseDistance(p1.id, p1.t, p0.id, p0.t);
    if (*arg1 > 0.0f) {
        *arg1 = (11.428572f * *arg1) / 100.0f;
    }
    if (*arg2 > 0.0f) {
        *arg2 = (11.428572f * *arg2) / 100.0f;
    }
}

void dbEnemyGetCourseDist(Vec3* v, f32* arg1, f32* arg2) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    CoursePos p0;
    CoursePos p1;

    grGetStartpos(0, &a, &b, &c);
    grFindNearestCoursePosition(&a, &p0);
    grFindNearestCoursePosition(v, &p1);
    *arg1 = grGetForwardCourseDistance(p0.id, p0.t, p1.id, p1.t);
    *arg2 = grGetForwardCourseDistance(p1.id, p1.t, p0.id, p0.t);
    if (*arg1 > 0.0f) {
        *arg1 = (11.428572f * *arg1) / 100.0f;
    }
    if (*arg2 > 0.0f) {
        *arg2 = (11.428572f * *arg2) / 100.0f;
    }
}

void dbEnemySetLine(Vec3* a, Vec3* b) {
    lbDbgState.line[0].x = a->x;
    lbDbgState.line[0].y = a->y;
    lbDbgState.line[0].z = a->z;
    lbDbgState.line[1].x = b->x;
    lbDbgState.line[1].y = b->y;
    lbDbgState.line[1].z = b->z;
}

void dbEnemyDrawLine(void) {
    LbDbgState* s = &lbDbgState;
    Vec3* line = s->line;
    if (Enemy_IsLiveGObj(s->enemy) == 0) {
        s->enemy = 0;
        line[0].x = line[0].y = line[0].z = 0.0f;
        line[1].x = line[1].y = line[1].z = 0.0f;
        return;
    }
    if (line[0].x != line[1].x || line[0].y != line[1].y || line[0].z != line[1].z) {
        HSD_StateInvalidate(-1);
        HSD_StateInitDirect(0, 2);
        GXLoadPosMtxImm(HSD_CObjGetCurrent()->view_mtx, 0);
        GXSetLineWidth(0xC, 5);
        GXBegin(0xA8, 0, 2);
        dbDrawLineVerts(&line[0], &line[1], &lbnet_sideAxisColor);
    }
}

void dbFreezeGame(void) {
    s32 r = gmCheckFreezeGameFlag(0);
    if (gmCheckFreezeGameFlag(r) == 0) {
        gmSetFreezeGameFlag(0);
    }
}
